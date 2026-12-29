// Crédits : identité de l'application, technologies et mentions légales.
#pragma once

#include <functional>

#include "ui/View.h"

class CreditsView : public View {
public:
    std::function<void()> onLicenses;

    CreditsView();

    void Localize() override;
    void Draw(Canvas& canvas) override;

private:
    TextLink licenses_;
};

// Licences des composants intégrés. Le texte est dans l'exécutable : il accompagne ainsi
// l'application même quand elle est copiée seule.
class LicensesView : public View {
public:
    std::function<void()> onBack;

    LicensesView();

    void Localize() override;
    void Shown(bool visible) override;
    bool Key(WPARAM vk) override;
    bool Wheel(float notches) override { return text_.scroll.Wheel(notches); }
    void Draw(Canvas& canvas) override;

private:
    ScrollText text_;
    TextLink back_;
};
