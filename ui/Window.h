// Fenêtre sans cadre : messages Windows, focus, taille, thème et cadence d'affichage.
#pragma once

#include <windows.h>

#include <functional>

#include "app/Compat.h"
#include "ui/Canvas.h"
#include "ui/Motion.h"
#include "ui/SplashView.h"
#include "ui/View.h"

class Window {
public:
    // Classe commune à toutes les versions : une nouvelle version retrouve la fenêtre d'une ancienne déjà ouverte.
    static constexpr const wchar_t* kClassName = compat::kWindowClass;

    struct Events {
        std::function<void()> frame;   // avant chaque image
        std::function<void()> opened;  // fin de l'écran de chargement
        std::function<void()> deactivated;
        std::function<void()> closing;
        std::function<void()> systemChanged;  // thème, langue ou animations de Windows, disposition du clavier
        std::function<void(bool)> locked;     // session verrouillée ou déverrouillée
        std::function<bool()> minimizing;     // vrai pour masquer la fenêtre au lieu de la réduire
        std::function<bool()> keysCaptured;   // vrai si le clavier ne doit pas piloter l'interface
        std::function<void(const Widget*)> pointerDown;
        std::function<void(UINT, WPARAM, LPARAM)> message;  // messages de l'application et minuteries
    } on;

    enum class Opening { Normal, Minimized, Hidden };

    ~Window();
    bool Create(const wchar_t* title);

    // Affiche `root` après l'écran de chargement. Réduite ou masquée, la fenêtre s'ouvre sans lui.
    void Open(View& root, SplashView& splash, const Rect& logo, Opening opening);
    int Run();

    void SetTheme(bool light, bool animate);
    // Taille en pixels à 100 %. La fenêtre reste sur l'écran, et retrouve sa place en redevenant petite.
    void SetSize(float width, float height);
    void SetOpacity(int percent);
    void SetOnTop(bool top);
    void SetMotion(motion::Level level);
    bool MotionBlocked() const { return motionBlocked_; }  // Windows demande de ne rien animer

    void Focus(Widget* widget) { SetFocus(widget, widget && keyboard_); }
    void RefreshHover();  // ce qui est sous la souris a changé sans qu'elle bouge
    void Wake(UINT milliseconds);  // redemande une image plus tard
    void Invalidate() { dirty_ = true; }
    void Minimize() { SendMessageW(hwnd_, WM_SYSCOMMAND, SC_MINIMIZE, 0); }
    void Show();  // ramène la fenêtre au premier plan, d'où qu'elle soit
    void Close();

    HWND Handle() const { return hwnd_; }
    bool InFront() const { return GetForegroundWindow() == hwnd_ && !IsIconic(hwnd_); }
    float DrawTime() const { return drawTime_; }  // durée moyenne du dessin d'une image, en millisecondes

private:
    static LRESULT CALLBACK WindowProc(HWND, UINT, WPARAM, LPARAM);
    LRESULT Handle(UINT message, WPARAM w, LPARAM l);

    void ApplyFrameStyle();
    void ReadMotionPreference();
    void WatchSession(bool watch);
    void Frame();
    bool Visible() const { return IsWindowVisible(hwnd_) && !IsIconic(hwnd_); }
    bool FrameDue();
    void Synchronize();
    bool Ambient() const;
    bool Covered() const;
    void Uncover();

    bool Interactive() const { return root_ && (!splash_ || !splash_->Active() || splash_->Leaving()); }
    bool SkipSplash();
    void Hover(Widget* widget);
    void ReleasePress();
    void FocusNext(bool backwards);
    void SetFocus(Widget* widget, bool ring);
    void OnPointerDown(float x, float y);
    void OnPointerMove(float x, float y);
    void OnPointerUp(float x, float y);
    bool OnKey(WPARAM vk, bool down, bool repeat);

    float ToDip(int px) const { return float(px) * 96 / float(dpi_); }
    int ToPx(float dip) const { return int(dip * float(dpi_) / 96 + 0.5f); }

    HWND hwnd_ = nullptr;
    UINT dpi_ = 96;
    float width_ = theme::kWidth, height_ = theme::kHeight;
    POINT small_{}, grown_{};  // place de la fenêtre avant et après un agrandissement qui l'a déplacée
    bool moved_ = false;
    bool ownBorder_ = false;  // Windows 10 : le filet de la fenêtre est dessiné ici
    bool motionBlocked_ = false;
    motion::Level motionChoice_ = motion::Level::Full;
    float drawTime_ = 0;

    Canvas canvas_;
    View* root_ = nullptr;
    SplashView* splash_ = nullptr;
    motion::Spring lightness_{0, motion::kTheme};  // 0 sombre, 1 clair

    Widget* hovered_ = nullptr;
    Widget* pressed_ = nullptr;
    Widget* focused_ = nullptr;
    WPARAM pressedKey_ = 0;
    bool keyboard_ = false;  // la dernière action vient du clavier

    bool dirty_ = false;
    bool moving_ = false;
    bool splashShown_ = false;  // écran de chargement affiché, pas encore terminé
    bool covered_ = false;  // derrière une autre fenêtre : rien n'est dessiné
    bool synchronized_ = false;  // l'affichage suit le rythme de l'écran
    HANDLE pace_ = nullptr;
    LONGLONG lastFrame_ = 0;
    ULONGLONG lastCoverCheck_ = 0;
};
