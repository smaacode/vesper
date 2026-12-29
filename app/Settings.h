// Préférences de l'utilisateur, enregistrées automatiquement et restaurées au lancement.
// Aucun appel à Windows ici : ces règles sont testées seules.
#pragma once

#include <string>
#include <vector>

#include "app/Config.h"
#include "input/Key.h"

enum class Mode : uint8_t { AlwaysOn, Toggle };

// « Windows » : l'application suit le réglage du système.
enum class ThemeChoice : uint8_t { Windows, Dark, Light };
enum class LanguageChoice : uint8_t { Windows, French, English };
enum class MotionChoice : uint8_t { Full, Reduced, None };

// Ce qui est signalé à l'utilisateur quand la fenêtre n'est pas devant lui.
enum Alert : uint8_t { kAlertArmed = 1, kAlertProfile = 2, kAlertStopped = 4, kAlertSound = 8 };

// Ce que « Rétablir » remet à sa valeur d'origine, une page de réglages à la fois.
enum class Category : uint8_t { Profile, Keys, Interface, Advanced };

// Tout ce qui change d'un jeu à l'autre.
struct Profile {
    std::wstring name;  // vide : profil d'origine, nommé par l'interface dans la langue affichée
    Shortcut strafe;    // vide tant que l'utilisateur n'a pas choisi sa touche
    config::Moves moves = config::kDefaultMoves;
    Mode mode = Mode::AlwaysOn;
    int delayMs = config::kDelayDefault;
    bool reversed = false;  // les touches sont jouées dans l'autre sens, voir config::NextMove()
    int first = 0;          // rang, dans `moves`, de la touche de départ : la macro part d'elle

    int MoveOf(uint16_t code) const;  // rang de la touche dans la séquence, ou -1
};

// Réponse à une touche proposée.
struct Verdict {
    Refusal reason = Refusal::None;
    int profile = -1;  // profil en cause, si ce n'est pas le profil actif
    bool Accepted() const { return reason == Refusal::None; }
};

struct Settings {
    std::vector<Profile> profiles = std::vector<Profile>(1);  // jamais vide
    size_t active = 0;

    // Raccourcis communs à tous les profils.
    Shortcut toggle{config::kDefaultToggleKey, 0};
    Shortcut next;  // profil suivant, vide par défaut
    Shortcut kill{config::kDefaultKillKey, 0};
    key::Legends legends = key::Legends::Windows;

    // Interface
    ThemeChoice theme = ThemeChoice::Windows;
    LanguageChoice language = LanguageChoice::Windows;
    MotionChoice motion = MotionChoice::Full;
    bool compact = false;
    bool onTop = false;
    int opacity = config::kOpacityMax;

    // Avancé
    bool tray = false;              // « Réduire » range la fenêtre dans la zone de notification
    uint8_t alerts = kAlertStopped;
    bool showNotice = true;         // avertissement au lancement
    bool resetOnKill = false;       // l'arrêt d'urgence efface aussi les réglages

    Profile& Current() { return profiles[active]; }
    const Profile& Current() const { return profiles[active]; }

    // ---- touches
    Shortcut For(Action action) const;
    void Assign(Action action, const Shortcut& shortcut);
    // Vérifie qu'une touche peut recevoir un rôle, dans tous les profils si le rôle est commun.
    Verdict Check(Action action, const Shortcut& candidate) const;

    // ---- profils
    bool CanAddProfile() const { return profiles.size() < config::kMaxProfiles; }
    // Nom nettoyé et différent des autres : « Jeu », puis « Jeu 2 ». `except` : profil renommé.
    std::wstring FreeName(const std::wstring& wanted, int except = -1) const;
    void NameProfiles(const std::wstring& fallback);  // donne un nom à ceux qui n'en ont pas
    bool AddProfile(Profile profile);                 // il devient le profil actif
    void RemoveProfile(size_t index);                 // le dernier ne peut pas être supprimé

    void Restore(Category category);
    bool Consistent() const;

    std::string Serialize() const;

    // Toute valeur absente, illisible ou incohérente garde sa valeur par défaut. `ignored` reçoit
    // le nombre de lignes qui n'ont pas servi.
    static Settings Parse(const std::string& text, int* ignored = nullptr);

private:
    Verdict CheckShared(Action action, const Shortcut& candidate) const;
    void Reconcile();  // retire des profils les touches prises par un raccourci commun
};

// ---------------------------------------------------------------- fichiers échangés

// Fichier d'un seul profil, ou de tous les réglages, à garder ou à emporter sur un autre PC.
std::string ExportProfile(const Profile& profile);
std::string ExportAll(const Settings& settings);

struct Imported {
    enum class Content : uint8_t { Unreadable, Profiles, Everything } content = Content::Unreadable;
    Settings settings;
};
Imported ReadExport(const std::string& text);
