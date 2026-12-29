// Mouvement : durées, courbes et ressorts. Rien ne bouge sans raison, et tout s'interrompt.
#pragma once

#include <algorithm>
#include <cmath>

namespace motion {

// ---------------------------------------------------------------- durées, en secondes

inline constexpr float kHover = 0.14f;
inline constexpr float kPress = 0.10f;
inline constexpr float kFade = 0.20f;
inline constexpr float kPage = 0.28f;
inline constexpr float kMenu = 0.18f;
inline constexpr float kTheme = 0.16f;
inline constexpr float kHintDelay = 0.55f;  // attente avant une bulle d'aide

// Écran de chargement. L'application est déjà prête pendant qu'il joue, et un clic ou une touche le
// passe : `kSplashEnter` est l'apparition du logo et des points, `kSplashLeave` le passage à l'écran
// suivant, `kSplashTurn` un tour de la lumière.
inline constexpr float kSplashEnter = 0.32f;
inline constexpr float kSplashLeave = 0.45f;
inline constexpr float kSplashTurn = 1.1f;

// Une animation sans fin n'a pas besoin de suivre un écran à 144 Hz.
inline constexpr double kAmbientFrame = 1 / 60.0;
inline constexpr double kBackgroundFrame = 1 / 30.0;  // le jeu est au premier plan

// ---------------------------------------------------------------- courbes

inline float Clamp01(float t) { return std::min(1.0f, std::max(0.0f, t)); }
inline float EaseOut(float t) {
    t = 1 - Clamp01(t);
    return 1 - t * t * t;
}
inline float EaseInOut(float t) {
    t = Clamp01(t);
    return t < 0.5f ? 4 * t * t * t : 1 - std::pow(2 - 2 * t, 3.0f) / 2;
}
inline float Lerp(float a, float b, float t) { return a + (b - a) * t; }

// ---------------------------------------------------------------- intensité

// Full : tout. Reduced : des transitions deux fois plus brèves, sans pulsation, ni secousse, ni
// écran de chargement. None : rien ne bouge, comme quand Windows demande de réduire les animations.
enum class Level : unsigned char { Full, Reduced, None };

inline Level& Current() {
    static Level level = Level::Full;
    return level;
}
inline bool Enabled() { return Current() != Level::None; }
inline bool Lively() { return Current() == Level::Full; }

// ---------------------------------------------------------------- ressort

// Amortissement critique : il rejoint sa cible sans rebond, quelle que soit la fréquence
// d'affichage, et peut changer de cible en plein mouvement sans à-coup.
class Spring {
public:
    explicit Spring(float value = 0, float seconds = kFade) : value_(value), target_(value), seconds_(seconds) {}

    void To(float target) { target_ = target; }
    void To(float target, float seconds) {
        target_ = target;
        seconds_ = seconds;
    }
    void Snap(float value) {
        value_ = target_ = value;
        velocity_ = 0;
    }

    // Vrai tant que le ressort bouge.
    bool Tick(float dt) {
        if (value_ == target_ && velocity_ == 0) return false;
        if (!Enabled()) {
            Snap(target_);
            return false;
        }
        const float seconds = Lively() ? seconds_ : seconds_ / 2;
        const float omega = 6.6f / seconds;  // à 1 % de la cible après `seconds`
        const float gap = value_ - target_;
        const float decay = std::exp(-omega * dt);
        const float carry = (velocity_ + omega * gap) * dt;
        velocity_ = (velocity_ - omega * carry) * decay;
        value_ = target_ + (gap + carry) * decay;
        if (std::fabs(value_ - target_) < 0.001f && std::fabs(velocity_) < 0.01f) Snap(target_);
        return true;
    }

    float Value() const { return value_; }
    float Target() const { return target_; }
    operator float() const { return value_; }

private:
    float value_, target_, velocity_ = 0, seconds_;
};

// Secousse horizontale brève, pour un refus.
class Shake {
public:
    void Start() { time_ = Lively() ? 0 : kDuration; }
    bool Tick(float dt) {
        if (time_ >= kDuration) return false;
        time_ += dt;
        return true;
    }
    float Offset() const {
        if (time_ >= kDuration) return 0;
        const float left = 1 - time_ / kDuration;
        return 5 * left * left * std::sin(time_ * 46);
    }

private:
    static constexpr float kDuration = 0.36f;
    float time_ = kDuration;
};

}  // namespace motion
