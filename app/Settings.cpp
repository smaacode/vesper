#include "app/Settings.h"

#include <algorithm>

#include "app/Compat.h"

namespace {

constexpr char kProfileSection[] = "[profil]";

// ---------------------------------------------------------------- texte

std::string ToUtf8(const std::wstring& text) {
    std::string out;
    for (size_t i = 0; i < text.size(); ++i) {
        uint32_t c = uint32_t(text[i]) & (sizeof(wchar_t) == 2 ? 0xFFFFu : 0x1FFFFFu);
        if (c >= 0xD800 && c < 0xDC00 && i + 1 < text.size()) {
            const uint32_t low = uint32_t(text[i + 1]) & 0xFFFF;
            if (low >= 0xDC00 && low < 0xE000) {
                c = 0x10000 + ((c - 0xD800) << 10) + (low - 0xDC00);
                ++i;
            }
        }
        if (c < 0x80) {
            out += char(c);
        } else if (c < 0x800) {
            out += char(0xC0 | (c >> 6));
            out += char(0x80 | (c & 0x3F));
        } else if (c < 0x10000) {
            out += char(0xE0 | (c >> 12));
            out += char(0x80 | ((c >> 6) & 0x3F));
            out += char(0x80 | (c & 0x3F));
        } else {
            out += char(0xF0 | (c >> 18));
            out += char(0x80 | ((c >> 12) & 0x3F));
            out += char(0x80 | ((c >> 6) & 0x3F));
            out += char(0x80 | (c & 0x3F));
        }
    }
    return out;
}

// Les octets qui ne forment pas un caractère valide sont ignorés.
std::wstring FromUtf8(const std::string& text) {
    std::wstring out;
    for (size_t i = 0; i < text.size();) {
        const uint8_t lead = uint8_t(text[i++]);
        const int more = lead < 0x80 ? 0 : lead >= 0xF0 && lead < 0xF5 ? 3 : lead >= 0xE0 ? 2 : lead >= 0xC2 ? 1 : -1;
        if (more < 0 || lead >= 0xF5) continue;
        uint32_t c = more == 0 ? lead : lead & (0x3F >> more);
        int read = 0;
        while (read < more && i < text.size() && (uint8_t(text[i]) & 0xC0) == 0x80) {
            c = (c << 6) | (uint8_t(text[i++]) & 0x3F);
            ++read;
        }
        constexpr uint32_t kSmallest[] = {0, 0x80, 0x800, 0x10000};
        if (read < more || c < kSmallest[more] || c > 0x10FFFF || (c >= 0xD800 && c < 0xE000)) continue;
        if (sizeof(wchar_t) == 2 && c >= 0x10000) {
            out += wchar_t(0xD800 + ((c - 0x10000) >> 10));
            out += wchar_t(0xDC00 + ((c - 0x10000) & 0x3FF));
        } else {
            out += wchar_t(c);
        }
    }
    return out;
}

// Nom de profil : sur une ligne, sans blanc autour, d'une longueur qui tient dans l'interface.
std::wstring CleanName(const std::wstring& name) {
    std::wstring out;
    for (wchar_t c : name) {
        const bool blank = c == L' ' || c == L'\t' || c == 0xA0;
        if (blank ? out.empty() || out.back() == L' ' : uint32_t(c) < 0x20 || c == 0x7F) continue;
        out += blank ? L' ' : c;
    }
    if (out.size() > config::kMaxNameLength) out.resize(config::kMaxNameLength);
    const auto half = [](wchar_t c) { return uint32_t(c) >= 0xD800 && uint32_t(c) < 0xDC00; };
    while (!out.empty() && (out.back() == L' ' || half(out.back()))) out.pop_back();
    return out;
}

std::string Hex(unsigned value) {
    std::string digits;
    do digits.insert(digits.begin(), "0123456789ABCDEF"[value % 16]);
    while (value /= 16);
    return digits;
}

std::string Write(const Shortcut& s) { return Hex(s.key) + ':' + Hex(s.mods); }

// ---------------------------------------------------------------- lecture

// Que des chiffres, du premier au dernier caractère : ni signe, ni blanc, ni valeur vide.
bool Number(const std::string& text, unsigned base, unsigned& out) {
    if (text.empty() || text.size() > 6) return false;
    unsigned value = 0;
    for (char c : text) {
        const unsigned digit = c >= '0' && c <= '9'   ? unsigned(c - '0')
                               : c >= 'a' && c <= 'f' ? unsigned(c - 'a' + 10)
                               : c >= 'A' && c <= 'F' ? unsigned(c - 'A' + 10)
                                                      : 99;
        if (digit >= base) return false;
        value = value * base + digit;
    }
    out = value;
    return true;
}

bool Between(const std::string& text, int low, int high, int& out) {
    unsigned value = 0;
    if (!Number(text, 10, value) || int(value) < low || int(value) > high) return false;
    out = int(value);
    return true;
}

bool Flag(const std::string& text, bool& out) {
    unsigned value = 0;
    if (!Number(text, 10, value)) return false;
    out = value != 0;
    return true;
}

// Position de `text` dans une liste de mots, ou -1.
template <size_t N>
int Word(const std::string& text, const char* const (&words)[N]) {
    for (size_t i = 0; i < N; ++i)
        if (text == words[i]) return int(i);
    return -1;
}

template <class Choice, size_t N>
bool Choose(const std::string& text, const char* const (&words)[N], Choice& out) {
    const int index = Word(text, words);
    if (index < 0) return false;
    out = Choice(index);
    return true;
}

// « 43 » ou « 43:1 » : code de la touche, puis ses modificateurs.
bool ReadShortcut(const std::string& text, Shortcut& out) {
    const size_t colon = text.find(':');
    unsigned code = 0, mods = 0;
    if (!Number(text.substr(0, colon), 16, code) || code >= key::kMax) return false;
    if (colon != std::string::npos && (!Number(text.substr(colon + 1), 16, mods) || mods > 7)) return false;
    out = {uint16_t(code), uint8_t(code ? mods : 0)};
    return true;
}

bool ReadMoves(const std::string& text, config::Moves& out) {
    config::Moves read{};
    size_t at = 0;
    for (int i = 0; i < config::kMoves; ++i) {
        const size_t comma = text.find(',', at);
        if ((comma == std::string::npos) != (i == config::kMoves - 1)) return false;
        unsigned code = 0;
        if (!Number(text.substr(at, comma == std::string::npos ? comma : comma - at), 16, code) || code >= key::kMax)
            return false;
        read[size_t(i)] = uint16_t(code);
        at = comma + 1;
    }
    out = read;
    return true;
}

// Mots du fichier, dans l'ordre des énumérations.
constexpr const char* kModes[] = {"always", "toggle"};
constexpr const char* kThemes[] = {"auto", "sombre", "clair"};
constexpr const char* kLanguages[] = {"auto", "fr", "en"};
constexpr const char* kMotions[] = {"completes", "reduites", "aucune"};
constexpr const char* kLegends[] = {"auto", "azerty", "qwerty"};

bool ReadProfileLine(const std::string& name, const std::string& value, Profile& p) {
    if (name == "nom") {
        p.name = CleanName(FromUtf8(value));
        return !p.name.empty();
    }
    if (name == "strafe") {
        if (!ReadShortcut(value, p.strafe)) return false;
        p.strafe.mods = 0;  // une touche seule, jamais une combinaison
        return true;
    }
    if (name == "touches") return ReadMoves(value, p.moves);
    if (name == "inverse") return Flag(value, p.reversed);
    if (name == "depart") {  // de 1 à 4, comme on compte les touches à l'écran
        int rank = 0;
        if (!Between(value, 1, config::kMoves, rank)) return false;
        p.first = rank - 1;
        return true;
    }
    if (name == "mode") return Choose(value, kModes, p.mode);
    if (name == "delai") return Between(value, config::kDelayMin, config::kDelayMax, p.delayMs);
    return false;
}

bool ReadSharedLine(const std::string& name, const std::string& value, Settings& s, int& active) {
    if (name == "version") return true;
    if (name == "activation") return ReadShortcut(value, s.toggle);
    if (name == "suivant") return ReadShortcut(value, s.next);
    if (name == "arret") return ReadShortcut(value, s.kill);
    if (name == "clavier") return Choose(value, kLegends, s.legends);
    if (name == "theme") return Choose(value, kThemes, s.theme);
    if (name == "langue") return Choose(value, kLanguages, s.language);
    if (name == "animations") return Choose(value, kMotions, s.motion);
    if (name == "compact") return Flag(value, s.compact);
    if (name == "premier-plan") return Flag(value, s.onTop);
    if (name == "opacite") return Between(value, config::kOpacityMin, config::kOpacityMax, s.opacity);
    if (name == "zone") return Flag(value, s.tray);
    if (name == "avertissement") return Flag(value, s.showNotice);
    if (name == "effacer") return Flag(value, s.resetOnKill);
    if (name == "profil") return Between(value, 1, int(config::kMaxProfiles), active);
    if (name == "avis") {
        int alerts = 0;
        if (!Between(value, 0, 15, alerts)) return false;
        s.alerts = uint8_t(alerts);
        return true;
    }
    return false;
}

// ---------------------------------------------------------------- écriture

void Line(std::string& out, const char* name, const std::string& value) {
    out += name;
    out += '=' + value + "\r\n";
}

void WriteProfile(std::string& out, const Profile& p) {
    out += "\r\n";
    out += kProfileSection;
    out += "\r\n";
    if (!p.name.empty()) Line(out, "nom", ToUtf8(p.name));
    Line(out, "strafe", Hex(p.strafe.key));
    std::string moves;
    for (uint16_t code : p.moves) moves += (moves.empty() ? "" : ",") + Hex(code);
    Line(out, "touches", moves);
    Line(out, "inverse", p.reversed ? "1" : "0");
    Line(out, "depart", std::to_string(p.first + 1));
    Line(out, "mode", kModes[int(p.mode)]);
    Line(out, "delai", std::to_string(p.delayMs));
}

Refusal OwnerOf(Action action) {
    switch (action) {
        case Action::Strafe: return Refusal::UsedByStrafe;
        case Action::Toggle: return Refusal::UsedByToggle;
        case Action::Next: return Refusal::UsedByNext;
        case Action::Kill: return Refusal::UsedByKill;
        default: return Refusal::Movement;
    }
}

bool IsDefaultMove(uint16_t code) {
    return std::find(config::kDefaultMoves.begin(), config::kDefaultMoves.end(), code) != config::kDefaultMoves.end();
}

}  // namespace

