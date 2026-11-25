#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>

// ==========================================
// SPÉCIFICATIONS DU RÉSEAU (GRAVURE PHYSIQUE - ZÉRO CALCUL)
// ==========================================

// ANCRE_BIT_CENTRAL représente le Bit Central (B3), le point de contact physique (le "1 clic"). 
// Sa présence est la preuve d'une intention matérielle, pas d'une donnée.
#define ANCRE_BIT_CENTRAL 0x10  

// CAN_ANNULE représente un volume spécifiquement gravé pour forcer un reset (Ex: 00011000).
// Ce signal doit respecter la géométrie centrale pour être valide.
#define CAN_ANNULE 0x18         

// TIMEOUT_WATCHDOG : Le nombre maximum de cycles sans signal parfait avant auto-reset.
#define TIMEOUT_WATCHDOG 3      

// Les 4 Signaux attendus par le Miroir (chaque octet = un Volume spatial 3D)
typedef struct {
    uint8_t centre_1;    // Signal A (Hauteur/Fréquence 1)
    uint8_t centre_2;    // Signal B (Hauteur/Fréquence 2)
    uint8_t extreme_1;   // Signal de bord 1 (Limite de Shannon - Thermomètre)
    uint8_t extreme_2;   // Signal de bord 2 (Limite de Shannon - Thermomètre)
} TrameSignal;

// L'état de santé du réseau (Diagnostic mécanique basé sur la superposition)
typedef enum {
    RESEAU_PARFAIT,     // 0: Superposition parfaite (Validation complète)
    RESEAU_FAIBLE,      // 1: Bords validés, mais le signal est dégradé (Alerte)
    RESEAU_MORT,        // 2: Le centre (Ancre) est manquant ou faussé (Reset immédiat)
    RESEAU_ANNULE       // 3: Le signal CAN a été détecté (Reset contrôlé)
} EtatReseau;

// L'état du système, contenant l'état logique et le compte de dégradation.
typedef struct {
    uint32_t timer_watchdog; 
    EtatReseau etat_actuel;
} EtatSysteme;

// ==========================================
// LE MIROIR DESTRUCTIF (L'analyse physique de la trame)
// ==========================================
EtatReseau analyser_trame(TrameSignal trame, EtatSysteme *etat) {
    
    // 1. VÉRIFICATION DU CAN (Priorité Absolue : Détection du Reset)
    // Si l'un des signaux correspond au motif d'annulation, le système doit se réinitialiser immédiatement.
    if (trame.centre_1 == CAN_ANNULE || trame.centre_2 == CAN_ANNULE) {
        return RESEAU_ANNULE;
    }

    // 2. VÉRIFICATION DU CENTRE (Le cœur de la sécurité - ANCRE/DOUBLE FLAG)
    // 
    // Condition 1 : Vérifie si le bit d'Ancre (0x10) est présent dans les deux signaux.
    // Condition 2 : Vérifie l'asymétrie (Centre 1 != Centre 2). Le Double Flag doit se superposer, mais les deux sources doivent être distinctes.
    bool centre_valide = (trame.centre_1 & ANCRE_BIT_CENTRAL) && 
                         (trame.centre_2 & ANCRE_BIT_CENTRAL) && 
                         (trame.centre_1 != trame.centre_2);

    if (!centre_valide) {
        // La forme centrale est brisée. On force le watchdog et on rejette le message.
        etat->timer_watchdog = TIMEOUT_WATCHDOG; 
        return RESEAU_MORT;
    }

    // 3. VÉRIFICATION DES EXTRÉMITÉS (Le Thermomètre de Shannon)
    // On vérifie la robustesse des limites du signal. 
    bool extremes_valides = (trame.extreme_1 != 0x00) && (trame.extreme_2 != 0x00);

    if (centre_valide && extremes_valides) {
        // Signal parfait : Le centre et les limites sont intacts. Réinitialisation du compteur.
        etat->timer_watchdog = 0; 
        return RESEAU_PARFAIT;
    } else if (centre_valide && !extremes_valides) {
        // Signal dégradé : Le centre est OK, mais les limites ont été noyées dans le bruit.
        etat->timer_watchdog++; // Le réseau faiblit, on augmente le compte d'alerte.
        return RESEAU_FAIBLE;
    }

    // Fallback : Si le centre est valide mais que les extremes ne sont pas validées, on pourrait toujours considérer un mode "Faible" ici.
    // Mais pour la simplicité et la sécurité, nous considérons que sans les bords, le message est risqué.
    return RESEAU_MORT;
}

// ==========================================
// BOUCLE PRINCIPALE (Simulation des tests)
// ==========================================
int main() {
    EtatSysteme systeme = {0, RESEAU_PARFAIT};

    // --- Scénario 1 : Réseau Parfait (Tous les 4 signaux présents et cohérents) ---
    printf("--- Test 1 : Réseau Parfait (Validation Totale) ---\n");
    // Note: Le choix des bits (0x10, 0x30, etc.) doit garantir ANCRE (0x10) et asymétrie.
    TrameSignal trame_ok = {0x10 | 0x01, 0x10 | 0x02, 0xAA, 0xBB}; 
    systeme.etat_actuel = analyser_trame(trame_ok, &systeme);
    // État = 0 (Parfait), Watchdog = 0 (Reset)
    printf("Etat : %d (0=Parfait), Watchdog : %d (Système OK)\n", systeme.etat_actuel, systeme.timer_watchdog);

    // --- Scénario 2 : Réseau Faible (Les Bords/Extrémités coupées par le bruit) ---
    printf("\n--- Test 2 : Réseau Faible (Perte de Signal de Bord) ---\n");
    // Centre valide (0x10 présent), mais bords à zéro.
    TrameSignal trame_faible = {0x10 | 0x01, 0x10 | 0x02, 0x00, 0x00}; 
    systeme.etat_actuel = analyser_trame(trame_faible, &systeme);
    // État = 1 (Faible), Watchdog = 1 (Alerte)
    printf("Etat : %d (1=Faible), Watchdog : %d (Alerte de dégradation)\n", systeme.etat_actuel, systeme.timer_watchdog);

    // Simulation de deux cycles faibles pour montrer l'accumulation du danger
    printf("Cycle de dégradation (2) :\n");
    systeme.etat_actuel = analyser_trame(trame_faible, &systeme);
    printf("Watchdog après 2 cycles : %d\n", systeme.timer_watchdog);


    // --- Scénario 3 : Réseau Mort (Défaut central ou Attaque) ---
    printf("\n--- Test 3 : Réseau Mort (Centre Perdu / Attaque) ---\n");
    // Centre invalide (Ancre manquante).
    TrameSignal trame_morte = {0x00, 0x00, 0xAA, 0xBB}; 
    systeme.etat_actuel = analyser_trame(trame_morte, &systeme);
    // État = 2 (Mort), Watchdog = 3 (Reset immédiat)
    printf("Etat : %d (2=Mort), Watchdog : %d (Reset déclenché)\n", systeme.etat_actuel, systeme.timer_watchdog);

    return 0;
}
