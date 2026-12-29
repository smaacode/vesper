#include "app/Tray.h"

#include <mmsystem.h>
#include <shellapi.h>

#include <cmath>
#include <cstdint>

#include "app/System.h"
#include "res/resource.h"
#include "ui/Strings.h"

namespace tray {

namespace {

constexpr UINT kId = 1;
constexpr UINT kLinger = 15000;  // durée maximale d'une icône provisoire
constexpr DWORD kPatience = 250;

NOTIFYICONDATAW Data(HWND owner, UINT flags) {
    NOTIFYICONDATAW data{};
    data.cbSize = sizeof data;
    data.hWnd = owner;
    data.uID = kId;
    data.uFlags = flags;
    data.uVersion = NOTIFYICON_VERSION_4;
    return data;
}

template <size_t N>
void Copy(wchar_t (&to)[N], const std::wstring& from) {
    lstrcpynW(to, from.c_str(), int(N));
}

DWORD WINAPI Delete(void* owner) {
    NOTIFYICONDATAW data = Data(static_cast<HWND>(owner), 0);
    return DWORD(Shell_NotifyIconW(NIM_DELETE, &data));
}

HMENU Build(const std::vector<Entry>& entries) {
    const HMENU menu = CreatePopupMenu();
    for (const Entry& e : entries) {
        const UINT state = (e.checked ? MF_CHECKED : 0u) | (e.enabled ? 0u : MF_GRAYED);
        if (!e.children.empty())
            AppendMenuW(menu, MF_POPUP | state, reinterpret_cast<UINT_PTR>(Build(e.children)), e.label.c_str());
        else if (e.id) AppendMenuW(menu, MF_STRING | state, UINT_PTR(e.id), e.label.c_str());
        else AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
    }
    return menu;
}

}  // namespace

// ---------------------------------------------------------------- icône

bool Icon::Add() {
    if (shown_ || !owner_) return shown_;
    NOTIFYICONDATAW data = Data(owner_, NIF_ICON | NIF_MESSAGE | NIF_TIP | NIF_SHOWTIP);
    data.uCallbackMessage = kMessage;
    data.hIcon =
        static_cast<HICON>(LoadImageW(GetModuleHandleW(nullptr), MAKEINTRESOURCEW(IDI_APP), IMAGE_ICON,
                                      GetSystemMetrics(SM_CXSMICON), GetSystemMetrics(SM_CYSMICON), LR_SHARED));
    Copy(data.szTip, tip_);
    shown_ = Shell_NotifyIconW(NIM_ADD, &data);
    if (shown_) Shell_NotifyIconW(NIM_SETVERSION, &data);
    return shown_;
}

void Icon::Remove() {
    if (shown_) Delete(owner_);
    shown_ = false;
}

void Icon::Keep(bool on) {
    kept_ = on;
    if (on) Add();
    else Remove();
}

void Icon::SetTip(const std::wstring& tip) {
    if (tip == tip_) return;
    tip_ = tip;
    if (!shown_) return;
    NOTIFYICONDATAW data = Data(owner_, NIF_TIP | NIF_SHOWTIP);
    Copy(data.szTip, tip_);
    Shell_NotifyIconW(NIM_MODIFY, &data);
}

void Icon::Notify(const std::wstring& text, bool warning) {
    if (!Add()) return;
    NOTIFYICONDATAW data = Data(owner_, NIF_INFO);
    Copy(data.szInfoTitle, text::kAppTitle.Get());
    Copy(data.szInfo, text);
    // Respecte le mode « Ne pas déranger », et n'ajoute pas le son de Windows au nôtre.
    data.dwInfoFlags = (warning ? NIIF_WARNING : NIIF_NONE) | NIIF_RESPECT_QUIET_TIME | NIIF_NOSOUND;
    Shell_NotifyIconW(NIM_MODIFY, &data);
    if (!kept_) SetTimer(owner_, kTimer, kLinger, nullptr);
}

void Icon::OnTimer() {
    KillTimer(owner_, kTimer);
    if (!kept_) Remove();
}

Request Icon::OnMessage(WPARAM, LPARAM l) {
    switch (LOWORD(l)) {
        case NIN_SELECT:
        case NIN_KEYSELECT:
        case NIN_BALLOONUSERCLICK: return Request::Open;
        case WM_CONTEXTMENU: return Request::Menu;
        case NIN_BALLOONHIDE:
        case NIN_BALLOONTIMEOUT: OnTimer(); return Request::None;
        default: return Request::None;
    }
}

void Icon::OnTaskbarCreated() {
    const bool wanted = kept_;
    shown_ = false;
    if (wanted) Add();
}

void Forget(HWND owner) {
    if (const HANDLE thread = CreateThread(nullptr, 0, Delete, owner, 0, nullptr))
        WaitForSingleObject(thread, kPatience);
}

// ---------------------------------------------------------------- menu

int ShowMenu(HWND owner, const std::vector<Entry>& entries) {
    const HMENU menu = Build(entries);
    POINT at{};
    GetCursorPos(&at);
    // Sans cela, le menu resterait ouvert après un clic ailleurs.
    SetForegroundWindow(owner);
    const int chosen =
        int(TrackPopupMenu(menu, TPM_RETURNCMD | TPM_NONOTIFY | TPM_RIGHTBUTTON, at.x, at.y, 0, owner, nullptr));
    PostMessageW(owner, WM_NULL, 0, 0);
    DestroyMenu(menu);
    return chosen;
}

// ---------------------------------------------------------------- son

namespace {

constexpr int kRate = 22050;
constexpr int kNote = kRate * 8 / 100;  // 80 ms

struct Wave {
    char riff[4] = {'R', 'I', 'F', 'F'};
    uint32_t size = sizeof(Wave) - 8;
    char wave[8] = {'W', 'A', 'V', 'E', 'f', 'm', 't', ' '};
    uint32_t formatSize = 16;
    uint16_t format = 1, channels = 1;
    uint32_t rate = kRate, bytesPerSecond = kRate * 2;
    uint16_t block = 2, bits = 16;
    char data[4] = {'d', 'a', 't', 'a'};
    uint32_t dataSize = 2 * kNote * 2;
    int16_t samples[2 * kNote] = {};

    Wave(float first, float second) {
        for (int i = 0; i < 2 * kNote; ++i) {
            const float t = float(i % kNote) / float(kNote);  // attaque et retombée douces, sans claquement
            const float envelope = std::sin(3.14159265f * std::sqrt(t));
            const float pitch = i < kNote ? first : second;
            samples[i] = int16_t(5200 * envelope * std::sin(6.2831853f * pitch * float(i) / float(kRate)));
        }
    }
};
static_assert(sizeof(Wave) == 44 + sizeof(int16_t) * 2 * kNote, "en-tête WAV sans trou");

}  // namespace

void Play(Cue cue) {
    using PlaySoundFunction = BOOL(WINAPI*)(LPCWSTR, HMODULE, DWORD);
    static const auto play = sys::Import<PlaySoundFunction>(L"winmm.dll", "PlaySoundW");
    if (!play) return;
    // Les sons restent en mémoire : Windows les lit pendant que l'application continue.
    static const Wave on(660, 880), off(660, 495), alert(440, 440);
    const Wave& wave = cue == Cue::On ? on : cue == Cue::Off ? off : alert;
    play(reinterpret_cast<LPCWSTR>(&wave), nullptr, SND_MEMORY | SND_ASYNC | SND_NODEFAULT);
}

}  // namespace tray