// ---------------------------------------------------------------- touches

int Profile::MoveOf(uint16_t code) const {
    const auto found = std::find(moves.begin(), moves.end(), code);
    return found == moves.end() ? -1 : int(found - moves.begin());
}

Shortcut Settings::For(Action action) const {
    switch (action) {
        case Action::Strafe: return Current().strafe;
        case Action::Toggle: return toggle;
        case Action::Next: return next;
        case Action::Kill: return kill;
        default: return IsMove(action) ? Shortcut{Current().moves[size_t(MoveIndex(action))], 0} : Shortcut{};
    }
}

void Settings::Assign(Action action, const Shortcut& shortcut) {
    switch (action) {
        case Action::Strafe: Current().strafe = {shortcut.key, 0}; break;
        case Action::Toggle: toggle = shortcut; break;
        case Action::Next: next = shortcut; break;
        case Action::Kill: kill = shortcut; break;
        default:
            if (IsMove(action)) Current().moves[size_t(MoveIndex(action))] = shortcut.key;
    }
}

// Un raccourci commun ne doit gêner aucun profil, ni les touches de déplacement d'origine, qu'un
// nouveau profil reprendra.
Verdict Settings::CheckShared(Action action, const Shortcut& candidate) const {
    for (Action other : kSharedActions)
        if (other != action && candidate.Overlaps(For(other))) return {OwnerOf(other)};
    if (IsDefaultMove(candidate.key)) return {Refusal::Movement};
    return {};
}

