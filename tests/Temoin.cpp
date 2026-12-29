// Fenêtre témoin : elle reçoit les touches comme le ferait un jeu et vérifie ce que la macro envoie.
// Gardez-la au premier plan, maintenez votre touche de strafe, puis relâchez-la.
//
//   temoin.exe                        affiche l'ordre, la cadence et les touches restées enfoncées
//   temoin.exe --journal fichier.txt  écrit en plus chaque événement : temps en ms, D ou U, code, origine
#include <windows.h>
#include <shellapi.h>

#include <bitset>
#include <cstdio>

#include "app/Config.h"

namespace {

FILE* g_journal = nullptr;
int g_presses = 0, g_outOfOrder = 0;
double g_previous = 0, g_shortest = 0, g_longest = 0, g_total = 0;
unsigned g_sequence[config::kMoves] = {};  // les touches changent d'un profil à l'autre : le premier tour les apprend
std::bitset<512> g_down;

double Milliseconds() {
    static LARGE_INTEGER frequency, start;
    LARGE_INTEGER now;
    if (!frequency.QuadPart) {
        QueryPerformanceFrequency(&frequency);
        QueryPerformanceCounter(&start);
    }
    QueryPerformanceCounter(&now);
    return double(now.QuadPart - start.QuadPart) * 1000 / double(frequency.QuadPart);
}

void Reset() {
    g_presses = g_outOfOrder = 0;
    g_previous = g_shortest = g_longest = g_total = 0;
}

void Record(WPARAM vk, LPARAM info, bool down) {
    const double now = Milliseconds();
    const unsigned scan = (info >> 16) & 0x1FF;
    const bool ours = ULONG_PTR(GetMessageExtraInfo()) == config::kInjectedTag;
    const bool repeat = down && (info & (1 << 30));
    if (g_journal) {
        std::fprintf(g_journal, "%.3f %c %03X %02X %s\n", now, down ? (repeat ? 'R' : 'D') : 'U', scan, unsigned(vk),
                     ours ? "macro" : "clavier");
        std::fflush(g_journal);
    }
    if (!ours || repeat) return;

    g_down[scan] = down;
    if (!down) return;
    if (g_presses && now - g_previous > 1000) Reset();  // un nouvel essai commence
    if (g_presses) {
        const double gap = now - g_previous;
        if (g_presses == 1 || gap < g_shortest) g_shortest = gap;
        if (gap > g_longest) g_longest = gap;
        g_total += gap;
    }
    unsigned& expected = g_sequence[g_presses % config::kMoves];
    if (g_presses < config::kMoves) expected = scan;
    else if (expected != scan) ++g_outOfOrder;
    g_previous = now;
    ++g_presses;
}

void Paint(HWND hwnd) {
    PAINTSTRUCT paint;
    const HDC dc = BeginPaint(hwnd, &paint);
    RECT area;
    GetClientRect(hwnd, &area);
    FillRect(dc, &area, reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1));

    wchar_t text[640];
    swprintf(text, ARRAYSIZE(text),
             L"Gardez cette fenêtre au premier plan et maintenez votre touche de strafe.\n\n"
             L"Touches reçues : %d\nDans le désordre : %d\n"
             L"Intervalle moyen : %.1f ms (de %.1f à %.1f)\nEnfoncées en ce moment : %d",
             g_presses, g_outOfOrder, g_presses > 1 ? g_total / (g_presses - 1) : 0.0, g_shortest, g_longest,
             int(g_down.count()));
    InflateRect(&area, -16, -14);
    SelectObject(dc, GetStockObject(DEFAULT_GUI_FONT));
    SetBkMode(dc, TRANSPARENT);
    DrawTextW(dc, text, -1, &area, DT_LEFT | DT_WORDBREAK);
    EndPaint(hwnd, &paint);
}

LRESULT CALLBACK WindowProc(HWND hwnd, UINT message, WPARAM w, LPARAM l) {
    switch (message) {
        case WM_KEYDOWN:
        case WM_SYSKEYDOWN:
        case WM_KEYUP:
        case WM_SYSKEYUP:
            Record(w, l, message == WM_KEYDOWN || message == WM_SYSKEYDOWN);
            InvalidateRect(hwnd, nullptr, FALSE);
            return 0;
        case WM_PAINT: Paint(hwnd); return 0;
        case WM_DESTROY: PostQuitMessage(0); return 0;
        default: return DefWindowProcW(hwnd, message, w, l);
    }
}

}  // namespace

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int) {
    int count = 0;
    wchar_t** arguments = CommandLineToArgvW(GetCommandLineW(), &count);
    if (arguments && count == 3 && lstrcmpW(arguments[1], L"--journal") == 0)
        g_journal = _wfopen(arguments[2], L"w");
    LocalFree(arguments);
    Milliseconds();

    WNDCLASSW wc{};
    wc.lpfnWndProc = WindowProc;
    wc.hInstance = instance;
    wc.hCursor = LoadCursorW(nullptr, MAKEINTRESOURCEW(32512) /* IDC_ARROW */);
    wc.lpszClassName = L"Macro.Temoin";
    RegisterClassW(&wc);
    const HWND window = CreateWindowW(wc.lpszClassName, L"Témoin de la macro", WS_OVERLAPPEDWINDOW | WS_VISIBLE, 40, 40,
                                      440, 220, nullptr, nullptr, instance, nullptr);
    if (!window) return 1;

    MSG msg;
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) DispatchMessageW(&msg);
    if (g_journal) std::fclose(g_journal);
    return 0;
}
