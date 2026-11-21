# binaire_spacial
( Début )
           │
           ▼
    ┌─────────────┐
    │   ENTRÉE    │  <-- Miroir Destructif (Filtre strict)
    └─────────────┘      Zéro Espace Libre
           │
           ▼
          ╱ ╲
         ╱   ╲       NON   ┌──────────────┐
        ╱ ANCRE ╲─────────►│   REJET      │
        ╲ (BIT 4)╱         │ (Fail-Safe)  │
         ╲     ╱          └──────────────┘
          ╲   ╱
           │ OUI
           ▼
    ┌─────────────┐
    │ DOUBLE FLAG │
    │ (Signal x2) │
    └─────────────┘
           │
           ▼
    ┌─────────────┐
    │  EXTRACTION │
    │  DE L'INDEX │
    └─────────────┘
           │
           ▼
    ════════════════════════════════════════════════════════════════
    ║  FRONTIÈRE : L'INDEX POINTE VERS LE DICTIONNAIRE (1 Clic)     ║
    ════════════════════════════════════════════════════════════════
           │
           ▼
    ┌─────────────┐
    │   SWITCH    │  <-- Aiguillage des Modes (Urgence, Enfant...)
    └─────────────┘