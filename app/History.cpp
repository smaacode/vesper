#include "app/History.h"

namespace history {

namespace {

// Titres de rubrique dans le fichier, dans l'ordre de Topic.
constexpr const char* kTopics[] = {"ajouts",    "améliorations", "corrections", "performances",
                                   "interface", "sécurité",      "retraits"};
static_assert(sizeof kTopics / sizeof kTopics[0] == size_t(Topic::Count), "un titre par rubrique");

// Nombre décimal sans zéro superflu, en avançant dans le texte. -1 s'il n'y en a pas.
int ReadNumber(const std::string& text, size_t& at) {
    const size_t start = at;
    int value = 0;
    while (at < text.size() && text[at] >= '0' && text[at] <= '9' && at - start < 4)
        value = value * 10 + (text[at++] - '0');
    return at == start ? -1 : value;
}

// Trois nombres séparés par `separator`, et plus rien derrière.
bool ReadTriple(const std::string& text, char separator, int (&out)[3]) {
    size_t at = 0;
    for (int i = 0; i < 3; ++i) {
        if (i && (at >= text.size() || text[at++] != separator)) return false;
        out[i] = ReadNumber(text, at);
        if (out[i] < 0) return false;
    }
    return at == text.size();
}

}  // namespace

bool Read(const std::string& text, Version& out) {
    int n[3];
    if (!ReadTriple(text, '.', n)) return false;
    out = {n[0], n[1], n[2]};
    return true;
}

bool Date::Valid() const {
    if (year < 2000 || month < 1 || month > 12 || day < 1) return false;
    constexpr int kDays[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    const bool leap = (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
    return day <= kDays[month - 1] + (month == 2 && leap ? 1 : 0);
}

std::vector<Release> Parse(const std::string& text, int* fault) {
    std::vector<Release> releases;
    int topic = -1, number = 0, wrong = 0;
    bool waiting = false;  // une ligne française attend sa traduction
    std::string french;

    for (size_t at = 0; at < text.size();) {
        size_t end = text.find('\n', at);
        if (end == std::string::npos) end = text.size();
        std::string line = text.substr(at, end - at);
        at = end + 1;
        ++number;
        while (!line.empty() && (line.back() == '\r' || line.back() == ' ')) line.pop_back();
        if (line.empty() || line[0] == '#') continue;

        bool understood = false;
        if (line.compare(0, 5, "  fr ") == 0 || line.compare(0, 5, "  en ") == 0) {
            const bool first = line[2] == 'f';
            understood = !releases.empty() && topic >= 0 && waiting != first && line.size() > 5;
            if (understood && first) french = line.substr(5);
            if (understood && !first) releases.back().changes[topic].push_back({french, line.substr(5)});
            waiting = understood && first;
        } else if (waiting) {
            waiting = false;
        } else if (line[0] >= '0' && line[0] <= '9') {
            // « 2.1.0 2026-12-17 »
            const size_t space = line.find(' ');
            Release release;
            int date[3] = {};
            if (space != std::string::npos && Read(line.substr(0, space), release.version) &&
                ReadTriple(line.substr(space + 1), '-', date)) {
                release.date = {date[0], date[1], date[2]};
                understood = release.date.Valid() && (releases.empty() || release.version < releases.back().version);
            }
            if (understood) releases.push_back(release);
            topic = -1;
        } else {
            topic = -1;
            for (int i = 0; i < int(Topic::Count); ++i)
                if (line == kTopics[i]) topic = i;
            understood = topic >= 0 && !releases.empty();
        }
        if (!understood && !wrong) wrong = number;
    }
    if (waiting && !wrong) wrong = number;
    if (fault) *fault = wrong;
    return releases;
}

}  // namespace history