Verdict Settings::Check(Action action, const Shortcut& candidate) const {
    if (key::Reserved(candidate.key)) return {Refusal::Reserved};
    const Profile& current = Current();
    if (IsMove(action)) {
        if (candidate.Empty() || key::IsMouse(candidate.key) || key::ModifierOf(candidate.key))
            return {Refusal::KeyboardOnly};
        const int owner = current.MoveOf(candidate.key);
        if (owner >= 0 && owner != MoveIndex(action)) return {Refusal::Movement};
    } else if (action != Action::Strafe) {
        const Verdict shared = CheckShared(action, candidate);
        if (!shared.Accepted()) return shared;
        for (size_t i = 0; i < profiles.size(); ++i) {
            const int profile = i == active ? -1 : int(i);
            if (profiles[i].MoveOf(candidate.key) >= 0) return {Refusal::Movement, profile};
            if (candidate.Overlaps(profiles[i].strafe)) return {Refusal::UsedByStrafe, profile};
        }
        return {};
    }
    // Rôle propre au profil : il ne doit rien prendre aux autres rôles de ce profil ni aux raccourcis communs.
    if (action == Action::Strafe && current.MoveOf(candidate.key) >= 0) return {Refusal::Movement};
    if (action != Action::Strafe && candidate.key == current.strafe.key) return {Refusal::UsedByStrafe};
    for (Action other : kSharedActions)
        if (candidate.Overlaps(For(other))) return {OwnerOf(other)};
    return {};
}

