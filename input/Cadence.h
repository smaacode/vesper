// Cadence mesurée sur les derniers pas : moyenne et écart type. Aucun appel à Windows ici.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>

class Cadence {
public:
    void Restart() { *this = Cadence(); }

    // Un pas vient d'avoir lieu. `now` est une heure croissante, en microsecondes.
    void Mark(int64_t now) {
        if (started_) {
            gaps_[next_] = float(now - last_);
            next_ = (next_ + 1) % kWindow;
            count_ = std::min(count_ + 1, kWindow);
        }
        started_ = true;
        last_ = now;
    }

    bool Ready() const { return count_ >= 2; }

    // En microsecondes.
    uint32_t Average() const { return count_ ? uint32_t(std::lround(Mean())) : 0; }
    uint32_t Deviation() const {
        if (!Ready()) return 0;
        const float mean = Mean();
        float sum = 0;
        for (int i = 0; i < count_; ++i) sum += (gaps_[i] - mean) * (gaps_[i] - mean);
        return uint32_t(std::lround(std::sqrt(sum / float(count_))));
    }

private:
    static constexpr int kWindow = 16;  // deux secondes à la vitesse par défaut

    float Mean() const {
        float sum = 0;
        for (int i = 0; i < count_; ++i) sum += gaps_[i];
        return sum / float(count_);
    }

    float gaps_[kWindow] = {};
    int count_ = 0, next_ = 0;
    int64_t last_ = 0;
    bool started_ = false;
};
