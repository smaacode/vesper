// Historique des versions, lu dans assets/versions.txt (intégré à l'exécutable).
// Aucun appel à Windows ici : ce fichier est testé seul.
#pragma once

#include <string>
#include <vector>

namespace history {

// Numéro MAJEUR.MINEUR.CORRECTIF.
struct Version {
    int major = 0, minor = 0, patch = 0;

    bool operator==(const Version& o) const { return major == o.major && minor == o.minor && patch == o.patch; }
    bool operator<(const Version& o) const {
        return major != o.major ? major < o.major : minor != o.minor ? minor < o.minor : patch < o.patch;
    }
};
bool Read(const std::string& text, Version& out);  // « 2.1.0 », et rien d'autre

struct Date {
    int year = 0, month = 0, day = 0;
    bool Valid() const;
};

// Rubriques d'une version, dans l'ordre où elles sont affichées.
enum class Topic { Added, Improved, Fixed, Performance, Interface, Security, Removed, Count };

// Une modification, dans chaque langue de l'interface. En UTF-8.
struct Change {
    std::string french, english;
};

struct Release {
    Version version;
    Date date;
    std::vector<Change> changes[int(Topic::Count)];
};

// Versions dans l'ordre du fichier, de la plus récente à la plus ancienne. `fault` reçoit le
// numéro de la première ligne incorrecte, ou 0 : un test vérifie que le fichier n'en a aucune.
std::vector<Release> Parse(const std::string& text, int* fault = nullptr);

}  // namespace history
