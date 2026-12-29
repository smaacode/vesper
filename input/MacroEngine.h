// Joue la séquence en boucle sur son propre thread, sans dépendre de l'interface.
#pragma once

#include <windows.h>

#include <atomic>
#include <cstdint>

#include "app/Config.h"
#include "input/Cadence.h"

class MacroEngine {
public:
    // Pourquoi la macro s'est arrêtée d'elle-même.
    enum class Stop : uint8_t {
        TriggerLost,  // touche relâchée sans que le relâchement soit vu : verrouillage, invite administrateur
        Refused,      // Windows refuse les touches simulées
        TestLeft,     // la fenêtre testée n'est plus au premier plan
    };

    MacroEngine() = default;
    ~MacroEngine() { Shutdown(); }
    MacroEngine(const MacroEngine&) = delete;
    MacroEngine& operator=(const MacroEngine&) = delete;

    // `listener` reçoit `stopped` quand la macro s'arrête d'elle-même, avec la raison en wParam.
    bool Start(HWND listener, UINT stopped);
    void Shutdown();

    // Pris en compte immédiatement, même pendant l'exécution.
    void SetDelay(int milliseconds);
    // Sens de la séquence. La touche en cours va à son terme, la suivante part dans le nouveau sens :
    // la macro n'est ni arrêtée ni retardée.
    void SetReversed(bool reversed) { reversed_ = reversed; }
    // Rang de la touche de départ. Il sert au lancement suivant : l'exécution en cours garde le sien,
    // elle n'est ni arrêtée ni décalée.
    void SetFirst(int move) { first_ = move >= 0 && move < config::kMoves ? move : 0; }
    // Change les touches jouées. Celles qui étaient enfoncées sont d'abord relâchées.
    void SetMoves(const config::Moves& moves);

    // Lance la boucle. `triggerVk` est la touche virtuelle maintenue, `heldMask` les
    // touches de la séquence que l'utilisateur tient déjà physiquement.
    void Begin(int triggerVk, uint8_t heldMask);
    // Même boucle, sans touche à maintenir, tant que `window` reste au premier plan : les touches
    // ne peuvent donc pas arriver ailleurs.
    void BeginTest(HWND window, uint8_t heldMask);

    // Au retour de ces fonctions, plus aucune touche simulée n'est enfoncée et plus aucune
    // ne sera envoyée. Les touches que l'utilisateur tient vraiment lui sont rendues.
    void End(uint8_t heldMask);
    void Panic(uint8_t heldMask);

    static void ReleaseKey(uint16_t code);
    // Dernier recours en cas de plantage : relâche tout, sans verrou.
    static void ReleaseEverything();

    bool Running() const { return wanted_; }
    int Step() const { return step_; }          // rang de la touche simulée en cours, ou -1
    uint32_t RunNumber() const { return run_; }  // change à chaque lancement
    int Origin() const { return origin_; }       // rang d'où est partie la dernière exécution

    // Temps réel entre deux envois, en microsecondes. 0 tant qu'il n'est pas mesuré.
    uint32_t Average() const { return average_; }
    uint32_t Deviation() const { return deviation_; }

private:
    static DWORD WINAPI ThreadMain(void* self);
    void Launch(int triggerVk, uint8_t heldMask, HWND only);
    void Loop();
    void Play(uint32_t run);
    bool Press(int index, uint32_t run);
    void ReleaseLocked(uint8_t heldMask);
    void StopLocked(Stop reason);

    HANDLE thread_ = nullptr;
    HANDLE wake_ = nullptr;   // changement d'état ou de vitesse
    HANDLE timer_ = nullptr;  // échéance de la prochaine touche
    HWND listener_ = nullptr;
    UINT stopped_ = 0;

    // Protège chaque envoi : un arrêt ne peut pas s'intercaler entre la décision
    // d'appuyer et l'appui lui-même.
    SRWLOCK lock_ = SRWLOCK_INIT;
    uint8_t touched_ = 0;  // touches envoyées depuis le dernier arrêt
    bool blocked_ = false;
    HWND only_ = nullptr;  // seule fenêtre qui peut recevoir les touches pendant un test
    int failures_ = 0;     // envois refusés de suite

    static std::atomic<uint16_t> moves_[config::kMoves];  // partagé avec ReleaseEverything()
    std::atomic<bool> wanted_{false};
    std::atomic<uint32_t> run_{0};  // numéro de l'exécution : chaque appui repart de la touche de départ
    std::atomic<bool> quit_{false};
    std::atomic<int> delayMs_{config::kDelayDefault};
    std::atomic<bool> reversed_{false};
    std::atomic<int> first_{0};   // touche de départ demandée
    std::atomic<int> origin_{0};  // celle de l'exécution en cours, lue avant sa première touche
    std::atomic<int> triggerVk_{0};
    std::atomic<int> step_{-1};

    Cadence cadence_;  // thread du moteur seulement
    std::atomic<uint32_t> average_{0}, deviation_{0};
};
