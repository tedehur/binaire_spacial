#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>

// ==========================================
// SPÉCIFICATIONS DU MIROIR (ZÉRO CALCUL)
// ==========================================
#define ANCRE_BIT_CENTRAL 0x10  // Le point de contact physique
#define CAN_ANNULE 0x18         // Le signal de Stop
#define TIMEOUT_WATCHDOG 3      // Nombre de cycles avant reset

// Structure d'un Volume (un glyphe)
typedef struct {
    uint8_t forme;      
    bool est_valide;    
} VolumeSpatial;

// État global du système (le matériel)
typedef struct {
    uint32_t timer_watchdog; // Le compteur physique
    bool systeme_actif;      // L'interrupteur général
} EtatSysteme;

// ==========================================
// LA FONCTION DU MIROIR DESTRUCTIF
// ==========================================
VolumeSpatial mirroir_destructif(uint8_t signal_recu, uint8_t signal_secondaire, EtatSysteme *etat) {
    VolumeSpatial resultat;
    resultat.est_valide = false;
    resultat.forme = 0;

    // 1. VÉRIFICATION DU CAN (Sécurité absolue)
    if (signal_recu == CAN_ANNULE) {
        etat->timer_watchdog = TIMEOUT_WATCHDOG; // On force le timeout immédiat
        return resultat; 
    }

    // 2. VÉRIFICATION DE L'ANCRE (Le contact physique des deux signaux)
    if ((signal_recu & ANCRE_BIT_CENTRAL) && (signal_secondaire & ANCRE_BIT_CENTRAL)) {
        
        // 3. VÉRIFICATION DU MASQUE (Zéro Espace Libre)
        if (signal_recu != signal_secondaire) { 
            resultat.est_valide = true;
            resultat.forme = signal_recu;
            
            // LE SIGNAL EST VALIDE : On "caresse" le Watchdog (on le remet à zéro)
            etat->timer_watchdog = 0; 
        }
    }

    return resultat;
}

// ==========================================
// FONCTION DE SURVEILLANCE (Le Watchdog matériel)
// ==========================================
void verifier_watchdog(EtatSysteme *etat) {
    // Si le timer atteint la limite, c'est qu'on n'a pas reçu de signal valide
    if (etat->timer_watchdog >= TIMEOUT_WATCHDOG) {
        // AUTO-RESET MATÉRIEL (Le "vide" en 2 nanosecondes)
        etat->systeme_actif = false;
        // Ici, dans la vraie vie, on ferait un reset physique (NVIC_SystemReset)
        printf("[WATCHDOG] Timeout ! Reset du système (Vide et reconnexion).\n");
        
        // On réinitialise le timer pour le prochain cycle
        etat->timer_watchdog = 0;
        etat->systeme_actif = true; 
    } else {
        // On incrémente le compteur (le temps passe)
        etat->timer_watchdog++;
    }
}

// ==========================================
// BOUCLE PRINCIPALE (Le "1 Clic" + Surveillance)
// ==========================================
int main() {
    EtatSysteme systeme = {0, true};

    // --- Scénario 1 : Signal valide ---
    printf("--- Test 1 : Signal Valide ---\n");
    uint8_t sig1_valide = 0x10; 
    uint8_t sig2_valide = 0x30; // Différent mais avec l'ancre
    
    VolumeSpatial res1 = mirroir_destructif(sig1_valide, sig2_valide, &systeme);
    if (res1.est_valide) {
        printf("Volume validé ! Pointeur : 0x%02X\n", res1.forme);
    }
    verifier_watchdog(&systeme); // Le timer est à 0, tout va bien

    // --- Scénario 2 : Attaque ou Bruit (Rien ne passe) ---
    printf("\n--- Test 2 : Signal Invalide (Bruit/Attaque) ---\n");
    uint8_t sig1_faux = 0x40; // Pas d'ancre
    uint8_t sig2_faux = 0x50; 
    
    VolumeSpatial res2 = mirroir_destructif(sig1_faux, sig2_faux, &systeme);
    if (!res2.est_valide) {
        printf("Rejet (Miroir Destructif) : Pas de contact.\n");
    }
    
    // On simule le passage du temps (le système attend)
    for(int i=0; i<3; i++) {
        verifier_watchdog(&systeme); 
    }

    return 0;
}
