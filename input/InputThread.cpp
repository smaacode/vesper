#include "input/InputThread.h"

#include "app/Config.h"
#include "app/Storage.h"
#include "app/Tray.h"

namespace {

constexpr wchar_t kClassName[] = L"Ecoute.Clavier";

// Ordres venus de l'interface.
enum Command : UINT {
    kCmdConfigure = WM_APP + 64,
    kCmdReady,
    kCmdArmed,
    kCmdPause,
    kCmdTest,
    kCmdObserve,
    kCmdBeginCapture,
    kCmdEndCapture,
    kCmdEngineStopped,
    kCmdDesktopSwitched,
    kCmdQuit,
};

constexpr UINT_PTR kStuckTimer = 1;
constexpr UINT kStuckInterval = 40;
constexpr int kStuckAttempts = 250;  // dix secondes
constexpr ULONGLONG kRepeatWindow = 1200;
constexpr uint16_t kTab = 0x0F;

struct MouseButton {
    USHORT down, up;
    uint16_t code;
    int vk;
};
constexpr MouseButton kMouseButtons[] = {
    {RI_MOUSE_RIGHT_BUTTON_DOWN, RI_MOUSE_RIGHT_BUTTON_UP, key::kMouseRight, VK_RBUTTON},
    {RI_MOUSE_MIDDLE_BUTTON_DOWN, RI_MOUSE_MIDDLE_BUTTON_UP, key::kMouseMiddle, VK_MBUTTON},
    {RI_MOUSE_BUTTON_4_DOWN, RI_MOUSE_BUTTON_4_UP, key::kMouseX1, VK_XBUTTON1},
    {RI_MOUSE_BUTTON_5_DOWN, RI_MOUSE_BUTTON_5_UP, key::kMouseX2, VK_XBUTTON2},
};

bool IsDown(int vk) { return vk && (GetAsyncKeyState(vk) & 0x8000); }

// Windows traduit un code de scan selon la disposition de la fenêtre au premier plan.
HKL ForegroundLayout() { return GetKeyboardLayout(GetWindowThreadProcessId(GetForegroundWindow(), nullptr)); }

int VkOf(uint16_t code, HKL layout) {
    const UINT scan = (code & 0xFF) | ((code & key::kExtended) ? 0xE000u : 0u);
    return int(MapVirtualKeyExW(scan, MAPVK_VSC_TO_VK_EX, layout));
}

int64_t Microseconds() {
    static const int64_t frequency = [] {
        LARGE_INTEGER f;
        QueryPerformanceFrequency(&f);
        return f.QuadPart;
    }();
    LARGE_INTEGER t;
    QueryPerformanceCounter(&t);
    return t.QuadPart / frequency * 1'000'000 + t.QuadPart % frequency * 1'000'000 / frequency;
}

// Session verrouillée, invite administrateur, Ctrl + Alt + Suppr : Windows change de bureau, et
// les touches n'arrivent plus jusqu'ici. L'événement est signalé au départ et au retour.
HWND g_listener = nullptr;

void CALLBACK OnDesktopSwitch(HWINEVENTHOOK, DWORD, HWND, LONG, LONG, DWORD, DWORD) {
    PostMessageW(g_listener, kCmdDesktopSwitched, 0, 0);
}

// Faux tant que l'écran de verrouillage ou l'invite administrateur est affiché.
bool DesktopReachable() {
    const HDESK desktop = OpenInputDesktop(0, FALSE, DESKTOP_READOBJECTS);
    if (desktop) CloseDesktop(desktop);
    return desktop != nullptr;
}

}  // namespace

// ---------------------------------------------------------------- cycle de vie

bool InputThread::Start(HWND notify) {
    notify_ = notify;
    ready_ = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    if (!ready_) return false;
    thread_ = CreateThread(nullptr, 0, ThreadMain, this, 0, nullptr);
    if (!thread_) return false;
    SetThreadPriority(thread_, THREAD_PRIORITY_TIME_CRITICAL);
    WaitForSingleObject(ready_, INFINITE);
    return window_ != nullptr;
}

void InputThread::Stop() {
    if (thread_) {
        if (window_) PostMessageW(window_, kCmdQuit, 0, 0);
        WaitForSingleObject(thread_, 2000);
        CloseHandle(thread_);
        thread_ = nullptr;
    }
    if (ready_) CloseHandle(ready_);
    ready_ = nullptr;
}

