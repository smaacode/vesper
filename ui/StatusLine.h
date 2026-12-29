// Où en est la macro : un point de couleur et quelques mots. Partagé par les deux tailles de l'accueil.
#pragma once

#include <cstdint>
#include <string>

#include "ui/Widgets.h"

// État de la macro, relu à chaque image.
struct Live {
    bool hasTrigger = false;
    bool armed = false;
    bool held = false;
    bool running = false;
    bool locked = false;   // session Windows verrouillée
    bool refused = false;  // arrêtée parce que Windows refuse les touches simulées
    int step = -1;
    uint32_t average = 0;  // temps mesuré entre deux touches, en microsecondes

    bool SameState(const Live& o) const {
        return hasTrigger == o.hasTrigger && armed == o.armed && running == o.running && locked == o.locked &&
               refused == o.refused;
    }
};

class StatusLine {
public:
    void Set(const Live& live, bool animate);
    bool Tick(float dt);
    void Draw(Canvas& canvas, const Rect& line) const;
    float Width(Canvas& canvas) const { return kIndent + canvas.Measure(Type::Strong, text_.Text()); }

    // Ce que l'utilisateur peut faire maintenant.
    static std::wstring Hint(const Live& live, bool listening);

private:
    static constexpr float kIndent = 18;  // place du point

    SwapText text_;
    motion::Spring dot_{0, motion::kFade};   // 1 : active
    motion::Spring halo_{0, motion::kFade};  // 1 : en cours
    float time_ = 0;
};

// Nombre avec une décimale, écrit comme dans la langue affichée.
std::wstring Decimal(double value);
// « 8,3 touches/s », à partir du temps entre deux touches. Vide s'il n'est pas mesuré.
std::wstring Rate(uint32_t microseconds);
