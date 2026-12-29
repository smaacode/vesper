// Tests du moteur de macro. Les quelques fonctions de Windows dont il dépend sont remplacées ici :
// on peut donc refuser un envoi, changer de fenêtre ou relâcher une touche au moment voulu.
#include <windows.h>

#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <mutex>
#include <vector>

namespace fake {

struct Event {
    uint16_t code;
    bool down;
    double at;  // millisecondes
};

std::mutex guard;
std::vector<Event> events;
std::atomic<bool> refuse{false};
std::atomic<bool> held{true};
std::atomic<HWND> front{nullptr};

double Now() {
    LARGE_INTEGER t, f;
    QueryPerformanceCounter(&t);
    QueryPerformanceFrequency(&f);
    return double(t.QuadPart) * 1000 / double(f.QuadPart);
}

UINT Send(UINT count, INPUT* batch, int) {
    if (refuse) {
        SetLastError(ERROR_ACCESS_DENIED);
        return 0;
    }
    const std::lock_guard<std::mutex> lock(guard);
    for (UINT i = 0; i < count; ++i) {
        const KEYBDINPUT& k = batch[i].ki;
        events.push_back({uint16_t(k.wScan | ((k.dwFlags & KEYEVENTF_EXTENDEDKEY) ? 0x100 : 0)),
                          !(k.dwFlags & KEYEVENTF_KEYUP), Now()});
    }
    return count;
}
HWND Foreground() { return front; }
SHORT AsyncKey(int) { return held ? SHORT(0x8000) : SHORT(0); }

}  // namespace fake

#define SendInput fake::Send
#define GetForegroundWindow fake::Foreground
#define GetAsyncKeyState fake::AsyncKey
#include "input/MacroEngine.cpp"
#undef SendInput
#undef GetForegroundWindow
#undef GetAsyncKeyState

namespace storage {
void Log(const wchar_t*, unsigned long) {}
}
HMODULE sys::Library(const wchar_t*) { return nullptr; }

