// Un raccourci configurable : son champ et le texte qui l'accompagne. Ce texte change pendant la
// saisie (« Échap pour annuler ») et explique un refus, puis revient à son contenu habituel.
// Le même raccourci peut figurer sur plusieurs pages : elles partagent ce comportement.
#pragma once

#include <string>

#include "app/Language.h"
#include "app/Settings.h"
#include "input/Key.h"
#include "ui/Widgets.h"

class ShortcutRow {
public:
    KeyField field;
    SwapText note;

    // `ink` : couleur du texte au repos. `text` doit rester valable : c'est un texte de Strings.h. Pendant
    // une saisie ou l'explication d'un refus, il attend son tour.
    void SetNote(const text::Text& text, theme::Ink ink, bool animate = false);
    void Localize();

    void SetName(const Shortcut& shortcut, bool animate) { field.SetName(shortcut.Name(), animate); }
    void SetListening(bool listening);
    void SetPartial(uint8_t mods, uint16_t key, bool single);  // touches tenues pendant la saisie
    void Accept(const std::wstring& name);
    void Refuse(const std::wstring& reason);

    // Vrai pendant une saisie ou l'explication d'un refus.
    bool Busy() const { return field.Listening() || refusedFor_ > 0; }

    bool Tick(float dt);

private:
    void ResetNote();

    const text::Text* rest_ = nullptr;
    theme::Ink restInk_ = theme::Ink::Text;
    float refusedFor_ = 0;  // temps restant d'affichage du refus
};

// Page qui affiche un ou plusieurs raccourcis.
class ShortcutPage {
public:
    virtual ~ShortcutPage() = default;
    virtual ShortcutRow* Row(Action action) = 0;  // nullptr si la page ne montre pas ce raccourci
};

// Rôle d'une touche, nom d'un profil (celui d'origine n'en porte pas) et raison d'un refus, en toutes lettres.
std::wstring NameOf(Action action);
std::wstring NameOf(const Profile& profile);
std::wstring Explain(const Verdict& verdict, const Settings& settings);
