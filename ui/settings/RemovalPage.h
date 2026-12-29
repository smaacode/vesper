// Désinstallation : standard, complète, ou remise à zéro. Rien n'est supprimé depuis cette page :
// le bouton mène à un récapitulatif, et c'est lui qui demande la confirmation.
#pragma once

#include "app/Setup.h"
#include "ui/settings/SettingsPage.h"

class RemovalPage : public SettingsPage {
public:
    std::function<void(setup::Scope)> onAsk;

    RemovalPage();

    void Load(const Settings&, bool) override {}
    const text::Text& Footer() const override { return text::kRemovalFooter; }

    void Localize() override;
    void Shown(bool visible) override;
    bool Tick(float dt) override;
    void Draw(Canvas& canvas) override;

private:
    setup::Scope Chosen() const;
    void Refresh(bool animate);

    Segmented extent_;
    Checkbox reset_;  // décochée par défaut, et à chaque ouverture : ce choix n'est jamais enregistré
    Button remove_;
    SwapText note_;
};
