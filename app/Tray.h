// Zone de notification : icône, menu et notifications de Windows. Rien n'est affiché par-dessus un jeu.
#pragma once

#include <windows.h>

#include <string>
#include <vector>

namespace tray {

inline constexpr UINT kMessage = WM_APP + 40;  // messages de l'icône, envoyés à la fenêtre
inline constexpr UINT_PTR kTimer = 2;          // retire une icône affichée le temps d'une notification

// Ce que l'utilisateur a demandé en cliquant sur l'icône.
enum class Request { None, Open, Menu };

class Icon {
public:
    ~Icon() { Remove(); }

    void Attach(HWND owner) { owner_ = owner; }
    void Keep(bool on);  // icône permanente
    void SetTip(const std::wstring& tip);

    // Notification de Windows. Sans icône permanente, elle n'apparaît que le temps du message.
    void Notify(const std::wstring& text, bool warning);

    Request OnMessage(WPARAM w, LPARAM l);
    void OnTimer();
    void OnTaskbarCreated();  // l'Explorateur a redémarré : il faut remettre l'icône

private:
    bool Add();
    void Remove();

    HWND owner_ = nullptr;
    std::wstring tip_;
    bool kept_ = false, shown_ = false;
};

// Retire l'icône depuis n'importe quel thread, juste avant un arrêt brutal. L'Explorateur peut être
// figé : l'attente est courte, et l'arrêt a lieu de toute façon.
void Forget(HWND owner);

struct Entry {
    int id = 0;  // 0 : séparateur
    std::wstring label;
    bool checked = false, enabled = true;
    std::vector<Entry> children;
};
// Menu standard de Windows, sous la souris. Rend l'entrée choisie, ou 0.
int ShowMenu(HWND owner, const std::vector<Entry>& entries);

// Signal sonore bref, synthétisé : aucun fichier.
enum class Cue { On, Off, Alert };
void Play(Cue cue);

}  // namespace tray