DWORD WINAPI InputThread::ThreadMain(void* self) {
    auto* input = static_cast<InputThread*>(self);

    WNDCLASSEXW wc{};
    wc.cbSize = sizeof wc;
    wc.lpfnWndProc = WindowProc;
    wc.hInstance = GetModuleHandleW(nullptr);
    wc.lpszClassName = kClassName;
    RegisterClassExW(&wc);
    HWND window = CreateWindowExW(0, kClassName, nullptr, 0, 0, 0, 0, 0, HWND_MESSAGE, nullptr, wc.hInstance, input);

    if (window) {
        input->window_ = window;
        if (!input->Listen(false)) {
            storage::Log(L"Écoute du clavier impossible", GetLastError());
            DestroyWindow(window);
            input->window_ = nullptr;
        } else if (!input->engine_.Start(window, kCmdEngineStopped)) {
            storage::Log(L"Démarrage du moteur impossible", GetLastError());
            DestroyWindow(window);
            input->window_ = nullptr;
        }
    }
    const bool started = input->window_ != nullptr;
    SetEvent(input->ready_);
    if (!started) return 1;

    g_listener = window;
    const HWINEVENTHOOK desktops = SetWinEventHook(EVENT_SYSTEM_DESKTOPSWITCH, EVENT_SYSTEM_DESKTOPSWITCH, nullptr,
                                                   OnDesktopSwitch, 0, 0, WINEVENT_OUTOFCONTEXT);
    MSG msg;
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) DispatchMessageW(&msg);
    if (desktops) UnhookWinEvent(desktops);
    input->engine_.Shutdown();
    return 0;
}

LRESULT CALLBACK InputThread::WindowProc(HWND hwnd, UINT message, WPARAM w, LPARAM l) {
    if (message == WM_NCCREATE) {
        const auto* create = reinterpret_cast<CREATESTRUCTW*>(l);
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(create->lpCreateParams));
    }
    auto* self = reinterpret_cast<InputThread*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    return self ? self->Handle(hwnd, message, w, l) : DefWindowProcW(hwnd, message, w, l);
}

LRESULT InputThread::Handle(HWND hwnd, UINT message, WPARAM w, LPARAM l) {
    switch (message) {
        case WM_INPUT:
            OnRawInput(reinterpret_cast<HRAWINPUT>(l));
            break;  // DefWindowProc libère les données brutes

        case WM_INPUT_DEVICE_CHANGE:
            // Clavier débranché ou sans fil éteint : il ne signalera jamais le relâchement.
            if (w != GIDC_REMOVAL) return 0;
            StopMacro();
            ForgetKeys();
            return 0;

        case kCmdEngineStopped:
            OnEngineStopped(MacroEngine::Stop(w));
            return 0;

        case kCmdDesktopSwitched:
            interrupted_ = interrupted_ || engine_.Running();
            StopMacro();
            ForgetKeys();
            // Le relâchement a pu être refusé pendant l'interruption : il est vérifié au retour.
            if (interrupted_ && DesktopReachable()) {
                interrupted_ = false;
                WatchStuckKeys();
            }
            return 0;

        case WM_TIMER:
            if (w == kStuckTimer) CheckStuckKeys();
            return 0;

        case kCmdConfigure: {
            AcquireSRWLockShared(&pendingLock_);
            const Settings next = pending_;
            ReleaseSRWLockShared(&pendingLock_);
            Adopt(next);
            return 0;
        }
        case kCmdReady:
            accepted_ = w != 0;
            UpdateAvailability();
            return 0;
        case kCmdArmed:
            toggledOn_ = w != 0 && CanToggle();
            UpdateAvailability();
            return 0;
        case kCmdPause:
            paused_ = uint8_t(l ? paused_ | w : paused_ & ~w);
            if (paused_) StopMacro();
            UpdateAvailability();
            return 0;
        case kCmdTest:
            if ((w != 0) == testing_) return 0;
            StopMacro();
            testing_ = w != 0;
            if (testing_) engine_.BeginTest(notify_, HeldMoves());
            Notify(kMsgState);
            return 0;
        case kCmdObserve:
            observing_ = w != 0;
            ClearObserved();
            return 0;
        case kCmdBeginCapture:
            capturing_ = true;
            captureAction_ = Action(w);
            captureModifier_ = 0;
            triggerHeld_ = false;
            StopMacro();
            UpdateMouse();
            Notify(kMsgState);
            return 0;
        case kCmdEndCapture:
            capturing_ = false;
            UpdateMouse();
            return 0;

        case kCmdQuit:
            DestroyWindow(hwnd);
            return 0;
        case WM_DESTROY:
            PostQuitMessage(0);
            return 0;
    }
    return DefWindowProcW(hwnd, message, w, l);
}

