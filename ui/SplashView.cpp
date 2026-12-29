#include "ui/SplashView.h"

#include <cmath>

using namespace theme;
using motion::Clamp01;
using motion::EaseInOut;
using motion::EaseOut;
using motion::Lerp;

namespace {

constexpr float kTurn = 6.2831853f;

constexpr float kLogoWidth = 84;
constexpr float kRadius = 70;        // rayon de l'anneau
constexpr int kDots = 14;
constexpr float kDotRadius = 2.5f;   // au repos
constexpr float kDotLit = 3.3f;      // au passage de la lumière
constexpr float kRest = 0.16f;       // opacité d'un point éteint
constexpr float kTrail = 0.62f;      // longueur de la traîne, en fraction de tour
constexpr float kDrift = 0.09f;      // rotation de l'anneau lui-même, en tours par seconde

// Éclat d'un point à `behind` tour derrière la lumière : vif au passage, puis une décroissance douce.
float Glow(float behind) {
    behind -= std::floor(behind);
    if (behind > kTrail) return 0;
    const float t = 1 - behind / kTrail;
    return t * t * (3 - 2 * t);
}

}  // namespace

void SplashView::Start(const Rect& logo, float width, float height) {
    target_ = logo;
    Resize(width, height);
    time_ = leave_ = light_ = 0;
    leaving_ = false;
    active_ = motion::Lively();
}

void SplashView::Resize(float width, float height) {
    centerX_ = width / 2;
    centerY_ = height / 2;
    size_ = std::min(1.0f, height / (2.6f * kRadius));
}

void SplashView::Skip() {
    if (active_) leaving_ = true;
}

bool SplashView::Tick(float dt) {
    if (!active_) return false;
    time_ += dt;
    light_ += dt / motion::kSplashTurn;
    if (leaving_) {
        leave_ += dt;
        if (leave_ >= motion::kSplashLeave) active_ = false;
    } else if (time_ >= motion::kSplashEnter) {
        leaving_ = true;
    }
    if (!motion::Lively()) active_ = false;  // animations réduites ou coupées entre-temps
    return true;  // l'image suivante remet le logo dans la barre
}

float SplashView::Reveal() const {
    return active_ ? EaseOut((leave_ / motion::kSplashLeave - 0.55f) / 0.45f) : 1;
}

void SplashView::DrawRing(Canvas& canvas, float leave) const {
    const Palette& c = Colors();
    const float fade = 1 - EaseOut(leave * 2.2f);
    if (fade <= 0.01f) return;
    const float radius = kRadius * size_ * (1 + 0.10f * EaseOut(leave));
    for (int i = 0; i < kDots; ++i) {
        const float place = float(i) / kDots;
        // À l'apparition, les points naissent l'un après l'autre, dans le sens de la lumière.
        const float born = EaseOut((time_ - 0.03f - 0.20f * place) / 0.18f);
        if (born <= 0) continue;
        const float glow = Glow(light_ - place);
        const float angle = -kTurn / 4 + (place + kDrift * time_) * kTurn;
        const float x = centerX_ + radius * std::cos(angle), y = centerY_ + radius * std::sin(angle);
        const float dot = Lerp(kDotRadius, kDotLit, glow) * size_ * Lerp(0.6f, 1, born);
        // Le point le plus vif prend le rouge du logo ; la traîne garde la couleur du texte.
        const uint32_t color = Mix(c.text, c.accent, Clamp01((glow - 0.82f) / 0.18f));
        canvas.Circle(x, y, dot, color, fade * born * Lerp(kRest, 1, glow));
    }
}

void SplashView::Draw(Canvas& canvas) {
    const float leave = Clamp01(leave_ / motion::kSplashLeave);
    DrawRing(canvas, leave);

    // Le logo apparaît, puis rejoint sa place dans la barre.
    const float shown = EaseOut(time_ / 0.30f), flight = EaseInOut(leave);
    const float width = Lerp(kLogoWidth * size_ * Lerp(0.92f, 1, shown), target_.w, flight);
    const float height = width * Canvas::kLogoRatio;
    const float x = Lerp(centerX_, target_.CenterX(), flight), y = Lerp(centerY_, target_.CenterY(), flight);
    canvas.Logo({x - width / 2, y - height / 2, width, height}, shown);
}
