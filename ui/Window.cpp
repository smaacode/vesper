#include "ui/Window.h"

#include <windowsx.h>

#include <algorithm>

#include "app/Config.h"
#include "app/System.h"
#include "res/resource.h"
#include "ui/Theme.h"

#ifndef CREATE_WAITABLE_TIMER_HIGH_RESOLUTION
#define CREATE_WAITABLE_TIMER_HIGH_RESOLUTION 0x00000002
#endif

namespace {

// Attributs DWM, absents d'une partie des en-têtes.
constexpr DWORD kDwmCloak = 13;
constexpr DWORD kDwmCloaked = 14;
constexpr DWORD kDwmDarkFrame = 20;
constexpr DWORD kDwmCornerPreference = 33;
constexpr DWORD kDwmBorderColor = 34;
constexpr DWORD kDwmCornerRound = 2;

constexpr UINT_PTR kModalTimer = 0x5001;    // garde les animations vivantes pendant un déplacement
constexpr UINT_PTR kUncoverTimer = 0x5002;  // reprend l'affichage quand la fenêtre redevient visible
constexpr UINT_PTR kRedrawTimer = 0x5003;   // nouvel essai si la surface est indisponible
constexpr UINT_PTR kWakeTimer = 0x5004;     // image demandée plus tard, pour une bulle d'aide
constexpr UINT kUncoverInterval = 300;
constexpr UINT kRedrawInterval = 100;

// Verrouillage de la session, absent d'une partie des en-têtes.
constexpr UINT kSessionMessage = 0x02B1;  // WM_WTSSESSION_CHANGE
constexpr WPARAM kSessionLock = 7;
constexpr WPARAM kSessionUnlock = 8;

constexpr double kFastestFrame = 1 / 144.0;
constexpr double kPlainFrame = 1 / 60.0;

// WS_THICKFRAME donne l'ombre et les animations système, même sans bord visible.
constexpr DWORD kStyle = WS_POPUP | WS_CAPTION | WS_THICKFRAME | WS_SYSMENU | WS_MINIMIZEBOX;

struct Margins {
    int left, right, top, bottom;
};

// Fonctions de DWM, chargées depuis System32. Sans elles, la fenêtre perd son ombre, rien d'autre.
struct Dwm {
    HRESULT(WINAPI* extendFrame)(HWND, const Margins*);
    HRESULT(WINAPI* set)(HWND, DWORD, LPCVOID, DWORD);
    HRESULT(WINAPI* get)(HWND, DWORD, PVOID, DWORD);
    HRESULT(WINAPI* flush)();

    bool Set(HWND hwnd, DWORD attribute, DWORD value) const {
        return set && SUCCEEDED(set(hwnd, attribute, &value, sizeof value));
    }
};

const Dwm& DwmApi() {
    static const Dwm api = {
        sys::Import<decltype(Dwm::extendFrame)>(L"dwmapi.dll", "DwmExtendFrameIntoClientArea"),
        sys::Import<decltype(Dwm::set)>(L"dwmapi.dll", "DwmSetWindowAttribute"),
        sys::Import<decltype(Dwm::get)>(L"dwmapi.dll", "DwmGetWindowAttribute"),
        sys::Import<decltype(Dwm::flush)>(L"dwmapi.dll", "DwmFlush"),
    };
    return api;
}

LONGLONG Now() {
    LARGE_INTEGER t;
    QueryPerformanceCounter(&t);
    return t.QuadPart;
}

double Seconds(LONGLONG ticks) {
    static const double perTick = [] {
        LARGE_INTEGER f;
        QueryPerformanceFrequency(&f);
        return 1.0 / double(f.QuadPart);
    }();
    return double(ticks) * perTick;
}

COLORREF ToColorRef(uint32_t color) { return RGB((color >> 16) & 0xFF, (color >> 8) & 0xFF, color & 0xFF); }

// Frappe simulée par la macro, revenue vers cette fenêtre : elle ne pilote pas l'interface.
bool FromMacro() { return GetMessageExtraInfo() == LPARAM(config::kInjectedTag); }

bool IsKey(UINT message) { return message >= WM_KEYFIRST && message <= WM_KEYLAST; }

RECT WorkArea(HMONITOR monitor) {
    MONITORINFO info{};
    info.cbSize = sizeof info;
    GetMonitorInfoW(monitor, &info);
    return info.rcWork;
}

}  // namespace