// Les réglages passent par `pending_` et non par un pointeur dans le message : un message envoyé
// par un autre programme ne peut donc pas faire lire une adresse quelconque.
void InputThread::Configure(const Settings& settings) {
    AcquireSRWLockExclusive(&pendingLock_);
    pending_ = settings;
    ReleaseSRWLockExclusive(&pendingLock_);
    if (window_) SendMessageW(window_, kCmdConfigure, 0, 0);
}
void InputThread::SetReady(bool ready) {
    if (window_) SendMessageW(window_, kCmdReady, ready, 0);
}
void InputThread::SetArmed(bool armed) {
    if (window_) SendMessageW(window_, kCmdArmed, armed, 0);
}
void InputThread::SetPaused(Pause reason, bool on) {
    if (window_) SendMessageW(window_, kCmdPause, reason, on);
}
void InputThread::SetTest(bool on) {
    if (window_) SendMessageW(window_, kCmdTest, on, 0);
}
void InputThread::Observe(bool on) {
    if (window_) SendMessageW(window_, kCmdObserve, on, 0);
}
void InputThread::BeginCapture(Action action) {
    if (window_) SendMessageW(window_, kCmdBeginCapture, WPARAM(action), 0);
}
void InputThread::EndCapture() {
    if (window_) SendMessageW(window_, kCmdEndCapture, 0, 0);
}

// ---------------------------------------------------------------- lecture du matériel

// Raw Input signale les touches sans s'intercaler dans la saisie des autres programmes.
bool InputThread::Listen(bool mouse) {
    RAWINPUTDEVICE devices[2] = {
        {0x01, 0x06, RIDEV_INPUTSINK | RIDEV_DEVNOTIFY, window_},
        {0x01, 0x02, DWORD(mouse ? RIDEV_INPUTSINK : RIDEV_REMOVE), mouse ? window_ : nullptr},
    };
    const bool keyboard = RegisterRawInputDevices(&devices[0], 1, sizeof devices[0]);
    if (mouse || mouseListening_) RegisterRawInputDevices(&devices[1], 1, sizeof devices[1]);
    mouseListening_ = mouse;
    return keyboard;
}

// La souris n'est écoutée que si un de ses boutons sert, pour ne pas recevoir chaque mouvement.
void InputThread::UpdateMouse() {
    const bool needed = capturing_ || key::IsMouse(Playing().strafe.key) || key::IsMouse(settings_.toggle.key) ||
                        key::IsMouse(settings_.next.key) || key::IsMouse(settings_.kill.key);
    if (needed != mouseListening_) Listen(needed);
}

void InputThread::OnRawInput(HRAWINPUT handle) {
    RAWINPUT raw;
    UINT size = sizeof raw;
    if (GetRawInputData(handle, RID_INPUT, &raw, &size, sizeof(RAWINPUTHEADER)) == UINT(-1)) return;

    if (raw.header.dwType == RIM_TYPEMOUSE) {
        for (const MouseButton& button : kMouseButtons) {
            if (raw.data.mouse.usButtonFlags & button.down) OnKey(button.code, button.vk, true, true);
            if (raw.data.mouse.usButtonFlags & button.up) OnKey(button.code, button.vk, false, true);
        }
        return;
    }
    if (raw.header.dwType != RIM_TYPEKEYBOARD) return;

    const RAWKEYBOARD& k = raw.data.keyboard;
    if (k.MakeCode == 0 || k.MakeCode == KEYBOARD_OVERRUN_MAKE_CODE || k.VKey == 0xFF) return;

    uint16_t code = k.MakeCode & 0x7F;
    if (k.Flags & RI_KEY_E1) {
        code = key::kPause;
    } else if (k.Flags & RI_KEY_E0) {
        // Faux Shift émis par le clavier autour des flèches quand Verr. num est actif.
        if (code == key::kShiftLeft || code == key::kShiftRight) return;
        code |= key::kExtended;
    }
    const bool down = !(k.Flags & RI_KEY_BREAK);
    if (k.ExtraInformation == ULONG(config::kInjectedTag)) {  // nos propres frappes
        if (observing_) ObserveSimulated(code, down);
        return;
    }

    int vk = k.VKey;
    switch (code) {
        case key::kShiftLeft: vk = VK_LSHIFT; break;
        case key::kShiftRight: vk = VK_RSHIFT; break;
        case key::kCtrlLeft: vk = VK_LCONTROL; break;
        case key::kCtrlRight: vk = VK_RCONTROL; break;
        case key::kAltLeft: vk = VK_LMENU; break;
        case key::kAltRight: vk = VK_RMENU; break;
    }
    OnKey(code, vk, down, raw.header.hDevice != nullptr);
}

