// Écoute le clavier et la souris sur un thread dédié, et décide de ce qui se déclenche.
// L'arrêt d'urgence est traité ici : il fonctionne même si l'interface ne répond plus.
#pragma once

#include <windows.h>

#include <atomic>
#include <bitset>
#include <cstdint>

#include "app/Settings.h"
#include "input/Key.h"
#include "input/MacroEngine.h"
#include "input/Order.h"

// Messages envoyés à la fenêtre principale.
enum InputMessage : UINT {
    kMsgState = WM_APP + 1,   // l'état a changé, voir InputThread::Armed() et TriggerHeld()
    kMsgCaptured,             // wParam : code de touche, lParam : modificateurs
    kMsgCaptureMods,          // wParam : modificateurs tenus pendant la saisie, lParam : le dernier pressé
    kMsgCaptureCancelled,     // Échap
    kMsgToggled,              // activée ou désactivée par le raccourci
    kMsgNextProfile,          // raccourci « profil suivant »
    kMsgStopped,              // wParam : MacroEngine::Stop, la macro s'est arrêtée d'elle-même
    kMsgKeys,                 // une touche suivie a bougé, voir Observe()
};

class InputThread {
public:
    // Ce qui met la macro en pause. Elle reprend son état quand plus aucune raison ne reste.
    enum Pause : uint8_t {
        kLocked = 1,    // session verrouillée
        kTyping = 2,    // l'utilisateur écrit dans un champ de l'application
        kRemoving = 4,  // désinstallation ou remise à zéro en cours
    };

    explicit InputThread(MacroEngine& engine) : engine_(engine) {}
    ~InputThread() { Stop(); }
    InputThread(const InputThread&) = delete;
    InputThread& operator=(const InputThread&) = delete;

    bool Start(HWND notify);
    void Stop();

    // Appels synchrones depuis l'interface : effectifs au retour.
    void Configure(const Settings& settings);
    void SetReady(bool ready);  // faux tant que l'avertissement n'est pas validé
    void SetArmed(bool armed);  // n'a d'effet qu'en mode Toggle
    void SetPaused(Pause reason, bool on);
    void BeginCapture(Action action);
    void EndCapture();

    bool Armed() const { return available_; }
    bool TriggerHeld() const { return triggerHeld_; }
    uint8_t Paused() const { return paused_; }

    // Joue la séquence dans la fenêtre de l'application, sans touche à maintenir. S'arrête si une
    // autre fenêtre passe devant.
    void SetTest(bool on);
    bool Testing() const { return testing_; }

    // Clavier virtuel : les touches ne sont suivies que pendant que sa page est ouverte, rien n'est
    // retenu ensuite. Quand une autre fenêtre est devant, seules celles qui ont un rôle ici le sont.
    void Observe(bool on);
    bool Pressed(uint16_t code) const { return Bit(physical_, code); }  // tenue par l'utilisateur
    bool Simulated(uint16_t code) const { return Bit(simulated_, code); }  // par la macro, revenue de Windows
    // Cadence des touches simulées telles que Windows les rend, en microsecondes. 0 : pas encore connue.
    uint32_t ReceivedAverage() const { return receivedAverage_; }
    uint32_t ReceivedDeviation() const { return receivedDeviation_; }
    bool ReceivedInOrder() const { return inOrder_; }

private:
    using Bits = std::atomic<uint32_t>[key::kMax / 32];

    static DWORD WINAPI ThreadMain(void* self);
    static LRESULT CALLBACK WindowProc(HWND, UINT, WPARAM, LPARAM);
    LRESULT Handle(HWND, UINT, WPARAM, LPARAM);

    bool Listen(bool mouse);
    void OnRawInput(HRAWINPUT handle);
    void OnKey(uint16_t code, int vk, bool down, bool physical);
    void OnPressed(uint16_t code, int vk);
    void OnReleased(uint16_t code);
    void OnCaptureKey(uint16_t code, bool down);
    void OnEngineStopped(MacroEngine::Stop reason);
    void Adopt(const Settings& next);

    const Profile& Playing() const { return settings_.Current(); }
    bool CanToggle() const;
    void UpdateAvailability();
    void UpdateMouse();
    void StartMacro();
    void StopMacro();
    void ForgetKeys();
    void WatchStuckKeys();
    void CheckStuckKeys();
    [[noreturn]] void Kill();

    static bool Bit(const Bits& bits, uint16_t code) { return bits[code / 32] >> (code % 32) & 1; }
    static void SetBit(Bits& bits, uint16_t code, bool on);
    void ClearObserved();
    void ObservePhysical(uint16_t code, bool down);
    void ObserveSimulated(uint16_t code, bool down);
    bool HasRole(uint16_t code) const;

    uint8_t HeldModifiers(uint16_t except) const;
    uint8_t HeldMoves() const;
    bool Matches(const Shortcut& shortcut, uint16_t code) const;
    void Notify(UINT message, WPARAM w = 0, LPARAM l = 0) const { PostMessageW(notify_, message, w, l); }

    MacroEngine& engine_;
    HWND notify_ = nullptr;
    HWND window_ = nullptr;
    HANDLE thread_ = nullptr;
    HANDLE ready_ = nullptr;

    // Réglages déposés par l'interface, lus par le thread d'écoute.
    SRWLOCK pendingLock_ = SRWLOCK_INIT;
    Settings pending_;

    // Tout ce qui suit n'est touché que par le thread d'écoute.
    Settings settings_;
    bool accepted_ = false;        // avertissement validé
    bool toggledOn_ = false;       // état en mode Toggle
    bool capturing_ = false;
    Action captureAction_ = Action::Strafe;
    uint16_t captureModifier_ = 0; // dernier modificateur pressé pendant la saisie
    bool mouseListening_ = false;
    std::bitset<key::kMax> pressed_;
    uint16_t lastDown_ = 0;
    ULONGLONG lastDownAt_ = 0;
    int triggerVk_ = 0;
    uint8_t restored_ = 0;         // touches rendues à l'utilisateur à l'arrêt de la macro
    bool interrupted_ = false;     // macro coupée par Windows : relâchement à vérifier au retour
    int stuckChecks_ = 0;
    Cadence received_;
    Order order_;
    uint32_t receivedRun_ = 0;
    bool joined_ = false;          // suivi commencé alors que la macro jouait déjà

    // Lu par l'interface.
    std::atomic<bool> available_{false};
    std::atomic<bool> triggerHeld_{false};
    std::atomic<bool> testing_{false};
    std::atomic<uint8_t> paused_{0};
    std::atomic<bool> observing_{false};
    Bits physical_{}, simulated_{};
    std::atomic<uint32_t> receivedAverage_{0}, receivedDeviation_{0};
    std::atomic<bool> inOrder_{true};
};