// ---------------------------------------------------------------- création

Window::~Window() {
    if (hwnd_) DestroyWindow(hwnd_);
    if (pace_) CloseHandle(pace_);
}

bool Window::Create(const wchar_t* title) {
    const HINSTANCE instance = GetModuleHandleW(nullptr);
    const auto icon = [&](int metricX, int metricY) {
        return static_cast<HICON>(LoadImageW(instance, MAKEINTRESOURCEW(IDI_APP), IMAGE_ICON,
                                             GetSystemMetrics(metricX), GetSystemMetrics(metricY), LR_DEFAULTCOLOR));
    };

    WNDCLASSEXW wc{};
    wc.cbSize = sizeof wc;
    wc.lpfnWndProc = WindowProc;
    wc.hInstance = instance;
    wc.hIcon = icon(SM_CXICON, SM_CYICON);
    wc.hIconSm = icon(SM_CXSMICON, SM_CYSMICON);
    wc.hCursor = LoadCursorW(nullptr, MAKEINTRESOURCEW(32512) /* IDC_ARROW */);
    wc.lpszClassName = kClassName;
    if (!RegisterClassExW(&wc)) return false;

    // Au centre de l'écran où se trouve la souris.
    POINT cursor{};
    GetCursorPos(&cursor);
    const RECT area = WorkArea(MonitorFromPoint(cursor, MONITOR_DEFAULTTOPRIMARY));

    CreateWindowExW(WS_EX_APPWINDOW, kClassName, title, kStyle, area.left, area.top, int(width_), int(height_), nullptr,
                    nullptr, instance, this);
    if (!hwnd_) return false;

    dpi_ = GetDpiForWindow(hwnd_);
    const int width = ToPx(width_), height = ToPx(height_);
    const Margins shadow = {0, 0, 0, 1};  // suffit à obtenir l'ombre portée du système
    if (DwmApi().extendFrame) DwmApi().extendFrame(hwnd_, &shadow);
    ownBorder_ = !DwmApi().Set(hwnd_, kDwmCornerPreference, kDwmCornerRound);
    SetWindowPos(hwnd_, nullptr, (area.left + area.right - width) / 2, (area.top + area.bottom - height) / 2, width,
                 height, SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED);

    const HMENU menu = GetSystemMenu(hwnd_, FALSE);
    DeleteMenu(menu, SC_SIZE, MF_BYCOMMAND);
    DeleteMenu(menu, SC_MAXIMIZE, MF_BYCOMMAND);

    pace_ = CreateWaitableTimerExW(nullptr, nullptr, CREATE_WAITABLE_TIMER_HIGH_RESOLUTION, TIMER_ALL_ACCESS);
    if (!pace_) pace_ = CreateWaitableTimerExW(nullptr, nullptr, 0, TIMER_ALL_ACCESS);

    ReadMotionPreference();
    WatchSession(true);
    return canvas_.Init();
}

// Le réglage de Windows passe avant celui de l'application : il répond à un besoin d'accessibilité.
void Window::ReadMotionPreference() {
    BOOL animate = TRUE;
    SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION, 0, &animate, 0);
#ifdef APP_ESSAI
    // Compilation d'essai uniquement : essayer les animations sans changer les réglages de Windows.
    if (GetEnvironmentVariableW(L"MACRO_TEST_ANIMATIONS", nullptr, 0)) animate = TRUE;
#endif
    motionBlocked_ = !animate;
    motion::Current() = animate ? motionChoice_ : motion::Level::None;
}