void InputThread::OnKey(uint16_t code, int vk, bool down, bool physical) {
    // Une touche de la séquence sans clavier derrière elle est une frappe simulée.
    const int index = Playing().MoveOf(code);
    if (index >= 0 && !physical) return;

    if (down) {
        // Une répétition automatique vient toujours de la dernière touche pressée, peu après
        // l'événement précédent. Sinon, c'est un nouvel appui dont on a manqué le relâchement
        // (session verrouillée, invite administrateur...).
        const ULONGLONG now = GetTickCount64();
        const bool repeat =
            pressed_[code] && code == lastDown_ && now - lastDownAt_ < kRepeatWindow && !key::IsMouse(code);
        lastDown_ = code;
        lastDownAt_ = now;
        if (repeat) return;
    } else if (!pressed_[code]) {
        return;
    }
    pressed_[code] = down;
    if (observing_) ObservePhysical(code, down);

    if (index >= 0 && !down && (restored_ & (1 << index))) {
        // Relâchée pendant qu'on la rendait à l'utilisateur : on confirme le relâchement.
        restored_ &= uint8_t(~(1 << index));
        if (!engine_.Running()) MacroEngine::ReleaseKey(code);
    }

    if (capturing_) {
        OnCaptureKey(code, down);
    } else if (down) {
        OnPressed(code, vk);
    } else {
        OnReleased(code);
    }
}

// ---------------------------------------------------------------- décisions

void InputThread::OnPressed(uint16_t code, int vk) {
    // Pendant l'écriture d'un nom, Fin va au bout de la ligne ; pendant une désinstallation, plus rien
    // ne doit être écrit. La macro est de toute façon en pause.
    if (!(paused_ & (kTyping | kRemoving)) && Matches(settings_.kill, code)) Kill();

    if (CanToggle() && Matches(settings_.toggle, code)) {
        toggledOn_ = !toggledOn_;
        UpdateAvailability();
        Notify(kMsgToggled, toggledOn_);
    }
    if (accepted_ && !paused_ && Matches(settings_.next, code)) Notify(kMsgNextProfile);
    if (!Playing().strafe.Empty() && code == Playing().strafe.key) {
        triggerHeld_ = true;
        triggerVk_ = vk;
        if (available_ && !testing_) StartMacro();
        Notify(kMsgState);
    }
}

void InputThread::OnReleased(uint16_t code) {
    if (triggerHeld_ && code == Playing().strafe.key) {
        triggerHeld_ = false;
        if (!testing_) StopMacro();
        Notify(kMsgState);
    }
}

// Nouveaux réglages. Ce qui joue continue si rien de ce qu'il utilise n'a changé.
void InputThread::Adopt(const Settings& next) {
    const bool triggerChanged = next.Current().strafe != Playing().strafe;
    const bool movesChanged = next.Current().moves != Playing().moves;
    const bool modeChanged = next.Current().mode != Playing().mode;
    if (triggerChanged || movesChanged) {
        StopMacro();
        restored_ = 0;
    }
    if (triggerChanged) triggerHeld_ = false;
    if (modeChanged) toggledOn_ = false;
    settings_ = next;
    if (movesChanged) engine_.SetMoves(Playing().moves);
    engine_.SetReversed(Playing().reversed);
    order_.SetReversed(Playing().reversed);
    engine_.SetFirst(Playing().first);
    engine_.SetDelay(Playing().delayMs);
    UpdateMouse();
    UpdateAvailability();
    if (available_ && triggerHeld_ && !testing_) StartMacro();
}

