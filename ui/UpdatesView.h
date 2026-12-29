// Mises à jour : toutes les versions publiées, de la plus récente à la plus ancienne. Un clic sur un
// numéro déploie ses notes juste en dessous, un second les referme. Tout est dans l'exécutable.
#pragma once

#include <memory>
#include <vector>

#include "app/History.h"
#include "ui/View.h"

class UpdatesView : public View {
public:
    UpdatesView();

    void Localize() override;
    void Shown(bool visible) override;
    bool Key(WPARAM vk) override { return scroll_.Adjust(vk); }
    bool Wheel(float notches) override { return scroll_.Wheel(notches); }
    bool Tick(float dt) override;
    void Draw(Canvas& canvas) override;

private:
    struct Note {
        std::wstring text;
        bool heading = false;  // rubrique, dans la colonne de gauche
        float y = 0;
    };

    class Row : public Widget {
    public:
        std::wstring number, date;
        bool installed = false;
        std::vector<Note> notes;
        float height = 0;  // des notes, une fois mises en page
        std::function<void()> onToggle, onReveal;

        bool Open() const { return open_.Target() > 0; }
        float Shown() const { return open_; }
        void Close() { open_.Snap(0); }
        void Activate() override;
        void Reveal() override { onReveal(); }
        bool Tick(float dt) override;
        void Draw(Canvas& canvas) override;

    private:
        motion::Spring open_{0, 0.26f};
    };

    void Measure(Canvas& canvas);
    void Place();
    void Show(size_t index);  // amène une version dans la partie visible
    void DrawNotes(Canvas& canvas, const Row& row) const;

    std::vector<history::Release> releases_;
    std::vector<std::unique_ptr<Row>> rows_;
    Scroller scroll_;
    bool measured_ = false;
};