void Window::SetMotion(motion::Level level) {
    motionChoice_ = level;
    ReadMotionPreference();
}

void Window::WatchSession(bool watch) {
    using Register = BOOL(WINAPI*)(HWND, DWORD);
    using Unregister = BOOL(WINAPI*)(HWND);
    if (watch) {
        if (const auto add = sys::Import<Register>(L"wtsapi32.dll", "WTSRegisterSessionNotification")) add(hwnd_, 0);
    } else if (const auto remove = sys::Import<Unregister>(L"wtsapi32.dll", "WTSUnRegisterSessionNotification")) {
        remove(hwnd_);
    }
}

// ---------------------------------------------------------------- taille et place

void Window::SetSize(float width, float height) {
    if (width == width_ && height == height_) return;
    const bool growing = width > width_;
    width_ = width;
    height_ = height;
    if (splash_ && splash_->Active()) splash_->Resize(width, height);
    const int w = ToPx(width), h = ToPx(height);

    if (IsIconic(hwnd_)) {  // la nouvelle taille servira à la restauration
        WINDOWPLACEMENT place{};
        place.length = sizeof place;
        GetWindowPlacement(hwnd_, &place);
        place.showCmd = SW_SHOWMINNOACTIVE;
        place.rcNormalPosition.right = place.rcNormalPosition.left + w;
        place.rcNormalPosition.bottom = place.rcNormalPosition.top + h;
        SetWindowPlacement(hwnd_, &place);
        return;
    }
    RECT now;
    GetWindowRect(hwnd_, &now);
    POINT at = {now.left, now.top};
    if (growing) {
        const RECT area = WorkArea(MonitorFromWindow(hwnd_, MONITOR_DEFAULTTONEAREST));
        small_ = at;
        at.x = std::max(area.left, std::min(at.x, area.right - w));
        at.y = std::max(area.top, std::min(at.y, area.bottom - h));
        grown_ = at;
        moved_ = true;
    } else if (moved_ && at.x == grown_.x && at.y == grown_.y) {
        at = small_;
    }
    SetWindowPos(hwnd_, nullptr, at.x, at.y, w, h, SWP_NOZORDER | SWP_NOACTIVATE);
    Invalidate();
}

// À 100 %, la fenêtre redevient ordinaire : Windows n'a alors rien à mélanger.
void Window::SetOpacity(int percent) {
    const LONG_PTR style = GetWindowLongPtrW(hwnd_, GWL_EXSTYLE);
    const bool layered = percent < 100;
    if (layered != ((style & WS_EX_LAYERED) != 0)) {
        SetWindowLongPtrW(hwnd_, GWL_EXSTYLE, layered ? style | WS_EX_LAYERED : style & ~LONG_PTR(WS_EX_LAYERED));
        Invalidate();
    }
    if (layered) SetLayeredWindowAttributes(hwnd_, 0, BYTE(percent * 255 / 100), LWA_ALPHA);
}