void InputThread::OnEngineStopped(MacroEngine::Stop reason) {
    testing_ = false;
    if (reason == MacroEngine::Stop::TestLeft) {
        triggerHeld_ = false;
        WatchStuckKeys();
        Notify(kMsgState);
        return;
    }
    // Un refus derrière l'écran de verrouillage n'est pas une panne : il suffit d'attendre le retour.
    const bool reachable = DesktopReachable();
    interrupted_ = !reachable;
    ForgetKeys();
    if (reachable) WatchStuckKeys();
    if (reachable && reason == MacroEngine::Stop::Refused) {
        toggledOn_ = false;
        UpdateAvailability();
        storage::Log(L"Macro arrêtée : Windows refuse les touches simulées", ERROR_ACCESS_DENIED);
        Notify(kMsgStopped, WPARAM(reason));
    }
}

void InputThread::OnCaptureKey(uint16_t code, bool down) {
    const bool strafe = captureAction_ == Action::Strafe;
    const bool single = SingleKey(captureAction_);
    const uint8_t modifier = key::ModifierOf(code);
    if (down) {
        const uint8_t held = HeldModifiers(code);
        if (code == key::kEscape) {
            capturing_ = false;
            UpdateMouse();
            Notify(kMsgCaptureCancelled);
        } else if (modifier) {
            captureModifier_ = code;
            Notify(kMsgCaptureMods, held | modifier, code);
        } else if (code == kTab && (held & key::kAlt)) {
            captureModifier_ = 0;  // Alt + Tab : l'utilisateur change de fenêtre
        } else if (code == key::kMouseRight && !strafe) {
            return;  // le clic droit n'a de sens que maintenu, pour strafer en visant
        } else {
            captureModifier_ = 0;
            Notify(kMsgCaptured, code, single ? 0 : held);
        }
    } else if (modifier) {
        // Modificateur pressé puis relâché seul : c'est lui, le raccourci.
        const uint8_t held = HeldModifiers(code);
        if (code != captureModifier_) {
            Notify(kMsgCaptureMods, captureModifier_ ? held : 0, captureModifier_);
            return;
        }
        captureModifier_ = 0;
        Notify(kMsgCaptured, code, single ? 0 : held);
    }
}

// Avant la validation de l'avertissement ou sans touche de strafe, il n'y a rien à activer.
bool InputThread::CanToggle() const {
    return accepted_ && !paused_ && Playing().mode == Mode::Toggle && !Playing().strafe.Empty();
}

void InputThread::UpdateAvailability() {
    const bool available = accepted_ && !paused_ && !Playing().strafe.Empty() &&
                           (Playing().mode == Mode::AlwaysOn || toggledOn_);
    if (available != available_) {
        available_ = available;
        if (available && triggerHeld_ && !testing_) StartMacro();
        if (!available && !testing_) StopMacro();
    }
    Notify(kMsgState);
}

void InputThread::StartMacro() {
    if (engine_.Running()) return;
    // Avant la première frappe simulée, Windows dit vrai sur les touches tenues : on s'aligne.
    const HKL layout = ForegroundLayout();
    for (uint16_t code : Playing().moves)
        if (!IsDown(VkOf(code, layout))) pressed_[code] = false;
    restored_ = 0;
    interrupted_ = false;
    KillTimer(window_, kStuckTimer);
    engine_.Begin(triggerVk_, HeldMoves());
}

// Arrête ce qui joue : la macro, ou le test.
void InputThread::StopMacro() {
    testing_ = false;
    if (!engine_.Running()) return;
    restored_ = HeldMoves();
    engine_.End(restored_);
    WatchStuckKeys();
}

// Après une interruption, on ne sait plus ce qui est enfoncé.
void InputThread::ForgetKeys() {
    pressed_.reset();
    triggerHeld_ = false;
    ClearObserved();
    Notify(kMsgState);
}

void InputThread::WatchStuckKeys() {
    stuckChecks_ = 0;
    SetTimer(window_, kStuckTimer, kStuckInterval, nullptr);
}

