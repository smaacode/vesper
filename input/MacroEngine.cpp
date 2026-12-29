#include "input/MacroEngine.h"

#include <algorithm>

#include "app/Storage.h"
#include "app/System.h"
#include "input/Key.h"

#ifndef CREATE_WAITABLE_TIMER_HIGH_RESOLUTION
#define CREATE_WAITABLE_TIMER_HIGH_RESOLUTION 0x00000002
#endif

namespace {

int64_t Frequency() {
    static const int64_t frequency = [] {
        LARGE_INTEGER f;
        QueryPerformanceFrequency(&f);
        return f.QuadPart;
    }();
    return frequency;
}

int64_t Now() {
    LARGE_INTEGER t;
    QueryPerformanceCounter(&t);
    return t.QuadPart;
}

int64_t Ticks(int milliseconds) { return int64_t(milliseconds) * Frequency() / 1000; }
int64_t Microseconds(int64_t ticks) {
    return ticks / Frequency() * 1'000'000 + ticks % Frequency() * 1'000'000 / Frequency();
}

// Windows 11 ralentit les programmes dont la fenêtre est masquée, et dégrade leurs minuteries.
// Ici la fenêtre est justement derrière le jeu quand la macro tourne : on demande l'exception.
void KeepPreciseInBackground() {
    constexpr ULONG kExecutionSpeed = 0x1, kIgnoreTimerResolution = 0x4;
    for (ULONG mechanism : {kExecutionSpeed, kIgnoreTimerResolution}) {
        PROCESS_POWER_THROTTLING_STATE state{};
        state.Version = PROCESS_POWER_THROTTLING_CURRENT_VERSION;
        state.ControlMask = mechanism;  // StateMask à zéro : ralentissement désactivé
        SetProcessInformation(GetCurrentProcess(), ProcessPowerThrottling, &state, sizeof state);
    }
}

INPUT KeyEvent(uint16_t code, bool down) {
    const bool extended = (code & key::kExtended) != 0;  // flèches et bloc de navigation
    const UINT scan = code & 0xFF;
    INPUT in{};
    in.type = INPUT_KEYBOARD;
    in.ki.wScan = WORD(scan);
    // Windows ignore wVk quand le code de scan est fourni ; Wine s'en sert.
    in.ki.wVk = WORD(MapVirtualKeyW(scan | (extended ? 0xE000u : 0u), MAPVK_VSC_TO_VK_EX));
    in.ki.dwFlags = KEYEVENTF_SCANCODE | (extended ? KEYEVENTF_EXTENDEDKEY : 0) | (down ? 0 : KEYEVENTF_KEYUP);
    in.ki.dwExtraInfo = config::kInjectedTag;
    return in;
}

// Un relâchement perdu laisserait une touche bloquée : on insiste si l'envoi est refusé.
void SendReleases(INPUT* batch, UINT count) {
    for (int attempt = 0; count && attempt < 3; ++attempt) {
        if (SendInput(count, batch, sizeof(INPUT)) == count) return;
        Sleep(1);
    }
    if (count) storage::Log(L"Le relâchement des touches simulées a été refusé par Windows", GetLastError());
}

}  // namespace

std::atomic<uint16_t> MacroEngine::moves_[config::kMoves] = {config::kDefaultMoves[0], config::kDefaultMoves[1],
                                                              config::kDefaultMoves[2], config::kDefaultMoves[3]};

