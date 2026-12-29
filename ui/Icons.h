// Icônes vectorielles, dans une grille de 16 × 16. Commandes absolues : M, L, C et Z.
#pragma once

enum class Icon {
    Home, Sliders, History, Info, Moon, Warning, Back, Check, Chevron, TurnLeft, TurnRight, Count
};

struct IconData {
    const char* path;
    float stroke;  // épaisseur du trait ; 0 pour une forme pleine
};

inline constexpr IconData kIcons[int(Icon::Count)] = {
    /* Home */ {"M2.6 7.3L8 2.9L13.4 7.3M4.2 6.2L4.2 13L11.8 13L11.8 6.2", 1.2f},
    /* Sliders : deux curseurs */
    {"M2.4 5.2L8 5.2M11.6 5.2L13.6 5.2"
     "M11.6 5.2C11.6 6.2 10.8 7 9.8 7C8.8 7 8 6.2 8 5.2C8 4.2 8.8 3.4 9.8 3.4C10.8 3.4 11.6 4.2 11.6 5.2Z"
     "M2.4 10.8L4.4 10.8M8 10.8L13.6 10.8"
     "M8 10.8C8 11.8 7.2 12.6 6.2 12.6C5.2 12.6 4.4 11.8 4.4 10.8C4.4 9.8 5.2 9 6.2 9C7.2 9 8 9.8 8 10.8Z",
     1.2f},
    /* History */
    {"M2.9 5.7C3.8 3.69 5.8 2.4 8 2.4C11.09 2.4 13.6 4.91 13.6 8C13.6 11.09 11.09 13.6 8 13.6"
     "C6.17 13.6 4.46 12.71 3.41 11.21"
     "M2.7 2.8L2.7 5.9L5.8 5.9M8 5.1L8 8.2L10.2 9.5",
     1.2f},
    /* Info */
    {"M13.8 8C13.8 11.2 11.2 13.8 8 13.8C4.8 13.8 2.2 11.2 2.2 8C2.2 4.8 4.8 2.2 8 2.2C11.2 2.2 13.8 4.8 13.8 8Z"
     "M8 7.4L8 10.9M8 5.2L8 5.3",
     1.2f},
    /* Moon */
    {"M13.2 9.6C12.6 9.85 11.95 10 11.2 10C8.3 10 6 7.7 6 4.8C6 4.05 6.15 3.4 6.4 2.8"
     "C4.2 3.6 2.7 5.6 2.7 8C2.7 11 5 13.3 8 13.3C10.4 13.3 12.4 11.8 13.2 9.6Z",
     1.2f},
    /* Warning */
    {"M8 2.9L14 13.1L2 13.1ZM8 6.7L8 9.6M8 11.2L8 11.3", 1.2f},
    /* Back */ {"M13 8L3.4 8M7 4.2L3.2 8L7 11.8", 1.2f},
    /* Check */ {"M3.6 8.4L6.7 11.4L12.6 4.9", 1.8f},
    /* Chevron */ {"M4.4 6.3L8 9.8L11.6 6.3", 1.3f},
    /* TurnLeft : flèche qui tourne dans le sens inverse des aiguilles d'une montre */
    {"M2.9 5.7C3.8 3.69 5.8 2.4 8 2.4C11.09 2.4 13.6 4.91 13.6 8C13.6 11.09 11.09 13.6 8 13.6"
     "C6.17 13.6 4.46 12.71 3.41 11.21"
     "M2.7 2.6L2.7 5.9L6 5.9",
     1.3f},
    /* TurnRight : la même, dans le sens des aiguilles */
    {"M13.1 5.7C12.2 3.69 10.2 2.4 8 2.4C4.91 2.4 2.4 4.91 2.4 8C2.4 11.09 4.91 13.6 8 13.6"
     "C9.83 13.6 11.54 12.71 12.59 11.21"
     "M13.3 2.6L13.3 5.9L10 5.9",
     1.3f},
};
