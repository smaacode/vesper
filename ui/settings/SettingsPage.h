// Une section des paramètres. Chaque changement passe par `edit` : il s'applique et s'enregistre aussitôt.
#pragma once

#include <functional>
#include <string>

#include "app/Settings.h"
#include "ui/Strings.h"
#include "ui/View.h"

class SettingsPage : public View {
public:
    using Change = std::function<void(Settings&)>;
    std::function<void(const Change&)> edit;

    virtual void Load(const Settings& settings, bool animate) = 0;

    // Lien « Rétablir » au bas de la page, et ce qu'il remet à sa valeur d'origine. Aucun par défaut.
    struct Reset {
        const text::Text* label = nullptr;
        Category category = Category::Interface;
    };
    virtual Reset Restorable() const { return {}; }

    // Phrase au bas de la page.
    virtual const text::Text& Footer() const { return text::kSaved; }

protected:
    // À gauche la liste des sections, à droite la page : jusqu'à six lignes.
    static constexpr float kLeft = theme::kMargin + 140 + 16;
    static constexpr float kRight = theme::kPanelRight - 16;
    static constexpr float kWidth = kRight - kLeft;
    static constexpr int kRows = 6;
    static constexpr float kRowHeight = theme::kPanelHeight / kRows;
    static constexpr float kNotes = kLeft + 158;  // colonne des explications
    static constexpr float kFieldHeight = 26;

    static constexpr float Center(int row) { return theme::kPanelTop + (float(row) + 0.5f) * kRowHeight; }
    static Rect AtRight(int row, float width, float height = kFieldHeight) {
        return Rect::Line(kRight - width, Center(row), width, height);
    }
    static Rect WholeRow(int row) { return Rect::Line(kLeft, Center(row), kWidth, kRowHeight - 6); }

    static void DrawName(Canvas& canvas, int row, const std::wstring& name) {
        canvas.TextClip(Type::Label, name, Rect::Line(kLeft, Center(row), kNotes - kLeft - 8, 18),
                        theme::Colors().text);
    }
    static Rect NoteBox(int row, float control) {
        return Rect::Line(kNotes, Center(row), kRight - control - 12 - kNotes, 16);
    }
    static void DrawNote(Canvas& canvas, int row, const std::wstring& note, float control) {
        canvas.TextClip(Type::Caption, note, NoteBox(row, control), theme::Colors().secondary);
    }
    static void DrawLines(Canvas& canvas) {
        for (int row = 1; row < kRows; ++row) {
            const float y = theme::kPanelTop + float(row) * kRowHeight;
            canvas.Line(kLeft, y, kRight, y, theme::Colors().border);
        }
    }
};