bool MacroEngine::Start(HWND listener, UINT stopped) {
    listener_ = listener;
    stopped_ = stopped;
    wake_ = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    // Minuterie précise à la milliseconde, sans accélérer l'horloge de tout le système.
    timer_ = CreateWaitableTimerExW(nullptr, nullptr, CREATE_WAITABLE_TIMER_HIGH_RESOLUTION, TIMER_ALL_ACCESS);
    if (!timer_) {  // avant Windows 10 1803
        timer_ = CreateWaitableTimerExW(nullptr, nullptr, 0, TIMER_ALL_ACCESS);
        using BeginPeriod = UINT(WINAPI*)(UINT);
        if (const auto precise = sys::Import<BeginPeriod>(L"winmm.dll", "timeBeginPeriod")) precise(1);
    }
    if (!wake_ || !timer_) return false;
    KeepPreciseInBackground();
    thread_ = CreateThread(nullptr, 0, ThreadMain, this, 0, nullptr);
    if (!thread_) return false;
    SetThreadPriority(thread_, THREAD_PRIORITY_TIME_CRITICAL);  // presque toujours endormi
    return true;
}

void MacroEngine::Shutdown() {
    if (thread_) {
        Panic(0);
        quit_ = true;
        SetEvent(wake_);
        WaitForSingleObject(thread_, 2000);
        CloseHandle(thread_);
        thread_ = nullptr;
    }
    if (wake_) CloseHandle(wake_);
    if (timer_) CloseHandle(timer_);
    wake_ = timer_ = nullptr;
}

void MacroEngine::SetDelay(int milliseconds) {
    if (milliseconds < config::kDelayMin) milliseconds = config::kDelayMin;
    if (milliseconds > config::kDelayMax) milliseconds = config::kDelayMax;
    if (delayMs_.exchange(milliseconds) != milliseconds && wake_) SetEvent(wake_);
}

void MacroEngine::SetMoves(const config::Moves& moves) {
    AcquireSRWLockExclusive(&lock_);
    wanted_ = false;
    ReleaseLocked(0);
    for (int i = 0; i < config::kMoves; ++i) moves_[i] = moves[size_t(i)];
    ReleaseSRWLockExclusive(&lock_);
}

void MacroEngine::Begin(int triggerVk, uint8_t heldMask) { Launch(triggerVk, heldMask, nullptr); }
void MacroEngine::BeginTest(HWND window, uint8_t heldMask) { Launch(0, heldMask, window); }

void MacroEngine::Launch(int triggerVk, uint8_t heldMask, HWND only) {
    AcquireSRWLockExclusive(&lock_);
    if (!blocked_ && !wanted_) {
        // Les touches déjà tenues sont relâchées d'abord, pour partir d'une séquence propre.
        INPUT batch[config::kMoves];
        UINT count = 0;
        for (int i = 0; i < config::kMoves; ++i)
            if (heldMask & (1 << i)) batch[count++] = KeyEvent(moves_[i], false);
        if (count) SendInput(count, batch, sizeof(INPUT));
        touched_ |= heldMask;
        failures_ = 0;
        only_ = only;
        triggerVk_ = triggerVk;
        ++run_;
        wanted_ = true;
    }
    ReleaseSRWLockExclusive(&lock_);
    SetEvent(wake_);
}

void MacroEngine::End(uint8_t heldMask) {
    AcquireSRWLockExclusive(&lock_);
    wanted_ = false;
    ReleaseLocked(heldMask);
    ReleaseSRWLockExclusive(&lock_);
    if (wake_) SetEvent(wake_);
}

void MacroEngine::Panic(uint8_t heldMask) {
    AcquireSRWLockExclusive(&lock_);
    blocked_ = true;
    wanted_ = false;
    ReleaseLocked(heldMask);
    ReleaseSRWLockExclusive(&lock_);
    if (wake_) SetEvent(wake_);
}

void MacroEngine::ReleaseLocked(uint8_t heldMask) {
    INPUT batch[config::kMoves];
    UINT count = 0;
    for (int i = 0; i < config::kMoves; ++i)
        if (touched_ & (1 << i)) batch[count++] = KeyEvent(moves_[i], (heldMask >> i) & 1);
    SendReleases(batch, count);
    touched_ = 0;
    step_ = -1;
}

void MacroEngine::StopLocked(Stop reason) {
    wanted_ = false;
    ReleaseLocked(0);
    PostMessageW(listener_, stopped_, WPARAM(reason), 0);
}