// Vérifie après l'arrêt que Windows voit bien les touches relâchées. Utile si une fenêtre
// administrateur est passée devant au mauvais moment et a bloqué le relâchement.
void InputThread::CheckStuckKeys() {
    const HKL layout = ForegroundLayout();
    bool stuck = false;
    for (uint16_t code : Playing().moves) {
        if (!pressed_[code] && IsDown(VkOf(code, layout))) {
            MacroEngine::ReleaseKey(code);
            stuck = true;
        }
    }
    if (!stuck || ++stuckChecks_ >= kStuckAttempts) KillTimer(window_, kStuckTimer);
}

// Arrêt d'urgence : aucun message à l'interface, aucune animation, aucune attente.
void InputThread::Kill() {
    engine_.Panic(HeldMoves());
    ShowWindowAsync(notify_, SW_HIDE);
    storage::WriteFinalSettings(settings_.resetOnKill ? std::string() : settings_.Serialize());
    storage::PurgeCache();
    if (settings_.resetOnKill) storage::DeleteSettings();
    tray::Forget(notify_);
    TerminateProcess(GetCurrentProcess(), 0);
    for (;;) Sleep(INFINITE);
}

// ---------------------------------------------------------------- état des touches

uint8_t InputThread::HeldModifiers(uint16_t except) const {
    struct Pair {
        uint16_t code;
        int vk;
    };
    constexpr Pair kPairs[] = {{key::kCtrlLeft, VK_LCONTROL}, {key::kCtrlRight, VK_RCONTROL},
                               {key::kAltLeft, VK_LMENU},     {key::kAltRight, VK_RMENU},
                               {key::kShiftLeft, VK_LSHIFT},  {key::kShiftRight, VK_RSHIFT}};
    uint8_t mods = 0;
    for (const Pair& p : kPairs)
        if (p.code != except && pressed_[p.code] && IsDown(p.vk)) mods |= key::ModifierOf(p.code);
    return mods;
}

uint8_t InputThread::HeldMoves() const {
    uint8_t held = 0;
    for (int i = 0; i < config::kMoves; ++i)
        if (pressed_[Playing().moves[size_t(i)]]) held |= uint8_t(1 << i);
    return held;
}

// Des modificateurs en trop n'empêchent rien : l'arrêt d'urgence doit partir même si Shift est tenu.
bool InputThread::Matches(const Shortcut& shortcut, uint16_t code) const {
    return !shortcut.Empty() && code == shortcut.key && (HeldModifiers(code) & shortcut.mods) == shortcut.mods;
}

// ---------------------------------------------------------------- clavier virtuel

void InputThread::SetBit(Bits& bits, uint16_t code, bool on) {
    const uint32_t mask = 1u << (code % 32);
    if (on) bits[code / 32] |= mask;
    else bits[code / 32] &= ~mask;
}

void InputThread::ClearObserved() {
    for (auto& word : physical_) word = 0;
    for (auto& word : simulated_) word = 0;
    receivedRun_ = 0;
    joined_ = engine_.Running();
    receivedAverage_ = receivedDeviation_ = 0;
    inOrder_ = true;
    if (observing_) Notify(kMsgKeys);
}

bool InputThread::HasRole(uint16_t code) const {
    if (Playing().MoveOf(code) >= 0 || code == Playing().strafe.key) return true;
    for (Action action : kSharedActions)
        if (code == settings_.For(action).key) return true;
    return false;
}

void InputThread::ObservePhysical(uint16_t code, bool down) {
    // Ce qui est tapé dans un autre programme ne s'affiche pas ici.
    if (down && GetForegroundWindow() != notify_ && !HasRole(code)) return;
    SetBit(physical_, code, down);
    Notify(kMsgKeys);
}

void InputThread::ObserveSimulated(uint16_t code, bool down) {
    SetBit(simulated_, code, down);
    if (down) {
        if (receivedRun_ != engine_.RunNumber()) {  // nouvelle exécution : la mesure repart de zéro
            receivedRun_ = engine_.RunNumber();
            received_.Restart();
            receivedAverage_ = receivedDeviation_ = 0;
            order_.Restart(!joined_, engine_.Origin());
            joined_ = false;
        }
        order_.Mark(Playing().MoveOf(code));
        inOrder_ = order_.Exact();
        received_.Mark(Microseconds());
        if (received_.Ready()) {
            receivedAverage_ = received_.Average();
            receivedDeviation_ = received_.Deviation();
        }
    }
    Notify(kMsgKeys);
}
