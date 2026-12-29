// Tests de la logique qui ne dépend pas de Windows : réglages, profils, conflits, sens de la macro,
// historique des versions, cadence, mouvement et couleurs.
// Le programme se compile aussi bien avec MinGW-w64 qu'avec GCC ou Clang sous Linux, où il tourne
// avec les détecteurs d'erreurs mémoire (voir tests/CMakeLists.txt).
#include <cmath>
#include <cstdio>
#include <fstream>
#include <initializer_list>
#include <iterator>
#include <string>

#include "app/History.h"
#include "app/Settings.h"
#include "input/Cadence.h"
#include "input/Order.h"
#include "ui/Motion.h"
#include "ui/Theme.h"

// Le vrai nom d'une touche dépend de la disposition du clavier : ici, son code suffit.
std::wstring key::Name(uint16_t code) { return std::to_wstring(code); }

namespace {

int g_checks = 0, g_failures = 0;

void Check(bool passed, const char* what, int line) {
    ++g_checks;
    if (passed) return;
    ++g_failures;
    std::printf("ECHEC ligne %d : %s\n", line, what);
}
#define CHECK(condition) Check((condition), #condition, __LINE__)

constexpr uint16_t kF5 = 0x3F, kF6 = 0x40, kF9 = 0x43, kF12 = 0x58, kEnd = 0x14F;
constexpr uint16_t kUp = 0x148, kLeft = 0x14B, kDown = 0x150, kRight = 0x14D;
constexpr config::Moves kArrows = {kUp, kLeft, kDown, kRight};

bool Same(const Settings& a, const Settings& b) { return a.Serialize() == b.Serialize(); }

// ---------------------------------------------------------------- réglages

void Defaults() {
    const Settings s = Settings::Parse("");
    CHECK(s.profiles.size() == 1 && s.active == 0 && s.Current().name.empty());
    CHECK(s.Current().strafe.Empty() && s.Current().moves == config::kDefaultMoves);
    CHECK(s.Current().mode == Mode::AlwaysOn && s.Current().delayMs == 120 && !s.Current().reversed);
    CHECK(s.Current().first == 0);  // la macro part de la première touche, comme avant la version 3.0.0
    CHECK(s.toggle.key == kF9 && s.kill.key == kEnd && s.next.Empty());
    CHECK(s.theme == ThemeChoice::Windows && s.language == LanguageChoice::Windows && s.motion == MotionChoice::Full);
    CHECK(!s.compact && !s.onTop && s.opacity == 100 && !s.tray && s.alerts == kAlertStopped);
    CHECK(s.showNotice && !s.resetOnKill && s.legends == key::Legends::Windows);
    CHECK(s.Consistent());
}

Settings Full() {
    Settings s;
    s.toggle = {kF12, key::kCtrl | key::kShift};
    s.next = {kF5, 0};
    s.kill = {key::kPause, key::kAlt};
    s.legends = key::Legends::Azerty;
    s.theme = ThemeChoice::Light;
    s.language = LanguageChoice::English;
    s.motion = MotionChoice::Reduced;
    s.compact = s.onTop = s.tray = s.resetOnKill = true;
    s.showNotice = false;
    s.opacity = 65;
    s.alerts = kAlertArmed | kAlertSound;
    s.Current() = {L"Éàü 日本", {key::kMouseX1, 0}, config::kDefaultMoves, Mode::Toggle, 49};
    s.AddProfile({L"Flèches [=] #", {kF6, 0}, kArrows, Mode::AlwaysOn, 300, true, 3});
    s.AddProfile({});
    s.active = 1;
    return s;
}

void RoundTrip() {
    const Settings s = Full();
    CHECK(s.Consistent());
    int ignored = -1;
    const Settings read = Settings::Parse(s.Serialize(), &ignored);
    CHECK(Same(read, s) && ignored == 0 && read.Consistent());
    CHECK(read.profiles.size() == 3 && read.active == 1 && read.profiles[0].name == s.profiles[0].name);
    CHECK(read.Current().moves == kArrows && read.Current().name == L"Flèches [=] #");
    CHECK(read.profiles[0].delayMs == 49 && read.profiles[0].mode == Mode::Toggle);
    CHECK(read.Current().reversed && !read.profiles[0].reversed && !read.profiles[2].reversed);  // un sens par profil
    CHECK(read.Current().first == 3 && read.profiles[0].first == 0 && read.profiles[2].first == 0);  // et un départ
    CHECK(s.Serialize().find("\r\ninverse=1\r\ndepart=4\r\n") != std::string::npos);  // compté de 1 à 4
    CHECK(read.alerts == (kAlertArmed | kAlertSound) && read.opacity == 65 && read.compact && !read.showNotice);

    for (int first = 0; first < config::kMoves; ++first) {
        Settings one;
        one.Current().first = first;
        CHECK(one.Consistent() && Settings::Parse(one.Serialize()).Current().first == first);
    }
    for (int wrong : {-1, config::kMoves, 99}) {  // un rang hors de la séquence n'est jamais tenu pour bon
        Settings one;
        one.Current().first = wrong;
        CHECK(!one.Consistent());
    }

    for (ThemeChoice theme : {ThemeChoice::Windows, ThemeChoice::Dark, ThemeChoice::Light})
        for (LanguageChoice language : {LanguageChoice::Windows, LanguageChoice::French, LanguageChoice::English})
            for (MotionChoice motion : {MotionChoice::Full, MotionChoice::Reduced, MotionChoice::None})
                for (key::Legends legends : {key::Legends::Windows, key::Legends::Azerty, key::Legends::Qwerty}) {
                    Settings one;
                    one.theme = theme;
                    one.language = language;
                    one.motion = motion;
                    one.legends = legends;
                    const Settings back = Settings::Parse(one.Serialize());
                    CHECK(back.theme == theme && back.language == language && back.motion == motion &&
                          back.legends == legends);
                }
}

// Les fichiers des versions 1 et 2.0 deviennent le premier profil, sans rien perdre.
void OlderFiles() {
    const Settings one = Settings::Parse(
        "version=1\r\nstrafe=2A\r\nactivation=43:0\r\narret=14F:0\r\nmode=toggle\r\ndelai=49\r\n"
        "avertissement=0\r\neffacer=1\r\n");
    CHECK(one.profiles.size() == 1 && one.Current().strafe.key == key::kShiftLeft);
    CHECK(one.Current().mode == Mode::Toggle && one.Current().delayMs == 49);
    CHECK(!one.showNotice && one.resetOnKill && one.theme == ThemeChoice::Windows);
    const Settings two = Settings::Parse("version=1\r\nstrafe=405\r\nactivation=58:3\r\narret=21D:0\r\nmode=always\r\n"
                                         "delai=300\r\navertissement=1\r\neffacer=0\r\ntheme=clair\r\n");
    CHECK(two.Current().strafe.key == key::kMouseX2 && two.toggle == (Shortcut{kF12, key::kCtrl | key::kAlt}));
    CHECK(two.kill.key == key::kPause && two.Current().delayMs == 300 && two.theme == ThemeChoice::Light);
    CHECK(two.showNotice && !two.resetOnKill);

    // Un fichier de la version 2.2.0, sans sens : la macro joue comme avant, et aucune ligne n'est perdue.
    int ignored = -1;
    const Settings before = Settings::Parse(
        "version=2\r\nactivation=43:0\r\nsuivant=3F:0\r\narret=14F:0\r\nclavier=auto\r\ntheme=sombre\r\nlangue=fr\r\n"
        "animations=completes\r\ncompact=1\r\npremier-plan=0\r\nopacite=90\r\nzone=0\r\navis=4\r\navertissement=0\r\n"
        "effacer=0\r\nprofil=2\r\n\r\n[profil]\r\nnom=Un\r\nstrafe=2A\r\ntouches=11,1E,1F,20\r\nmode=always\r\n"
        "delai=120\r\n\r\n[profil]\r\nnom=Deux\r\nstrafe=40\r\ntouches=148,14B,150,14D\r\nmode=toggle\r\ndelai=80\r\n",
        &ignored);
    CHECK(ignored == 0 && before.profiles.size() == 2 && before.active == 1 && before.Consistent());
    CHECK(!before.profiles[0].reversed && !before.profiles[1].reversed && before.Current().moves == kArrows);
    CHECK(before.compact && before.opacity == 90 && before.next.key == kF5 && before.Current().delayMs == 80);
    CHECK(before.profiles[0].first == 0 && before.profiles[1].first == 0);

    // Un fichier de la version 2.2.1, sans touche de départ : la macro part de la première, dans le sens
    // enregistré, et aucune ligne n'est perdue.
    const Settings last = Settings::Parse(
        "version=2\r\nactivation=43:0\r\nsuivant=0:0\r\narret=14F:0\r\nclavier=auto\r\ntheme=auto\r\nlangue=auto\r\n"
        "animations=completes\r\ncompact=0\r\npremier-plan=0\r\nopacite=100\r\nzone=0\r\navis=4\r\navertissement=1\r\n"
        "effacer=0\r\nprofil=1\r\n\r\n[profil]\r\nnom=Un\r\nstrafe=22\r\ntouches=11,1E,1F,20\r\ninverse=1\r\n"
        "mode=always\r\ndelai=51\r\n",
        &ignored);
    CHECK(ignored == 0 && last.profiles.size() == 1 && last.Consistent());
    CHECK(last.Current().first == 0 && last.Current().reversed && last.Current().delayMs == 51);
    CHECK(last.Current().strafe.key == 0x22 && last.Current().moves == config::kDefaultMoves);
}

void DamagedFiles() {
    const Settings defaults;
    for (const char* text : {
             "strafe=\r\nactivation=43:0\r\n",  // une valeur vide ne lit pas la ligne suivante
             "strafe=ZZZ", "strafe=FFFFFFFFFFFFFFFFFFFF", "strafe=-1", "strafe= 2A", "strafe=11", "strafe=1",
             "strafe=15B", "strafe=43", "activation=0:0", "arret=0", "arret=14F:8", "arret=11", "suivant=1E",
             "suivant=14F", "delai=19", "delai=301", "delai=-50", "delai=99999999999999999999", "delai=abc", "delai=",
             "mode=", "mode=autre", "theme=", "theme=bleu", "langue=de", "opacite=39", "opacite=101", "avis=16",
             "touches=11,1E,1F", "touches=11,1E,1F,20,21", "touches=11,11,1F,20", "touches=1,1E,1F,20",
             "touches=2A,1E,1F,20", "touches=402,1E,1F,20", "touches=43,1E,1F,20", "touches=,,,", "touches=",
             "inverse=", "inverse=0", "inverse=-1", "inverse=oui", "inverse= 1", "inverse",
             "depart=", "depart=0", "depart=1", "depart=5", "depart=10", "depart=-1", "depart=deux", "depart= 2",
             "depart=2 ", "depart=2.0", "depart", "[profil]\ndepart=0", "[profil]\ndepart=5",
             "profil=0", "profil=99", "nom=", "nom=   ", "[autre]\nstrafe=40", "[", "[]", "=", "=====", "\n\n\n",
             "strafe", "version=999", "[profil]", "[profil]\nnom=\x01\x02\x7F", "[profil]\nnom=\xC0\x80\xFF"})
        CHECK(Same(Settings::Parse(text), defaults));

    int ignored = 0;
    Settings::Parse("theme=bleu\ninconnu=1\nstrafe=40\n", &ignored);
    CHECK(ignored == 2);
    CHECK(Settings::Parse(std::string("delai=50\0delai=60", 17)).Current().delayMs == 120);

    // Touche de départ : lue de 1 à 4, et une valeur impossible laisse la première touche.
    CHECK(Settings::Parse("[profil]\ndepart=4").Current().first == 3 && Settings::Parse("depart=2").Current().first == 1);
    Settings::Parse("[profil]\ndepart=3\ndepart=9\n", &ignored);
    CHECK(ignored == 1 && Settings::Parse("[profil]\ndepart=3\ndepart=9\n").Current().first == 2);

    std::string many;
    for (int i = 0; i < 40; ++i) many += "[profil]\nnom=Jeu\nstrafe=40\n";
    const Settings s = Settings::Parse(many);
    CHECK(s.profiles.size() == config::kMaxProfiles && s.Consistent());
    CHECK(s.profiles[0].name == L"Jeu" && s.profiles[1].name == L"Jeu 2" && s.profiles[15].name == L"Jeu 16");
}

// Un fichier modifié à la main ne peut pas créer de conflit entre raccourcis.
void ConflictsInFile() {
    Settings s = Settings::Parse("strafe=43\nactivation=43:0\narret=14F:0");
    CHECK(s.Consistent() && s.Current().strafe.Empty() && s.toggle.key == kF9 && s.kill.key == kEnd);
    s = Settings::Parse("strafe=40\nactivation=14F:0\narret=14F:0");
    CHECK(s.Consistent() && s.Current().strafe.key == kF6 && s.toggle.key == kF9 && s.kill.key == kEnd);
    s = Settings::Parse("strafe=1D\nactivation=43:1\narret=14F:0");
    CHECK(s.Consistent() && s.Current().strafe.Empty() && s.toggle.mods == key::kCtrl);
    s = Settings::Parse("activation=3F\nsuivant=3F\narret=58");
    CHECK(s.Consistent() && s.toggle.key == kF9 && s.next.Empty() && s.kill.key == kEnd);
    s = Settings::Parse(
        "activation=3F\n[profil]\nnom=A\ntouches=3F,14B,150,14D\nstrafe=148\n[profil]\nnom=B\nstrafe=3F");
    CHECK(s.Consistent() && s.profiles[0].moves == config::kDefaultMoves && s.profiles[0].strafe.key == kUp);
    CHECK(s.profiles[1].strafe.Empty());
}

// ---------------------------------------------------------------- conflits

void Refusals() {
    Settings s;
    s.Assign(Action::Strafe, {kF6, 0});
    const auto reason = [&](Action action, Shortcut shortcut) { return s.Check(action, shortcut).reason; };
    for (uint16_t code : config::kDefaultMoves) {
        CHECK(reason(Action::Strafe, {code, 0}) == Refusal::Movement);
        CHECK(reason(Action::Kill, {code, key::kCtrl}) == Refusal::Movement);
    }
    for (uint16_t code : {key::kEscape, key::kWinLeft, key::kWinRight, key::kMax, uint16_t(0xFFFF)})
        for (int i = 0; i < kActions; ++i) CHECK(reason(Action(i), {code, 0}) == Refusal::Reserved);
    CHECK(reason(Action::Strafe, {kF9, 0}) == Refusal::UsedByToggle);
    CHECK(reason(Action::Strafe, {kEnd, 0}) == Refusal::UsedByKill);
    CHECK(reason(Action::Toggle, {kF6, key::kCtrl}) == Refusal::UsedByStrafe);
    CHECK(reason(Action::Next, {kF9, key::kShift}) == Refusal::UsedByToggle);
    CHECK(reason(Action::Strafe, {kF6, 0}) == Refusal::None);  // sa propre touche
    CHECK(reason(Action::Strafe, {key::kMouseRight, 0}) == Refusal::None);
    s.next = {kF5, 0};
    CHECK(reason(Action::Strafe, {kF5, 0}) == Refusal::UsedByNext);

    // Ctrl tenu seul pour strafer, et Ctrl + F12 pour arrêter : l'un déclencherait l'autre.
    s.kill = {kF12, key::kCtrl};
    CHECK(reason(Action::Strafe, {key::kCtrlLeft, 0}) == Refusal::UsedByKill);
    CHECK(reason(Action::Strafe, {key::kCtrlRight, 0}) == Refusal::UsedByKill);
    CHECK(reason(Action::Strafe, {key::kShiftLeft, 0}) == Refusal::None);

    // Touches de déplacement : au clavier, seules, et toutes différentes.
    CHECK(reason(Action::Forward, {kUp, 0}) == Refusal::None);
    CHECK(reason(Action::Forward, {0x11, 0}) == Refusal::None);
    CHECK(reason(Action::Forward, {0x1E, 0}) == Refusal::Movement);
    CHECK(reason(Action::Left, {key::kMouseX1, 0}) == Refusal::KeyboardOnly);
    CHECK(reason(Action::Left, {key::kShiftLeft, 0}) == Refusal::KeyboardOnly);
    CHECK(reason(Action::Left, {}) == Refusal::KeyboardOnly);
    CHECK(reason(Action::Back, {kF6, 0}) == Refusal::UsedByStrafe);
    CHECK(reason(Action::Right, {kF9, 0}) == Refusal::UsedByToggle);
}

// Un raccourci commun est vérifié dans tous les profils, pas seulement dans celui qui est affiché.
void RefusalsAcrossProfiles() {
    Settings s;
    s.Current().name = L"A";
    CHECK(s.AddProfile({L"B", {kF6, 0}, kArrows, Mode::AlwaysOn, 120}));
    s.active = 0;
    const Verdict strafe = s.Check(Action::Kill, {kF6, 0});
    CHECK(strafe.reason == Refusal::UsedByStrafe && strafe.profile == 1);
    const Verdict move = s.Check(Action::Toggle, {kUp, key::kAlt});
    CHECK(move.reason == Refusal::Movement && move.profile == 1);
    CHECK(s.Check(Action::Strafe, {kF6, 0}).Accepted());  // chaque profil a sa touche de strafe
    s.active = 1;
    CHECK(s.Check(Action::Kill, {kF6, 0}).profile == -1);
    CHECK(s.Check(Action::Strafe, {0x1E, 0}).Accepted());  // Q est libre ici : ce profil utilise les flèches
    CHECK(s.Check(Action::Toggle, {0x1E, 0}).reason == Refusal::Movement);
}

void Keys() {
    CHECK(key::ModifierOf(key::kAltRight) == key::kAlt && key::ModifierOf(kF6) == 0);
    CHECK(Profile{}.MoveOf(0x11) == 0 && Profile{}.MoveOf(0x20) == 3 && Profile{}.MoveOf(kF6) == -1);
    CHECK(key::ModifierNames(0).empty());
    CHECK(key::ModifierNames(key::kCtrl | key::kShift) == L"Ctrl + Shift + ");
    CHECK((Shortcut{kF6, 0}.Overlaps({kF6, key::kAlt})));
    CHECK((!Shortcut{kF6, 0}.Overlaps({kF9, key::kAlt})) && (!Shortcut{}.Overlaps(Shortcut{})));
    CHECK(IsMove(Action::Forward) && IsMove(Action::Right) && !IsMove(Action::Kill) && MoveAction(2) == Action::Back);
}

// ---------------------------------------------------------------- sens de la macro

void Direction() {
    // Partis de la même touche, quelle qu'elle soit, les deux sens passent une fois par chacune, y
    // reviennent et se défont l'un l'autre.
    for (int first = 0; first < config::kMoves; ++first)
        for (bool reversed : {false, true}) {
            int move = first, seen = 0;
            for (int i = 0; i < config::kMoves; ++i) {
                seen |= 1 << move;
                CHECK(config::NextMove(config::NextMove(move, reversed), !reversed) == move);
                move = config::NextMove(move, reversed);
            }
            CHECK(move == first && seen == 0b1111);
        }
    CHECK(config::NextMove(0, false) == 1 && config::NextMove(3, false) == 0);  // Z puis Q, D puis Z
    CHECK(config::NextMove(0, true) == 3 && config::NextMove(1, true) == 0);    // Z puis D, Q puis Z
    CHECK(config::NextMove(3, true) == 2 && config::NextMove(1, false) == 2);   // D puis S, Q puis S
}

// L'ordre des touches revenues de Windows, tel que le test intégré l'annonce.
void OrderReceived() {
    const auto plays = [](Order& order, std::initializer_list<int> moves) {
        for (int move : moves) order.Mark(move);
        return order.Exact();
    };
    Order order;
    order.Restart(true);
    CHECK(plays(order, {0, 1, 2, 3, 0, 1, 2}));
    CHECK(!plays(order, {0}) && !plays(order, {1, 2, 3}));  // une faute reste signalée jusqu'à l'arrêt
    for (std::initializer_list<int> wrong : {std::initializer_list<int>{1}, {-1}, {0, 0}, {0, 2}, {0, 3}, {0, 1, 0}, {0, -1}}) {
        order.Restart(true);
        CHECK(!plays(order, wrong));
    }
    order.Restart(false);  // page ouverte en pleine macro : la première touche vue sert de repère
    CHECK(plays(order, {2, 3, 0, 1}) && !plays(order, {3}));

    // Dans l'autre sens, dès le départ.
    order.Restart(true);
    order.SetReversed(true);
    CHECK(plays(order, {0, 3, 2, 1, 0, 3}) && !plays(order, {0}));

    // Sens changé en pleine macro. Une touche partie juste avant peut arriver juste après.
    order.Restart(true);
    CHECK(plays(order, {0, 3, 2}));
    order.SetReversed(false);
    CHECK(plays(order, {3, 0, 1, 2}));
    order.SetReversed(true);
    CHECK(plays(order, {3, 2, 1, 0}));  // « 3 » était déjà partie
    order.SetReversed(true);            // rien n'a changé : aucun retard n'est toléré
    CHECK(!plays(order, {1}));

    // Le mauvais sens joué sans fin n'est pas du retard.
    order.SetReversed(false);
    order.Restart(true);
    CHECK(plays(order, {0, 3, 2}) && !plays(order, {1}));

    // Touche de départ choisie : suivie depuis son début, la macro part d'elle, dans les deux sens.
    order.Restart(true, 3);
    CHECK(plays(order, {3, 0, 1, 2, 3, 0}) && !plays(order, {2}));
    order.Restart(true, 3);
    CHECK(!plays(order, {0}));  // partie de la première touche au lieu de la touche de départ
    order.Restart(true, 1);
    order.SetReversed(true);
    CHECK(plays(order, {1, 0, 3, 2, 1}) && !plays(order, {2}));
    order.Restart(true, 1);
    CHECK(!plays(order, {3}));
    order.Restart(false, 3);  // suivie en route : la touche de départ ne dit rien de la première touche vue
    CHECK(plays(order, {1, 0, 3, 2}));
    order.SetReversed(false);
}

// ---------------------------------------------------------------- profils

void Profiles() {
    Settings s;
    s.NameProfiles(L"Principal");
    CHECK(s.Current().name == L"Principal");
    CHECK(s.FreeName(L"Principal") == L"Principal 2" && s.FreeName(L"Principal", 0) == L"Principal");
    CHECK(s.FreeName(L"  Jeu \t de  tir\r\n ") == L"Jeu de tir" && s.FreeName(L" \n ").empty());
    CHECK(s.FreeName(std::wstring(200, L'x')).size() == config::kMaxNameLength);

    Profile copy = s.Current();
    CHECK(s.AddProfile(copy) && s.active == 1 && s.Current().name == L"Principal 2");
    CHECK(s.AddProfile(s.Current()) && s.Current().name == L"Principal 3");
    CHECK(s.FreeName(L"Jeu 2024") == L"Jeu 2024");
    s.RemoveProfile(1);
    CHECK(s.profiles.size() == 2 && s.active == 1 && s.Current().name == L"Principal 3");
    s.RemoveProfile(1);
    CHECK(s.profiles.size() == 1 && s.active == 0);
    s.RemoveProfile(0);
    CHECK(s.profiles.size() == 1);

    const std::wstring longest(config::kMaxNameLength, L'y');
    s.Current().name = longest;
    while (s.CanAddProfile()) CHECK(s.AddProfile(s.Current()));
    CHECK(s.profiles.size() == config::kMaxProfiles && !s.AddProfile({}));
    for (const Profile& p : s.profiles) CHECK(p.name.size() <= config::kMaxNameLength);
    for (size_t i = 0; i < s.profiles.size(); ++i)
        for (size_t j = 0; j < i; ++j) CHECK(s.profiles[i].name != s.profiles[j].name);
    CHECK(s.Consistent());
}

void Restoring() {
    Settings s = Full();
    s.Restore(Category::Interface);
    CHECK(s.theme == ThemeChoice::Windows && s.opacity == 100 && !s.compact && !s.onTop &&
          s.motion == MotionChoice::Full);
    CHECK(s.tray && s.next.key == kF5 && s.profiles.size() == 3);  // le reste n'a pas bougé
    s.Restore(Category::Advanced);
    CHECK(!s.tray && s.alerts == kAlertStopped && s.showNotice && !s.resetOnKill && s.next.key == kF5);

    // Les raccourcis d'origine reprennent leur place : une touche de strafe qui les gêne est libérée.
    s.profiles[0].strafe = {kF9, 0};
    s.active = 1;
    s.Restore(Category::Keys);
    CHECK(s.toggle.key == kF9 && s.next.Empty() && s.kill.key == kEnd && s.Consistent());
    CHECK(s.profiles[0].strafe.Empty() && s.Current().strafe.key == kF6);
    CHECK(s.Current().moves == config::kDefaultMoves && !s.Current().reversed && s.Current().first == 0);

    s.Current().reversed = true;
    s.Current().first = 2;
    s.Restore(Category::Interface);
    s.Restore(Category::Advanced);
    CHECK(s.Current().reversed && s.Current().first == 2);
    s.Restore(Category::Profile);
    CHECK(s.Current().name == L"Flèches [=] #" && s.Current().strafe.Empty() && s.Current().delayMs == 120);
    CHECK(!s.Current().reversed && s.Current().first == 0);

    // « Rétablir » ne touche que le profil affiché : les autres gardent leur touche de départ.
    Settings two = Full();
    two.profiles[0].first = 1;
    two.Restore(Category::Keys);
    CHECK(two.active == 1 && two.Current().first == 0 && two.profiles[0].first == 1);
}

void Exchange() {
    const Settings full = Full();
    const Imported one = ReadExport(ExportProfile(full.Current()));
    CHECK(one.content == Imported::Content::Profiles && one.settings.profiles.size() == 1);
    CHECK(one.settings.Current().name == full.Current().name && one.settings.Current().moves == kArrows);
    CHECK(one.settings.Current().reversed && one.settings.Current().first == 3);
    const Imported all = ReadExport(ExportAll(full));
    CHECK(all.content == Imported::Content::Everything && Same(all.settings, full));
    CHECK(ReadExport("\xEF\xBB\xBF" + ExportAll(full)).content == Imported::Content::Everything);
    std::string plain = ExportProfile(full.Current());
    for (size_t at; (at = plain.find('\r')) != std::string::npos;) plain.erase(at, 1);
    CHECK(ReadExport(plain).content == Imported::Content::Profiles);
    for (const char* text : {"", "macro=profil", "StrafeMacro=profil", "[profil]\nnom=A", "macro=autre\n[profil]",
                             "StrafeMacro=autre\n[profil]", "StrafeMacro=profilX\n[profil]", "MZ\x90"})
        CHECK(ReadExport(text).content == Imported::Content::Unreadable);

    // Les fichiers exportés par les versions 2.0.0 à 2.1.0 restent importables.
    std::string former = ExportProfile(full.Current());
    former.replace(0, former.find('\r'), "StrafeMacro=profil");
    const Imported old = ReadExport(former);
    CHECK(old.content == Imported::Content::Profiles && old.settings.Current().name == full.Current().name);
    std::string formerAll = ExportAll(full);
    formerAll.replace(0, formerAll.find('\r'), "StrafeMacro=tout");
    CHECK(ReadExport(formerAll).content == Imported::Content::Everything && Same(ReadExport(formerAll).settings, full));
    CHECK(ReadExport("\xEF\xBB\xBF" + formerAll).content == Imported::Content::Everything);
    CHECK(ExportProfile(full.Current()).compare(0, 14, "macro=profil\r\n") == 0);

    // Un profil reçu qui prend un raccourci commun de ce PC perd cette touche, pas le raccourci.
    Settings mine;
    Profile received;
    received.name = L"Reçu";
    received.strafe = {kF9, 0};
    CHECK(mine.AddProfile(received) && mine.Current().strafe.Empty() && mine.toggle.key == kF9 && mine.Consistent());
}

// ---------------------------------------------------------------- historique des versions

void Versions(const char* path) {
    using namespace history;
    Version v;
    CHECK(Read("2.1.0", v) && v == (Version{2, 1, 0}));
    for (const char* text : {"", "2", "2.1", "2.1.0.4", "2.1.x", "v2.1.0", "2..0", "2.1.0 "}) CHECK(!Read(text, v));
    CHECK((Version{2, 0, 9} < Version{2, 1, 0}) && (Version{2, 1, 0} < Version{2, 1, 1}) &&
          !(Version{3, 0, 0} < Version{2, 9, 9}));
    CHECK((Date{2028, 2, 29}.Valid()) && !(Date{2026, 2, 29}.Valid()) && !(Date{2026, 13, 1}.Valid()) &&
          !(Date{2026, 4, 31}.Valid()));

    int fault = -1;
    const auto two = Parse("2.0.0 2026-01-02\najouts\n  fr a\n  en b\n1.0.0 2025-01-01\n", &fault);
    CHECK(fault == 0 && two.size() == 2 && two[0].changes[0].size() == 1 && two[0].changes[0][0].english == "b");
    const struct { const char* text; int line; } kFaults[] = {
        {"2.0.0 2026-01-02\najouts\n  fr a\n1.0.0 2025-01-01\n", 4},      // traduction oubliée
        {"2.0.0 2026-01-02\najouts\n  en b\n", 3},                        // français oublié
        {"1.0.0 2025-01-01\n2.0.0 2026-01-02\n", 2},                      // mauvais ordre
        {"2.0.0 2026-01-02\n2.0.0 2026-01-02\n", 2},                      // doublon
        {"2.0.0 2026-02-30\n", 1}, {"2.0 2026-01-02\n", 1}, {"ajouts\n", 1}, {"2.0.0 2026-01-02\ndivers\n", 2},
        {"2.0.0 2026-01-02\n  fr a\n  en b\n", 2}, {"2.0.0 2026-01-02\najouts\n  fr a", 3}};
    for (const auto& f : kFaults) {
        Parse(f.text, &fault);
        CHECK(fault == f.line);
    }

    // Le vrai fichier : sans faute, complet, et la version compilée en tête.
    std::ifstream file(path, std::ios::binary);
    const std::string text((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    const auto releases = Parse(text, &fault);
    CHECK(fault == 0 && releases.size() >= 4);
    CHECK(Read(APP_VERSION, v) && !releases.empty() && releases.front().version == v);
    for (size_t i = 0; i < releases.size(); ++i) {
        size_t changes = 0;
        for (const auto& topic : releases[i].changes) changes += topic.size();
        CHECK(changes > 0);
        const auto order = [](const Date& d) { return d.year * 10000 + d.month * 100 + d.day; };
        if (i) CHECK(order(releases[i].date) <= order(releases[i - 1].date));
    }
}

// ---------------------------------------------------------------- cadence, mouvement, couleurs

void Rhythm() {
    Cadence c;
    CHECK(!c.Ready() && c.Average() == 0 && c.Deviation() == 0);
    int64_t now = 5'000'000;
    for (int i = 0; i < 40; ++i) c.Mark(now += 120'000);
    CHECK(c.Ready() && c.Average() == 120'000 && c.Deviation() == 0);
    for (int i = 0; i < 16; ++i) c.Mark(now += i % 2 ? 51'000 : 49'000);  // l'ancienne vitesse est oubliée
    CHECK(c.Average() == 50'000 && c.Deviation() == 1000);
    c.Restart();
    CHECK(!c.Ready());
}

// Les ressorts arrivent exactement à leur cible, sans la dépasser, à toute fréquence d'affichage.
void Springs() {
    for (float rate : {30.0f, 60.0f, 144.0f, 360.0f}) {
        motion::Spring s(0, 0.2f);
        s.To(1);
        float highest = 0;
        int frames = 0;
        while (s.Tick(1 / rate) && frames < 10000) {
            highest = std::fmax(highest, s.Value());
            ++frames;
        }
        CHECK(s.Value() == 1 && highest <= 1.0001f);
        CHECK(float(frames) / rate < 0.7f);
    }
    motion::Spring jump(0, 0.2f);
    jump.To(1);
    jump.Tick(10);  // une page cachée rattrape son retard d'un coup
    jump.Tick(1 / 60.0f);
    CHECK(jump.Value() == 1);

    // Animations réduites : deux fois plus brèves. Aucune : tout est immédiat.
    const auto frames = [](motion::Level level) {
        motion::Current() = level;
        motion::Spring s(0, 0.2f);
        s.To(1);
        int count = 0;
        while (s.Tick(1 / 240.0f)) ++count;
        motion::Current() = motion::Level::Full;
        return count;
    };
    const int full = frames(motion::Level::Full), reduced = frames(motion::Level::Reduced);
    CHECK(reduced > full / 3 && reduced < full * 2 / 3 && frames(motion::Level::None) == 0);

    CHECK(motion::EaseOut(-1) == 0 && motion::EaseOut(2) == 1);
    CHECK(motion::EaseInOut(0) == 0 && motion::EaseInOut(1) == 1 && std::fabs(motion::EaseInOut(0.5f) - 0.5f) < 1e-5f);
}

// Les couleurs demandées, et un contraste suffisant pour les petits textes (WCAG AA : 4,5).
double Luminance(uint32_t color) {
    double sum = 0;
    const double weights[] = {0.0722, 0.7152, 0.2126};
    for (int i = 0; i < 3; ++i) {
        const double c = double((color >> (8 * i)) & 0xFF) / 255;
        sum += weights[i] * (c <= 0.03928 ? c / 12.92 : std::pow((c + 0.055) / 1.055, 2.4));
    }
    return sum;
}
double Contrast(uint32_t a, uint32_t b) {
    const double x = Luminance(a), y = Luminance(b);
    return (std::fmax(x, y) + 0.05) / (std::fmin(x, y) + 0.05);
}

void Themes() {
    using namespace theme;
    CHECK(kDark.background == 0x121212 && kDark.surface == 0x1C1C1C && kDark.border == 0x2C2C2C);
    CHECK(kDark.text == 0xF5F5F5 && kDark.secondary == 0x888888 && kDark.accent == 0xFF3333);
    CHECK(kLight.background == 0xFAFAFA && kLight.surface == 0xFFFFFF && kLight.border == 0xE5E5E5);
    CHECK(kLight.text == 0x171717 && kLight.secondary == 0x737373 && kLight.accent == 0xFF3333);
    for (const Palette& p : {kDark, kLight})
        for (uint32_t ground : {p.background, p.surface}) {
            CHECK(Contrast(p.text, ground) >= 7);
            CHECK(Contrast(p.secondary, ground) >= 4.5);
        }
    const Palette start = Mix(kDark, kLight, 0), end = Mix(kDark, kLight, 1);
    CHECK(start.background == kDark.background && end.background == kLight.background && end.pill == kLight.pill);
}

}  // namespace

int main(int count, char** arguments) {
    Defaults();
    RoundTrip();
    OlderFiles();
    DamagedFiles();
    ConflictsInFile();
    Refusals();
    RefusalsAcrossProfiles();
    Keys();
    Direction();
    OrderReceived();
    Profiles();
    Restoring();
    Exchange();
    Versions(count > 1 ? arguments[1] : VERSIONS_FILE);
    Rhythm();
    Springs();
    Themes();
    std::printf("%d verifications, %d echec(s)\n", g_checks, g_failures);
    return g_failures ? 1 : 0;
}