void Settings::Reconcile() {
    const size_t shown = active;
    for (active = 0; active < profiles.size(); ++active) {
        Profile& p = Current();
        for (int i = 0; i < config::kMoves; ++i) {
            const Verdict verdict = Check(MoveAction(i), {p.moves[size_t(i)], 0});
            // Une touche de déplacement passe avant la touche de strafe, réglée juste après.
            if (!verdict.Accepted() && verdict.reason != Refusal::UsedByStrafe) {
                p.moves = config::kDefaultMoves;
                break;
            }
        }
        if (!p.strafe.Empty() && !Check(Action::Strafe, p.strafe).Accepted()) p.strafe = {};
    }
    active = std::min(shown, profiles.size() - 1);
}

bool Settings::Consistent() const {
    if (profiles.empty() || profiles.size() > config::kMaxProfiles || active >= profiles.size()) return false;
    if (toggle.Empty() || kill.Empty()) return false;
    Settings probe = *this;
    for (probe.active = 0; probe.active < profiles.size(); ++probe.active) {
        for (int i = 0; i < kActions; ++i) {
            const Shortcut s = probe.For(Action(i));
            if (!s.Empty() && !probe.Check(Action(i), s).Accepted()) return false;
        }
        const Profile& p = probe.Current();
        if (p.delayMs < config::kDelayMin || p.delayMs > config::kDelayMax) return false;
        if (p.first < 0 || p.first >= config::kMoves) return false;
    }
    return true;
}

// ---------------------------------------------------------------- profils

std::wstring Settings::FreeName(const std::wstring& wanted, int except) const {
    const auto taken = [&](const std::wstring& name) {
        for (size_t i = 0; i < profiles.size(); ++i)
            if (int(i) != except && profiles[i].name == name) return true;
        return false;
    };
    std::wstring clean = CleanName(wanted);
    if (clean.empty() || !taken(clean)) return clean;

    // « Jeu 2 » copié devient « Jeu 3 », pas « Jeu 2 2 ».
    std::wstring stem = clean;
    const size_t space = stem.find_last_of(L' ');
    if (space != std::wstring::npos && space + 1 < stem.size() && stem.size() - space <= 3 &&
        stem.find_first_not_of(L"0123456789", space + 1) == std::wstring::npos)
        stem.resize(space);
    for (int number = 2;; ++number) {
        const std::string digits = std::to_string(number);
        const std::wstring suffix = L" " + std::wstring(digits.begin(), digits.end());
        const std::wstring name =
            CleanName(stem.substr(0, config::kMaxNameLength - suffix.size())) + suffix;
        if (!taken(name)) return name;
    }
}

void Settings::NameProfiles(const std::wstring& fallback) {
    for (size_t i = 0; i < profiles.size(); ++i)
        if (profiles[i].name.empty()) profiles[i].name = FreeName(fallback, int(i));
}

bool Settings::AddProfile(Profile profile) {
    if (!CanAddProfile()) return false;
    profile.name = FreeName(profile.name);
    profiles.push_back(std::move(profile));
    active = profiles.size() - 1;
    Reconcile();
    return true;
}

void Settings::RemoveProfile(size_t index) {
    if (profiles.size() < 2 || index >= profiles.size()) return;
    profiles.erase(profiles.begin() + std::ptrdiff_t(index));
    if (active > index || active >= profiles.size()) --active;
}

// ---------------------------------------------------------------- valeurs d'origine

void Settings::Restore(Category category) {
    const Settings original;
    switch (category) {
        case Category::Profile: {
            const std::wstring name = Current().name;
            Current() = Profile{};
            Current().name = name;
            break;
        }
        case Category::Keys:
            toggle = original.toggle;
            next = original.next;
            kill = original.kill;
            legends = original.legends;
            Current().moves = config::kDefaultMoves;
            Current().reversed = false;
            Current().first = 0;
            Reconcile();  // la touche de strafe reste, sauf si elle gêne un raccourci d'origine
            break;
        case Category::Interface:
            theme = original.theme;
            language = original.language;
            motion = original.motion;
            compact = original.compact;
            onTop = original.onTop;
            opacity = original.opacity;
            break;
        case Category::Advanced:
            tray = original.tray;
            alerts = original.alerts;
            showNotice = original.showNotice;
            resetOnKill = original.resetOnKill;
            break;
    }
}

// ---------------------------------------------------------------- fichier