namespace {

int g_checks = 0, g_failures = 0;
void Check(bool passed, const char* what, int line) {
    ++g_checks;
    if (passed) return;
    ++g_failures;
    std::printf("ECHEC ligne %d : %s\n", line, what);
}
#define CHECK(condition) Check((condition), #condition, __LINE__)

constexpr UINT kStopped = WM_APP + 7;
constexpr config::Moves kArrows = {0x148, 0x14B, 0x150, 0x14D};
HWND g_window = nullptr;

std::vector<fake::Event> Take() {
    const std::lock_guard<std::mutex> lock(fake::guard);
    std::vector<fake::Event> taken;
    taken.swap(fake::events);
    return taken;
}

// Raison reçue, ou -1 si la macro ne s'est pas arrêtée d'elle-même.
int StopReason() {
    MSG message;
    return PeekMessageW(&message, g_window, kStopped, kStopped, PM_REMOVE) ? int(message.wParam) : -1;
}

struct Summary {
    bool ordered = true, alone = true, released = true;
    int presses = 0;
    double average = 0;
};

Summary Read(const std::vector<fake::Event>& events, const config::Moves& moves) {
    Summary s;
    std::vector<uint16_t> down;
    double first = 0, last = 0;
    for (const fake::Event& e : events) {
        if (e.down) {
            if (e.code != moves[size_t(s.presses % 4)]) s.ordered = false;
            if (!s.presses++) first = e.at;
            last = e.at;
            down.push_back(e.code);
            if (down.size() > 1) s.alone = false;
        } else {
            for (size_t i = 0; i < down.size(); ++i)
                if (down[i] == e.code) down.erase(down.begin() + std::ptrdiff_t(i--));
        }
    }
    s.released = down.empty();
    s.average = s.presses > 1 ? (last - first) / (s.presses - 1) : 0;
    return s;
}

void PlaysInOrder(MacroEngine& engine, const config::Moves& moves, int delay, bool reversed) {
    engine.SetMoves(moves);
    engine.SetReversed(reversed);
    engine.SetDelay(delay);
    const config::Moves played = reversed ? config::Moves{moves[0], moves[3], moves[2], moves[1]} : moves;
    Take();
    engine.Begin(VK_F6, 0);
    Sleep(DWORD(delay * 13));
    CHECK(engine.Running() && engine.Step() >= 0 && engine.Origin() == 0);
    CHECK(engine.Average() > 0 && std::abs(int(engine.Average()) - delay * 1000) < 2500);
    engine.End(0);
    CHECK(!engine.Running() && engine.Step() == -1);
    const Summary s = Read(Take(), played);
    CHECK(s.ordered && s.alone && s.released && s.presses >= 11);
    CHECK(s.average > delay - 1.5 && s.average < delay + 1.5);
    Sleep(40);
    CHECK(Take().empty() && StopReason() == -1);  // plus rien après l'arrêt
    engine.SetReversed(false);
}

// Le sens change en pleine macro : ni arrêt, ni touche sautée ou doublée, et la cadence ne bouge pas.
void TurnsWhilePlaying(MacroEngine& engine) {
    engine.SetMoves(config::kDefaultMoves);
    engine.SetDelay(40);
    Take();
    engine.Begin(VK_F6, 0);
    const uint32_t run = engine.RunNumber();
    for (bool reversed : {true, false, true}) {
        Sleep(230);
        engine.SetReversed(reversed);
    }
    Sleep(230);
    CHECK(engine.Running() && engine.RunNumber() == run && StopReason() == -1);
    engine.End(0);
    const auto events = Take();
    const Summary s = Read(events, config::kDefaultMoves);
    CHECK(s.alone && s.released && s.presses >= 21);
    CHECK(s.average > 38.5 && s.average < 41.5);

    int previous = -1, turns = 0, strange = 0;
    bool backwards = false;
    double last = 0, shortest = 1000, longest = 0;
    for (const fake::Event& e : events) {
        if (!e.down) continue;
        int move = 0;
        while (move < config::kMoves - 1 && config::kDefaultMoves[size_t(move)] != e.code) ++move;
        if (previous >= 0) {
            const bool back = move == config::NextMove(previous, true);
            if (!back && move != config::NextMove(previous, false)) ++strange;
            if (back != backwards) ++turns;
            backwards = back;
            shortest = std::min(shortest, e.at - last);
            longest = std::max(longest, e.at - last);
        }
        previous = move;
        last = e.at;
    }
    CHECK(strange == 0 && turns == 3 && backwards);
    CHECK(shortest > 30 && longest < 50);

    // Relancée, elle repart de la première touche, dans le dernier sens choisi.
    engine.Begin(VK_F6, 0);
    Sleep(230);
    engine.End(0);
    const Summary again = Read(Take(), {0x11, 0x20, 0x1F, 0x1E});
    CHECK(again.ordered && again.released && again.presses >= 5);
    engine.SetReversed(false);
}

// Touche de départ choisie : la macro part d'elle, dans les deux sens, à la même cadence. Les suites
// attendues sont écrites à la main, pas calculées comme le moteur les calcule.
void StartsFromChosenKey(MacroEngine& engine) {
    constexpr uint16_t Z = 0x11, Q = 0x1E, S = 0x1F, D = 0x20;
    const struct {
        int first;
        bool reversed;
        config::Moves played;
    } kCases[] = {{3, false, {D, Z, Q, S}}, {3, true, {D, S, Q, Z}}, {1, false, {Q, S, D, Z}},
                  {1, true, {Q, Z, D, S}},  {2, false, {S, D, Z, Q}}, {2, true, {S, Q, Z, D}}};
    engine.SetMoves(config::kDefaultMoves);
    engine.SetDelay(20);
    for (const auto& c : kCases) {
        engine.SetReversed(c.reversed);
        engine.SetFirst(c.first);
        Take();
        engine.Begin(VK_F6, 0);
        Sleep(260);
        CHECK(engine.Running() && engine.Origin() == c.first);
        engine.End(0);
        const Summary s = Read(Take(), c.played);
        CHECK(s.ordered && s.alone && s.released && s.presses >= 11);
        CHECK(s.average > 18.5 && s.average < 21.5);
        CHECK(StopReason() == -1);
    }

    // Changée pendant que la macro joue : l'exécution en cours n'est ni arrêtée ni décalée, sa cadence
    // ne bouge pas, et la suivante part de la nouvelle touche.
    engine.SetReversed(false);
    engine.SetFirst(0);
    engine.SetDelay(40);
    Take();
    engine.Begin(VK_F6, 0);
    const uint32_t run = engine.RunNumber();
    Sleep(230);
    engine.SetFirst(3);
    Sleep(230);
    CHECK(engine.Running() && engine.RunNumber() == run && engine.Origin() == 0 && StopReason() == -1);
    engine.End(0);
    const auto events = Take();
    const Summary same = Read(events, config::kDefaultMoves);
    CHECK(same.ordered && same.alone && same.released && same.presses >= 10);
    CHECK(same.average > 38.5 && same.average < 41.5);
    double last = 0, shortest = 1000, longest = 0;
    for (const fake::Event& e : events) {
        if (!e.down) continue;
        if (last > 0) {
            shortest = std::min(shortest, e.at - last);
            longest = std::max(longest, e.at - last);
        }
        last = e.at;
    }
    CHECK(shortest > 30 && longest < 50);
    engine.Begin(VK_F6, 0);
    Sleep(230);
    CHECK(engine.Origin() == 3);
    engine.End(0);
    const Summary next = Read(Take(), {D, Z, Q, S});
    CHECK(next.ordered && next.alone && next.released && next.presses >= 5);

    // Un rang hors de la séquence ne sort jamais des quatre touches : la macro part de la première.
    for (int wrong : {-1, config::kMoves, 99}) {
        engine.SetFirst(wrong);
        engine.Begin(VK_F6, 0);
        Sleep(130);
        CHECK(engine.Origin() == 0);
        engine.End(0);
        const Summary safe = Read(Take(), config::kDefaultMoves);
        CHECK(safe.ordered && safe.released && safe.presses >= 2);
    }
    engine.SetFirst(0);
}

// Windows refuse tout : la macro s'arrête seule, prévient, et repart normalement ensuite.
void StopsWhenRefused(MacroEngine& engine) {
    engine.SetMoves(config::kDefaultMoves);
    engine.SetDelay(30);
    engine.Begin(VK_F6, 0);
    Sleep(100);
    fake::refuse = true;
    Sleep(200);
    CHECK(!engine.Running() && engine.Step() == -1);
    CHECK(StopReason() == int(MacroEngine::Stop::Refused) && StopReason() == -1);
    fake::refuse = false;
    Take();
    engine.Begin(VK_F6, 0);
    Sleep(150);
    engine.End(0);
    const Summary s = Read(Take(), config::kDefaultMoves);
    CHECK(s.ordered && s.released && s.presses >= 4 && StopReason() == -1);
}

// Un refus isolé ne coupe rien.
void SurvivesOneRefusal(MacroEngine& engine) {
    engine.SetDelay(60);
    engine.Begin(VK_F6, 0);
    Sleep(70);
    fake::refuse = true;
    Sleep(60);
    fake::refuse = false;
    Sleep(150);
    CHECK(engine.Running() && StopReason() == -1);
    engine.End(0);
    Take();
}

// Le test ne sort jamais de la fenêtre de l'application.
void TestStaysInWindow(MacroEngine& engine) {
    engine.SetDelay(40);
    fake::held = false;  // aucune touche à maintenir
    fake::front = g_window;
    Take();
    engine.BeginTest(g_window, 0);
    Sleep(250);
    CHECK(engine.Running());
    fake::front = GetDesktopWindow();
    const double left = fake::Now();
    Sleep(150);
    CHECK(!engine.Running() && StopReason() == int(MacroEngine::Stop::TestLeft));
    const auto events = Take();
    const Summary s = Read(events, config::kDefaultMoves);
    CHECK(s.ordered && s.released && s.presses >= 5);
    for (const fake::Event& e : events) CHECK(!(e.down && e.at > left));
    engine.BeginTest(g_window, 0);  // lancé alors qu'une autre fenêtre est devant
    Sleep(60);
    CHECK(Read(Take(), config::kDefaultMoves).presses == 0 && StopReason() == int(MacroEngine::Stop::TestLeft));
    fake::held = true;
}

void ReleasesWhenMovesChange(MacroEngine& engine) {
    engine.SetDelay(200);
    Take();
    engine.Begin(VK_F6, 0);
    Sleep(50);
    engine.SetMoves(kArrows);
    CHECK(!engine.Running());
    const Summary s = Read(Take(), config::kDefaultMoves);
    CHECK(s.presses == 1 && s.released);
}

// Touche relâchée sans que Windows l'ait dit (écran verrouillé) : arrêt en deux pas.
void StopsWhenTriggerIsLost(MacroEngine& engine) {
    engine.SetMoves(config::kDefaultMoves);
    engine.SetDelay(30);
    Take();
    engine.Begin(VK_F6, 0);
    Sleep(100);
    CHECK(engine.Running());
    fake::held = false;
    Sleep(120);
    fake::held = true;
    CHECK(!engine.Running() && StopReason() == int(MacroEngine::Stop::TriggerLost));
    CHECK(Read(Take(), config::kDefaultMoves).released);
}

void GivesHeldKeysBack(MacroEngine& engine) {
    engine.SetDelay(50);
    Take();
    engine.Begin(VK_F6, 0b0010);  // Q est déjà tenue par l'utilisateur
    Sleep(120);
    engine.End(0b0010);
    const auto events = Take();
    CHECK(!events.empty() && events.front().code == 0x1E && !events.front().down);
    CHECK(!events.empty() && events.back().down == (events.back().code == 0x1E));
    bool held = false;
    for (const fake::Event& e : events)
        if (e.code == 0x1E) held = e.down;
    CHECK(held);
}

void PanicIsFinal(MacroEngine& engine) {
    engine.Begin(VK_F6, 0);
    Sleep(60);
    engine.Panic(0);
    CHECK(!engine.Running());
    Take();
    engine.Begin(VK_F6, 0);
    Sleep(80);
    CHECK(!engine.Running() && Take().empty());
}

}  // namespace

int main() {
    g_window = CreateWindowExW(0, L"STATIC", nullptr, 0, 0, 0, 0, 0, HWND_MESSAGE, nullptr, nullptr, nullptr);
    {
        MacroEngine engine;
        CHECK(g_window && engine.Start(g_window, kStopped));
        PlaysInOrder(engine, config::kDefaultMoves, 20, false);
        PlaysInOrder(engine, kArrows, 35, false);
        PlaysInOrder(engine, {0x12, 0x1F, 0x20, 0x21}, 50, false);
        PlaysInOrder(engine, config::kDefaultMoves, 20, true);
        PlaysInOrder(engine, kArrows, 35, true);
        TurnsWhilePlaying(engine);
        StartsFromChosenKey(engine);
        StopsWhenRefused(engine);
        SurvivesOneRefusal(engine);
        TestStaysInWindow(engine);
        ReleasesWhenMovesChange(engine);
        StopsWhenTriggerIsLost(engine);
        GivesHeldKeysBack(engine);
        PanicIsFinal(engine);
    }
    DestroyWindow(g_window);
    std::printf("%d verifications, %d echec(s)\n", g_checks, g_failures);
    return g_failures ? 1 : 0;
}
