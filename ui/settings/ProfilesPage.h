// Profils : la liste, celui qui est actif, et ce qu'on peut faire de lui.
#pragma once

#include <vector>

#include "ui/settings/SettingsPage.h"

class ProfilesPage : public SettingsPage {
public:
    struct Handlers {
        std::function<void(size_t)> select;
        std::function<void()> create, duplicate, remove, import, save;
        std::function<void(const std::wstring&)> rename;
        std::function<void(bool)> typing;  // la macro se tait pendant la saisie d'un nom
    } on;

    ProfilesPage();

    void Load(const Settings& settings, bool animate) override;
    void Rename();  // ouvre la saisie du nom du profil actif

    Reset Restorable() const override { return {&text::kRestoreProfile, Category::Profile}; }

    void Localize() override;
    void Shown(bool visible) override;
    bool Key(WPARAM vk) override;
    bool Wheel(float notches) override { return scroll_.Wheel(notches); }
    bool Tick(float dt) override;
    void Draw(Canvas& canvas) override;

private:
    class Row : public Widget {
    public:
        std::wstring name, detail;
        std::function<void()> onClick, onReveal;
        bool renaming = false;

        void SetCurrent(bool on, bool animate);
        void Activate() override {
            if (onClick) onClick();
        }
        void Reveal() override {
            if (onReveal) onReveal();
        }
        bool Tick(float dt) override;
        void Draw(Canvas& canvas) override;

    private:
        bool current_ = false;
        motion::Spring mark_{0, motion::kFade};
    };
    enum Command { kNew, kRename, kDuplicate, kImport, kExport, kDelete, kCommands };

    void Arrange();
    void Place();
    void EndRename();

    Row rows_[config::kMaxProfiles];
    size_t count_ = 0, active_ = 0;
    Scroller scroll_;
    TextField name_;
    Button commands_[kCommands];
};
