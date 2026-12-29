// Interface : thème, langue, animations, taille, opacité et premier plan.
#pragma once

#include "ui/settings/SettingsPage.h"

class InterfacePage : public SettingsPage {
public:
    InterfacePage();

    void Load(const Settings& settings, bool animate) override;
    void SetMotionBlocked(bool blocked) { motionBlocked_ = blocked; }  // Windows demande de réduire les animations

    Reset Restorable() const override { return {&text::kRestoreInterface, Category::Interface}; }

    void Localize() override;
    void Draw(Canvas& canvas) override;

private:
    Segmented theme_, language_, motion_, size_;
    Slider opacity_;
    Switch onTop_;
    bool motionBlocked_ = false;
};
