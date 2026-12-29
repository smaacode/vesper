// Langue de l'interface. Chaque texte porte ses traductions côte à côte : en ajouter une langue,
// c'est ajouter un champ ici, et le compilateur signale les textes incomplets.
#pragma once

#include <string>

namespace text {

enum class Language { French, English };

inline Language& Current() {
    static Language shown = Language::French;
    return shown;
}

struct Text {
    const wchar_t* french;
    const wchar_t* english;

    const wchar_t* Get() const { return Current() == Language::English ? english : french; }
    operator std::wstring() const { return Get(); }
};

}  // namespace text