std::string Settings::Serialize() const {
    std::string out;
    Line(out, "version", "2");
    Line(out, "activation", Write(toggle));
    Line(out, "suivant", Write(next));
    Line(out, "arret", Write(kill));
    Line(out, "clavier", kLegends[int(legends)]);
    Line(out, "theme", kThemes[int(theme)]);
    Line(out, "langue", kLanguages[int(language)]);
    Line(out, "animations", kMotions[int(motion)]);
    Line(out, "compact", compact ? "1" : "0");
    Line(out, "premier-plan", onTop ? "1" : "0");
    Line(out, "opacite", std::to_string(opacity));
    Line(out, "zone", tray ? "1" : "0");
    Line(out, "avis", std::to_string(int(alerts)));
    Line(out, "avertissement", showNotice ? "1" : "0");
    Line(out, "effacer", resetOnKill ? "1" : "0");
    Line(out, "profil", std::to_string(active + 1));
    for (const Profile& p : profiles) WriteProfile(out, p);
    return out;
}

Settings Settings::Parse(const std::string& text, int* ignored) {
    Settings read;
    Profile first;  // avant la version 2.1, l'unique profil était écrit sans section
    std::vector<Profile> profiles;
    Profile* section = nullptr;
    bool skipping = false;  // section inconnue, ou un profil de trop
    int active = 1, unused = 0;

    for (size_t at = 0; at < text.size();) {
        size_t end = text.find_first_of("\r\n", at);
        if (end == std::string::npos) end = text.size();
        const std::string line = text.substr(at, end - at);
        at = end + 1;
        if (line.empty()) continue;

        if (line[0] == '[') {
            skipping = line != kProfileSection || profiles.size() >= config::kMaxProfiles;
            if (skipping) {
                ++unused;
            } else {
                profiles.emplace_back();
                section = &profiles.back();
            }
            continue;
        }
        const size_t equals = line.find('=');
        const std::string name = line.substr(0, equals);
        const std::string value = equals == std::string::npos ? std::string() : line.substr(equals + 1);
        const bool used = !skipping && equals != std::string::npos &&
                          (section ? ReadProfileLine(name, value, *section)
                                   : ReadSharedLine(name, value, read, active) || ReadProfileLine(name, value, first));
        if (!used) ++unused;
    }
    if (profiles.empty()) profiles.push_back(first);

    // Les raccourcis communs sont acceptés en bloc, avec les mêmes règles que dans l'interface :
    // un fichier modifié à la main ne peut pas créer de conflit.
    bool valid = !read.toggle.Empty() && !read.kill.Empty();
    for (Action action : kSharedActions) {
        const Shortcut s = read.For(action);
        if (!s.Empty()) valid = valid && !key::Reserved(s.key) && read.CheckShared(action, s).Accepted();
    }
    if (!valid) {
        const Settings original;
        read.toggle = original.toggle;
        read.next = original.next;
        read.kill = original.kill;
        ++unused;
    }

    // Deux profils de même nom seraient impossibles à distinguer.
    read.profiles.clear();
    for (Profile& p : profiles) {
        p.name = read.FreeName(p.name);
        read.profiles.push_back(std::move(p));
    }
    read.active = std::min(size_t(active), read.profiles.size()) - 1;
    read.Reconcile();
    if (ignored) *ignored = unused;
    return read;
}

// ---------------------------------------------------------------- fichiers échangés

namespace {

// Première ligne des fichiers .strafe. Ceux des versions 2.0.0 à 2.1.0 (app/Compat.h) restent lisibles.
constexpr char kOneProfile[] = "macro=profil\r\n";
constexpr char kAllSettings[] = "macro=tout\r\n";

}  // namespace

std::string ExportProfile(const Profile& profile) {
    std::string out = kOneProfile;
    WriteProfile(out, profile);
    return out;
}

std::string ExportAll(const Settings& settings) { return kAllSettings + settings.Serialize(); }

Imported ReadExport(const std::string& text) {
    Imported result;
    const size_t start = text.compare(0, 3, "\xEF\xBB\xBF") == 0 ? 3 : 0;  // marque ajoutée par le Bloc-notes
    const auto begins = [&](const char* mark) {
        const std::string word(mark, std::char_traits<char>::length(mark) - 2);  // fin de ligne libre
        return text.compare(start, word.size(), word) == 0;
    };
    const auto beginsFormer = [&](const char* word) {  // en-tête d'une version précédente, sans fin de ligne
        return text.compare(start, std::char_traits<char>::length(word), word) == 0 &&
               text.find_first_of("\r\n", start) == start + std::char_traits<char>::length(word);
    };
    if (text.find(kProfileSection) == std::string::npos) return result;
    if (begins(kOneProfile) || beginsFormer(compat::kFormerProfileHeader)) result.content = Imported::Content::Profiles;
    else if (begins(kAllSettings) || beginsFormer(compat::kFormerEverythingHeader))
        result.content = Imported::Content::Everything;
    else return result;
    result.settings = Settings::Parse(text.substr(start));
    return result;
}