void Window::SetOnTop(bool top) {
    SetWindowPos(hwnd_, top ? HWND_TOPMOST : HWND_NOTOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
}

void Window::Show() {
    if (!IsWindowVisible(hwnd_)) ShowWindow(hwnd_, SW_SHOW);
    if (IsIconic(hwnd_)) ShowWindow(hwnd_, SW_RESTORE);
    SetForegroundWindow(hwnd_);
    Uncover();
}

// ---------------------------------------------------------------- thème

void Window::SetTheme(bool light, bool animate) {
    // Sans animation, le ressort se poserait sans recalculer la palette : les couleurs changent d'un coup.
    if (animate && motion::Enabled()) lightness_.To(light ? 1.0f : 0.0f);
    else lightness_.Snap(light ? 1.0f : 0.0f);
    theme::Colors() = theme::Mix(theme::kDark, theme::kLight, lightness_);
    ApplyFrameStyle();
    Invalidate();
}

// Le contour et l'ombre de la fenêtre appartiennent à Windows : il faut lui donner le thème.
void Window::ApplyFrameStyle() {
    const bool light = lightness_.Target() > 0.5f;
    DwmApi().Set(hwnd_, kDwmDarkFrame, !light);
    DwmApi().Set(hwnd_, kDwmBorderColor, ToColorRef((light ? theme::kLight : theme::kDark).border));
}

// ---------------------------------------------------------------- ouverture et fermeture

void Window::Open(View& root, SplashView& splash, const Rect& logo, Opening opening) {
    root_ = &root;
    splash_ = &splash;
    if (opening != Opening::Normal) {
        if (opening == Opening::Minimized) ShowWindow(hwnd_, SW_SHOWMINNOACTIVE);
        if (on.opened) on.opened();
        return;
    }
    splash.Start(logo, width_, height_);
    splashShown_ = true;

    // La fenêtre est masquée par DWM jusqu'à sa première image : aucun éclair blanc ou noir.
    // Elle n'est pas « cachée » pour autant : Covered() attend avant de regarder.
    DwmApi().Set(hwnd_, kDwmCloak, TRUE);
    lastCoverCheck_ = GetTickCount64();
    ShowWindow(hwnd_, SW_SHOWNORMAL);
    SetForegroundWindow(hwnd_);
    Frame();
    DwmApi().Set(hwnd_, kDwmCloak, FALSE);
}

void Window::Close() {
    if (on.closing) on.closing();
    DestroyWindow(hwnd_);
}

// ---------------------------------------------------------------- affichage

// Boucle principale : endormie tant que rien ne bouge, calée sur l'écran sinon.
int Window::Run() {
    MSG msg;
    for (;;) {
        while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
            if (msg.message == WM_QUIT) return int(msg.wParam);
            if (IsKey(msg.message) && FromMacro()) continue;  // aucun caractère n'en est tiré
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
        if (!dirty_ && !moving_) {
            WaitMessage();
        } else if (FrameDue()) {
            Frame();
            if (!Ambient()) Synchronize();
        }
    }
}

bool Window::Ambient() const {
    return root_ && root_->Ambient() && !pressed_ && !(splash_ && splash_->Active());
}

// Vrai s'il est temps de dessiner. Sinon, dort jusque-là, ou jusqu'au prochain message.
bool Window::FrameDue() {
    double interval = synchronized_ ? kFastestFrame : kPlainFrame;
    if (Ambient()) interval = GetForegroundWindow() == hwnd_ ? motion::kAmbientFrame : motion::kBackgroundFrame;
    const double left = interval - Seconds(Now() - lastFrame_);
    if (left <= 0.0005) return true;
    LARGE_INTEGER due;
    due.QuadPart = -LONGLONG(left * 10'000'000);
    SetWaitableTimer(pace_, &due, 0, nullptr, nullptr, FALSE);
    return MsgWaitForMultipleObjectsEx(1, &pace_, INFINITE, QS_ALLINPUT, MWMO_INPUTAVAILABLE) == WAIT_OBJECT_0;
}

// Attend que l'écran affiche l'image : le mouvement avance au rythme exact du moniteur.
void Window::Synchronize() {
    const LONGLONG before = Now();
    synchronized_ = DwmApi().flush && SUCCEEDED(DwmApi().flush()) && Seconds(Now() - before) > 0.0005;
}

void Window::Frame() {
    const LONGLONG now = Now();
    // Une image en retard ralentit l'animation au lieu de la faire sauter.
    const float dt = moving_ ? std::min(float(Seconds(now - lastFrame_)), 1 / 30.0f) : 1 / 120.0f;
    lastFrame_ = now;
    dirty_ = false;

    if (!root_) return;
    if (covered_ || !Visible()) {  // l'affichage reprendra quand la fenêtre reviendra
        moving_ = false;
        return;
    }
    if (on.frame) on.frame();

    bool moving = splash_ && splash_->Tick(dt);
    moving |= root_->Tick(dt);
    if (lightness_.Tick(dt)) {
        theme::Colors() = theme::Mix(theme::kDark, theme::kLight, lightness_);
        moving = true;
    }

    const LONGLONG start = Now();
    bool drawn = canvas_.Begin(hwnd_, dpi_);
    if (drawn) {
        canvas_.Clear(theme::Colors().background);
        {
            Canvas::Group group(canvas_, splash_ ? splash_->Reveal() : 1);
            root_->Draw(canvas_);
        }
        if (splash_ && splash_->Active()) splash_->Draw(canvas_);
        if (ownBorder_) canvas_.Stroke({0, 0, width_, height_}, 0, theme::Colors().border);
        drawn = canvas_.End();
        const float spent = float(Seconds(Now() - start) * 1000);
        drawTime_ = drawTime_ > 0 ? motion::Lerp(drawTime_, spent, 0.1f) : spent;
    }
    if (!drawn) SetTimer(hwnd_, kRedrawTimer, kRedrawInterval, nullptr);
    moving_ = moving;

    if (splashShown_ && !splash_->Active()) {
        splashShown_ = false;
        RefreshHover();
        if (on.opened) on.opened();
    }

    // Derrière un jeu en plein écran, inutile de dessiner.
    if (moving_ && GetTickCount64() - lastCoverCheck_ > 250) {
        lastCoverCheck_ = GetTickCount64();
        if (Covered()) {
            covered_ = true;
            moving_ = false;
            SetTimer(hwnd_, kUncoverTimer, kUncoverInterval, nullptr);
        }
    }
}

void Window::Wake(UINT milliseconds) { SetTimer(hwnd_, kWakeTimer, milliseconds, nullptr); }

void Window::Uncover() {
    if (covered_) KillTimer(hwnd_, kUncoverTimer);
    covered_ = false;
    Invalidate();
}

// Vrai si aucun point de la fenêtre n'est visible.
bool Window::Covered() const {
    DWORD cloaked = 0;
    if (DwmApi().get && SUCCEEDED(DwmApi().get(hwnd_, kDwmCloaked, &cloaked, sizeof cloaked)) && cloaked) return true;
    RECT r;
    GetWindowRect(hwnd_, &r);
    const POINT points[] = {{(r.left + r.right) / 2, (r.top + r.bottom) / 2},
                            {r.left + 12, r.top + 12},
                            {r.right - 12, r.top + 12},
                            {r.left + 12, r.bottom - 12},
                            {r.right - 12, r.bottom - 12}};
    for (const POINT& p : points)
        if (WindowFromPoint(p) == hwnd_) return false;
    return true;
}

// ---------------------------------------------------------------- pointeur et clavier

bool Window::SkipSplash() {
    if (!splash_ || !splash_->Active() || splash_->Leaving()) return false;
    splash_->Skip();
    Invalidate();
    return true;
}

void Window::Hover(Widget* widget) {
    if (widget == hovered_) return;
    if (hovered_) hovered_->SetHover(false);
    hovered_ = widget;
    if (hovered_) hovered_->SetHover(true);
    Invalidate();
}

// Après un changement de page, la souris peut déjà être sur un composant, ou ne plus être sur rien.
void Window::RefreshHover() {
    POINT p;
    if (!root_ || !Interactive() || !GetCursorPos(&p) || WindowFromPoint(p) != hwnd_) {
        Hover(nullptr);
        return;
    }
    ScreenToClient(hwnd_, &p);
    Hover(root_->At(ToDip(p.x), ToDip(p.y)));
}

void Window::ReleasePress() {
    if (!pressed_) return;
    pressed_->SetPressed(false);
    pressed_->PointerUp();
    pressed_ = nullptr;
    pressedKey_ = 0;
    Invalidate();
}

void Window::SetFocus(Widget* widget, bool ring) {
    if (focused_) {
        Widget* before = focused_;
        before->SetFocus(false);
        if (before != widget) {
            focused_ = nullptr;
            before->Blur();  // valide une saisie, ce qui peut déplacer le focus : celui demandé ici l'emporte
            if (focused_) focused_->SetFocus(false);
        }
    }
    focused_ = widget;
    if (focused_ && ring) {
        focused_->SetFocus(true);
        focused_->Reveal();
    }
    Invalidate();
}

void Window::FocusNext(bool backwards) {
    const auto& widgets = root_->Widgets();
    const int count = int(widgets.size());
    int index = -1;
    for (int i = 0; i < count; ++i)
        if (widgets[size_t(i)] == focused_) index = i;
    if (index < 0 && backwards) index = 0;
    for (int step = 0; step < count; ++step) {
        index = (index + (backwards ? count - 1 : 1)) % count;
        if (widgets[size_t(index)]->Enabled()) {
            SetFocus(widgets[size_t(index)], true);
            return;
        }
    }
}

void Window::OnPointerDown(float x, float y) {
    if (SkipSplash() || !Interactive()) return;
    keyboard_ = false;
    Widget* widget = root_->At(x, y);
    if (on.pointerDown) on.pointerDown(widget);
    root_->Pressed(widget);
    if (!widget) return;
    SetFocus(widget, false);
    pressed_ = widget;
    pressedKey_ = 0;
    pressed_->SetPressed(true);
    pressed_->PointerDown(x, y);
    SetCapture(hwnd_);
    Invalidate();
}

void Window::OnPointerMove(float x, float y) {
    if (!Interactive()) return;
    if (pressed_ && !pressedKey_) {
        pressed_->SetPressed(pressed_->Hit(x, y));
        pressed_->PointerMove(x, y);
        Invalidate();
        return;
    }
    Hover(root_->At(x, y));
    if (hovered_) {
        hovered_->PointerHover(x, y);
        Invalidate();
    }
}

void Window::OnPointerUp(float x, float y) {
    if (!pressed_ || pressedKey_) return;
    Widget* widget = pressed_;
    const bool clicked = widget->Enabled() && widget->Hit(x, y);
    if (clicked) widget->Activate();  // peut fermer la fenêtre, changer de page ou ouvrir un dialogue
    Invalidate();
    ReleasePress();
    if (GetCapture() == hwnd_) ReleaseCapture();
    if (hwnd_ && Interactive()) Hover(root_->At(x, y));
}

bool Window::OnKey(WPARAM vk, bool down, bool repeat) {
    if (on.keysCaptured && on.keysCaptured()) return true;
    if (down && SkipSplash()) return true;
    if (!Interactive()) return false;
    keyboard_ = true;

    // Pendant l'écriture d'un nom, chaque touche appartient au texte, sauf Tab.
    if (focused_ && focused_->Editing() && vk != VK_TAB) {
        if (down) focused_->Adjust(vk);
        Invalidate();
        return true;
    }

    if (vk == VK_SPACE || vk == VK_RETURN) {
        // L'action part au relâchement, comme un clic.
        Widget* widget = focused_ ? focused_ : (vk == VK_RETURN ? root_->Default() : nullptr);
        if (down && !repeat && widget && widget->Enabled() && !pressed_) {
            pressed_ = widget;
            pressedKey_ = vk;
            pressed_->SetPressed(true);
            Invalidate();
        } else if (!down && pressed_ && pressedKey_ == vk) {
            widget = pressed_;
            ReleasePress();
            widget->Activate();
            Invalidate();
        }
        return true;
    }
    if (!down) return false;
    if (vk == VK_TAB) {
        FocusNext(GetKeyState(VK_SHIFT) < 0);
        return true;
    }
    if (focused_ && focused_->Enabled() && focused_->Adjust(vk)) {
        if (focused_) focused_->SetFocus(true);
        Invalidate();
        return true;
    }
    if (root_->Key(vk)) {
        Invalidate();
        return true;
    }
    return false;
}

// ---------------------------------------------------------------- messages

LRESULT CALLBACK Window::WindowProc(HWND hwnd, UINT message, WPARAM w, LPARAM l) {
    if (message == WM_NCCREATE) {
        auto* self = static_cast<Window*>(reinterpret_cast<CREATESTRUCTW*>(l)->lpCreateParams);
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
        self->hwnd_ = hwnd;
        self->dpi_ = GetDpiForWindow(hwnd);
    }
    auto* self = reinterpret_cast<Window*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    return self ? self->Handle(message, w, l) : DefWindowProcW(hwnd, message, w, l);
}

LRESULT Window::Handle(UINT message, WPARAM w, LPARAM l) {
    const auto x = [&] { return ToDip(GET_X_LPARAM(l)); };
    const auto y = [&] { return ToDip(GET_Y_LPARAM(l)); };

    switch (message) {
        // ---- cadre
        case WM_NCCALCSIZE:
            if (w) return 0;  // la zone utile occupe toute la fenêtre
            break;
        case WM_NCACTIVATE:
            return DefWindowProcW(hwnd_, message, w, -1);  // sans redessiner de barre de titre
        case WM_GETMINMAXINFO: {
            auto* info = reinterpret_cast<MINMAXINFO*>(l);
            info->ptMinTrackSize = info->ptMaxTrackSize = {ToPx(width_), ToPx(height_)};
            return 0;
        }
        case WM_NCHITTEST: {
            POINT p = {GET_X_LPARAM(l), GET_Y_LPARAM(l)};
            ScreenToClient(hwnd_, &p);
            // Tout ce qui n'est pas un composant sert à déplacer la fenêtre.
            return Interactive() && root_->At(ToDip(p.x), ToDip(p.y)) ? HTCLIENT : HTCAPTION;
        }
        case WM_DPICHANGED: {
            dpi_ = HIWORD(w);
            const auto* r = reinterpret_cast<const RECT*>(l);
            SetWindowPos(hwnd_, nullptr, r->left, r->top, ToPx(width_), ToPx(height_), SWP_NOZORDER | SWP_NOACTIVATE);
            Invalidate();
            return 0;
        }
        case WM_SYSCOMMAND:
            switch (w & 0xFFF0) {
                case SC_SIZE:
                case SC_MAXIMIZE: return 0;
                case SC_MINIMIZE:
                    if (!on.minimizing || !on.minimizing()) break;
                    ShowWindow(hwnd_, SW_HIDE);
                    return 0;
                case SC_KEYMENU:
                    if (l != VK_SPACE) return 0;  // Alt seul n'ouvre pas de menu
                    break;
            }
            break;

        // ---- affichage
        case WM_ERASEBKGND: return 1;
        case WM_SIZE:
            if (w != SIZE_MINIMIZED) canvas_.Resize(LOWORD(l), HIWORD(l));
            Uncover();
            return 0;
        case WM_SHOWWINDOW: Uncover(); break;
        case WM_PAINT:
            ValidateRect(hwnd_, nullptr);
            Uncover();
            Frame();
            return 0;
        case WM_DISPLAYCHANGE: Invalidate(); break;
        case WM_SETTINGCHANGE:
            ReadMotionPreference();
            if (on.systemChanged) on.systemChanged();
            break;
        case WM_INPUTLANGCHANGE:
            if (on.systemChanged) on.systemChanged();
            break;
        case WM_ENTERSIZEMOVE:
        case WM_ENTERMENULOOP: SetTimer(hwnd_, kModalTimer, USER_TIMER_MINIMUM, nullptr); break;
        case WM_EXITSIZEMOVE:
        case WM_EXITMENULOOP: KillTimer(hwnd_, kModalTimer); break;
        case WM_TIMER:
            if (w == kModalTimer) {
                if (dirty_ || moving_) Frame();
            } else if (w == kUncoverTimer) {
                if (!Covered()) Uncover();
            } else if (w == kRedrawTimer || w == kWakeTimer) {
                KillTimer(hwnd_, w);
                Invalidate();
            } else if (on.message) {
                on.message(message, w, l);
            }
            return 0;

        // ---- pointeur
        case WM_LBUTTONDOWN: OnPointerDown(x(), y()); return 0;
        case WM_LBUTTONUP: OnPointerUp(x(), y()); return 0;
        case WM_MOUSEMOVE: {
            TRACKMOUSEEVENT track = {sizeof track, TME_LEAVE, hwnd_, 0};
            TrackMouseEvent(&track);
            OnPointerMove(x(), y());
            return 0;
        }
        case WM_MOUSELEAVE:
            if (!pressed_) Hover(nullptr);
            return 0;
        case WM_CAPTURECHANGED:
            if (pressed_ && !pressedKey_) ReleasePress();
            return 0;
        case WM_MOUSEWHEEL:
            if (Interactive()) {  // d'abord ce qui est sous la souris, sinon la page
                const float notches = float(GET_WHEEL_DELTA_WPARAM(w)) / WHEEL_DELTA;
                if (!hovered_ || !hovered_->Wheel(notches)) root_->Wheel(notches);
                Invalidate();
            }
            return 0;
        case WM_SETCURSOR:
            if (LOWORD(l) == HTCLIENT && hovered_ && hovered_->IsLink()) {
                SetCursor(LoadCursorW(nullptr, MAKEINTRESOURCEW(32649) /* IDC_HAND */));
                return TRUE;
            }
            break;
        case WM_NCLBUTTONDOWN:
            SkipSplash();
            if (on.pointerDown) on.pointerDown(nullptr);
            if (Interactive()) root_->Pressed(nullptr);
            if (focused_ && focused_->Editing()) SetFocus(nullptr, false);
            Invalidate();
            break;
        case WM_NCRBUTTONDOWN:
        case WM_NCRBUTTONUP: return 0;  // pas de menu système : le clic droit peut servir de raccourci

        // ---- clavier
        case WM_KEYDOWN:
            if (!FromMacro()) OnKey(w, true, (l & (1 << 30)) != 0);
            return 0;
        case WM_KEYUP:
            if (!FromMacro()) OnKey(w, false, false);
            return 0;
        case WM_CHAR:
            if (focused_ && focused_->Editing() && !(on.keysCaptured && on.keysCaptured())) {
                focused_->Insert(wchar_t(w));
                Invalidate();
            }
            return 0;
        case WM_SYSKEYDOWN:
            if (on.keysCaptured && on.keysCaptured()) return 0;
            if (w == VK_F4 || w == VK_SPACE) break;
            return 0;
        case WM_SYSKEYUP: return 0;
        case WM_SYSCHAR:
            if (w == VK_SPACE) break;
            return 0;

        // ---- cycle de vie
        case WM_ACTIVATE:
            if (LOWORD(w) == WA_INACTIVE) {
                ReleasePress();
                if (focused_ && focused_->Editing()) SetFocus(nullptr, false);
                if (focused_) focused_->SetFocus(false);
                if (on.deactivated) on.deactivated();
            }
            Uncover();
            break;  // Windows donne le clavier à la fenêtre activée
        case kSessionMessage:
            if (on.locked && (w == kSessionLock || w == kSessionUnlock)) on.locked(w == kSessionLock);
            return 0;
        case WM_CLOSE: Close(); return 0;
        case WM_QUERYENDSESSION: return TRUE;
        case WM_ENDSESSION:
            if (w && on.closing) on.closing();
            return 0;
        case WM_DESTROY:
            WatchSession(false);
            PostQuitMessage(0);
            return 0;
        case WM_NCDESTROY: {
            const HWND hwnd = hwnd_;
            SetWindowLongPtrW(hwnd, GWLP_USERDATA, 0);
            hwnd_ = nullptr;
            return DefWindowProcW(hwnd, message, w, l);
        }
    }
    if (message >= WM_APP) {  // les nôtres, et ceux que Windows ou une seconde instance ont enregistrés
        if (on.message) on.message(message, w, l);
        return 0;
    }
    return DefWindowProcW(hwnd_, message, w, l);
}
