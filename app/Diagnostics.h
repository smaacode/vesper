// Ce que l'application consomme, lu dans Windows au moment où la page est affichée. Rien n'est gardé.
#pragma once

#include <windows.h>

#include <cstdint>

struct Usage {
    float processor = 0;  // en pour cent de tout le processeur, comme le Gestionnaire des tâches
    uint64_t memory = 0;  // mémoire réservée à l'application, en octets
    uint32_t handles = 0;
    uint32_t minutes = 0;  // depuis le lancement
};

class UsageMeter {
public:
    // Le processeur est mesuré entre deux appels.
    Usage Read();

private:
    uint64_t busy_ = 0, at_ = 0;
};