void MacroEngine::ReleaseKey(uint16_t code) {
    INPUT in = KeyEvent(code, false);
    SendReleases(&in, 1);
}

void MacroEngine::ReleaseEverything() {
    INPUT batch[config::kMoves];
    for (int i = 0; i < config::kMoves; ++i) batch[i] = KeyEvent(moves_[i], false);
    SendInput(config::kMoves, batch, sizeof(INPUT));
}

bool MacroEngine::Press(int index, uint32_t run) {
    AcquireSRWLockExclusive(&lock_);
    bool go = wanted_ && !blocked_ && run == run_;
    if (go && only_ && GetForegroundWindow() != only_) {
        StopLocked(Stop::TestLeft);
        go = false;
    }
    if (go) {
        // Relâchement et appui partent ensemble : jamais deux touches, jamais de trou.
        INPUT batch[2];
        UINT count = 0;
        const int previous = step_;
        if (previous >= 0) batch[count++] = KeyEvent(moves_[previous], false);
        batch[count++] = KeyEvent(moves_[index], true);
        touched_ |= uint8_t(1 << index);
        step_ = index;
        failures_ = SendInput(count, batch, sizeof(INPUT)) == count ? 0 : failures_ + 1;
        if (failures_ >= config::kMaxSendFailures) {  // insister ne servirait à rien
            StopLocked(Stop::Refused);
            go = false;
        }
    }
    ReleaseSRWLockExclusive(&lock_);
    return go;
}

void MacroEngine::Play(uint32_t run) {
    const HANDLE waits[] = {wake_, timer_};
    int64_t pressedAt = 0;  // heure prévue de la touche en cours
    int index = first_;
    origin_ = index;  // avant le premier envoi : qui voit arriver la touche connaît déjà son rang
    bool triggerSeen = false;
    int triggerMisses = 0;
    cadence_.Restart();
    average_ = deviation_ = 0;

    while (Press(index, run)) {
        const int64_t now = Now();
        if (!pressedAt) pressedAt = now;
        cadence_.Mark(Microseconds(now));
        if (cadence_.Ready()) {
            average_ = cadence_.Average();
            deviation_ = cadence_.Deviation();
        }
        for (;;) {
            if (!wanted_ || run != run_) return;
            // Recalculé à chaque réveil : un nouveau délai s'applique à la touche en cours.
            const int64_t left = pressedAt + Ticks(delayMs_) - Now();
            if (left <= 0) break;
            LARGE_INTEGER due;
            due.QuadPart = -(left * 10'000'000 / Frequency());
            if (due.QuadPart == 0) break;
            SetWaitableTimer(timer_, &due, 0, nullptr, nullptr, FALSE);
            WaitForMultipleObjects(2, waits, FALSE, INFINITE);
        }

        // L'échéance suivante part de l'heure prévue, pas de l'heure de réveil : pas de dérive.
        // Après un vrai retard, on ne rattrape pas : une touche trop brève passerait inaperçue.
        const int64_t step = Ticks(delayMs_);
        pressedAt = std::max(pressedAt + step, Now() - step / 4);

        // Filet de sécurité : la touche n'est plus enfoncée mais personne ne nous l'a dit.
        if (!triggerVk_ || (GetAsyncKeyState(triggerVk_) & 0x8000)) {
            triggerSeen = true;
            triggerMisses = 0;
        } else if (triggerSeen && ++triggerMisses >= 2) {
            AcquireSRWLockExclusive(&lock_);
            if (wanted_ && run == run_) StopLocked(Stop::TriggerLost);
            ReleaseSRWLockExclusive(&lock_);
            return;
        }
        index = config::NextMove(index, reversed_);
    }
}

void MacroEngine::Loop() {
    while (!quit_) {
        WaitForSingleObject(wake_, INFINITE);
        while (wanted_ && !quit_) Play(run_);
    }
}

DWORD WINAPI MacroEngine::ThreadMain(void* self) {
    static_cast<MacroEngine*>(self)->Loop();
    return 0;
}
