// Cadre commun à toutes les pages : la barre du haut, son menu, le panneau et le passage d'une page
// à l'autre. Le panneau ne bouge jamais, seul son contenu change.
#pragma once

#include <windows.h>

#include <functional>
#include <string>

#include "app/Language.h"
#include "ui/Popup.h"
#include "ui/View.h"

enum class Page { Notice, Home, Settings, Updates, Credits, Licenses, Confirm, Count };

class Navigation : public View {
public:
    struct Handlers {
        std::function<void()> theme, minimize, close;
        std::function<void(Page)> opened;     // une page vient de s'afficher
        std::function<void(UINT)> wake;       // redemande une image dans tant de millisecondes
    } on;

    Navigation();

    void Add(Page page, View& view);
    void Go(Page page, bool animate = true);
    Page Current() const { return page_; }

    // Remplace l'écran d'accueil : étendu ou compact. Sans panneau, la page occupe toute la fenêtre.
    void SetHome(View& view, bool compact);
    void Resize(float width, float height);
    float Width() const { return width_; }
    float Height() const { return height_; }

    void SetLight(bool light, bool animate);
    void HideLogo(bool hidden) { logoHidden_ = hidden; }  // pendant l'écran de chargement
    void CloseMenu() { menu_.Close(); }
    static Rect LogoBox();

    void Localize() override;
    void Draw(Canvas& canvas) override;
    bool Tick(float dt) override;
    bool Ambient() const override { return pager_.Current() && pager_.Current()->Ambient(); }
    Widget* Default() override { return menu_.IsOpen() || !pager_.Current() ? nullptr : pager_.Current()->Default(); }
    bool Key(WPARAM vk) override;
    bool Wheel(float notches) override;
    void Pressed(Widget* widget) override;

private:
    static constexpr int kItems = 4;

    void Arrange();  // composants accessibles, selon la page et le menu
    void FillMenu();
    void OpenMenu();
    void UpdateHint();

    void DrawBar(Canvas& canvas);
    void DrawHint(Canvas& canvas);

    View* views_[int(Page::Count)] = {};
    Page page_ = Page::Home;
    Pager pager_;
    bool compactHome_ = false;
    float width_ = theme::kWidth, height_ = theme::kHeight;

    BarButton burger_, theme_, minimize_, close_;
    Popup menu_;
    bool light_ = false;
    bool logoHidden_ = false;

    const Widget* hinted_ = nullptr;
    ULONGLONG hintAt_ = 0;
    Rect hintBox_;  // zone décrite au dernier passage
    motion::Spring hintShown_{0, motion::kHover};
};
