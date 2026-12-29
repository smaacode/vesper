// Fichiers au hasard : la lecture ne doit jamais planter ni rendre un réglage incohérent.
// Compilé avec libFuzzer (Clang, Linux), voir tests/CMakeLists.txt.
#include <cstdlib>
#include <string>

#include "app/History.h"
#include "app/Settings.h"

std::wstring key::Name(uint16_t) { return {}; }

extern "C" int LLVMFuzzerTestOneInput(const unsigned char* data, size_t size) {
    const std::string text(reinterpret_cast<const char*>(data), size);
    Settings s = Settings::Parse(text);
    if (!s.Consistent()) std::abort();

    // Ce qui est lu puis écrit se relit à l'identique.
    int ignored = 0;
    const std::string written = s.Serialize();
    if (Settings::Parse(written, &ignored).Serialize() != written || ignored) std::abort();

    // Un fichier reçu s'ajoute aux réglages sans les rendre incohérents.
    const Imported import = ReadExport(text);
    if (import.content != Imported::Content::Unreadable) {
        for (const Profile& p : import.settings.profiles) s.AddProfile(p);
        if (!s.Consistent()) std::abort();
    }
    for (Category c : {Category::Profile, Category::Keys, Category::Interface, Category::Advanced}) {
        s.Restore(c);
        if (!s.Consistent()) std::abort();
    }
    history::Parse(text);
    return 0;
}
