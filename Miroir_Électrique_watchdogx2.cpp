#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>

// ==========================================
// SPÉCIFICATIONS DU RÉSEAU (ZÉRO CALCUL)
// ==========================================
#define ANCRE_BIT_CENTRAL 0x10  // Le point de contact physique (Zone claire)
#define CAN_ANNULE 0x18         // Le signal de Stop
#define TIMEOUT_WATCHDOG 3      // Seuil de reset (si l'état est mauvais)

// Les 4 Signaux attendus par le Miroir
typedef struct {
    uint8_t centre_1;    // Signal central 1 (Fréquence A)
    uint8_t centre_2;    // Signal central 2 (Fréquence B)
    uint8_t extreme_1;   // Signal de bord 1 (Limite de Shannon)
    uint8_t extreme_2;   // Signal de bord 2 (Limite de Shannon)
} TrameSignal;

// L'état de santé du réseau (Diagnostic mécanique)
typedef enum {
    RESEAU_PARFAIT,     // Les 4 signaux sont là
    RESEAU_FAIBLE,      // Les bords sont coupés (Alerte)
    RESEAU_MORT,        // Le centre est coupé (Reset immédiat)
    RESEAU_ANNULE       // Le CAN a été reçu
} EtatReseau;

typedef struct {
    uint32_t timer_watchdog; 
    EtatReseau etat_actuel;
} EtatSysteme;

// ==========================================
// LE MIROIR DESTRUCTIF (L'analyse physique)
// ==========================================
EtatReseau analyser_trame(TrameSignal trame, EtatSysteme *etat) {
    
    // 1. VÉRIFICATION DU CAN (Priorité absolue)
    if (trame.centre_1 == CAN_ANNULE || trame.centre_2 == CAN_ANNULE) {
        return RESEAU_ANNULE;
    }

    // 2. VÉRIFICATION DU CENTRE (L'information vitale)
    // Si le centre ne s'emboîte pas, c'est mort.
    bool centre_valide = (trame.centre_1 & ANCRE_BIT_CENTRAL) && 
                         (trame.centre_2 & ANCRE_BIT_CENTRAL) && 
                         (trame.centre_1 != trame.centre_2);

    if (!centre_valide) {
        etat->timer_watchdog = TIMEOUT_WATCHDOG; // On force le reset
        return RESEAU_MORT;
    }

    // 3. VÉRIFICATION DES EXTRÉMITÉS (Le thermomètre de Shannon)
    // Si les extrémités sont vides (0x00), c'est que le signal a été noyé dans le bruit.
    bool extremes_valides = (trame.extreme_1 != 0x00) && (trame.extreme_2 != 0x00);

    if (centre_valide && extremes_valides) {
        etat->timer_watchdog = 0; // Tout va bien, on caresse le chien de garde
        return RESEAU_PARFAIT;
    } else if (centre_valide && !extremes_valides) {
        etat->timer_watchdog++; // Le réseau faiblit, on prépare l'alerte
        return RESEAU_FAIBLE;
    }

    return RESEAU_MORT;
}

// ==========================================
// BOUCLE PRINCIPALE
// ==========================================
int main() {
    EtatSysteme systeme = {0, RESEAU_PARFAIT};

    // --- Scénario 1 : Réseau Parfait ---
    printf("--- Test 1 : Réseau Parfait (4 signaux presents) ---\n");
    TrameSignal trame_ok = {0x10, 0x30, 0xAA, 0xBB}; 
    systeme.etat_actuel = analyser_trame(trame_ok, &systeme);
    printf("Etat : %d (0=Parfait), Watchdog : %d\n", systeme.etat_actuel, systeme.timer_watchdog);

    // --- Scénario 2 : Réseau Faible (Bords coupés) ---
    printf("\n--- Test 2 : Reseau Faible (Bords coupes par le bruit) ---\n");
    TrameSignal trame_faible = {0x10, 0x30, 0x00, 0x00}; 
    systeme.etat_actuel = analyser_trame(trame_faible, &systeme);
    printf("Etat : %d (1=Faible), Watchdog : %d (Alerte en cours)\n", systeme.etat_actuel, systeme.timer_watchdog);

    // --- Scénario 3 : Réseau Mort (Attaque) ---
    printf("\n--- Test 3 : Reseau Mort (Centre coupe) ---\n");
    TrameSignal trame_morte = {0x00, 0x00, 0xAA, 0xBB}; 
    systeme.etat_actuel = analyser_trame(trame_morte, &systeme);
    printf("Etat : %d (2=Mort), Watchdog : %d (Reset declenche)\n", systeme.etat_actuel, systeme.timer_watchdog);

    return 0;
}
