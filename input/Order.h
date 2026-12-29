// Vérifie que les touches simulées reviennent de Windows dans l'ordre où la macro les joue, même quand
// son sens change en cours de route. Aucun appel à Windows ici.
#pragma once

#include "app/Config.h"

class Order {
public:
    // Nouvelle exécution. `whole` : suivie depuis son début, elle part donc de la touche de départ,
    // de rang `first`. Sinon, la première touche vue sert de repère.
    void Restart(bool whole, int first = 0) {
        whole_ = whole;
        first_ = first;
        last_ = kNone;
        exact_ = true;
    }

    // Sens joué. Quand il change, des touches déjà parties dans l'ancien peuvent encore arriver.
    void SetReversed(bool reversed) {
        if (reversed != reversed_) late_ = kLate;
        reversed_ = reversed;
    }

    // Une touche vient d'arriver. `move` est son rang dans la séquence, ou -1.
    void Mark(int move) {
        if (last_ == kNone) {
            if (whole_ && move != first_) exact_ = false;
        } else if (move == config::NextMove(last_, reversed_)) {
            late_ = 0;
        } else if (late_ > 0 && move == config::NextMove(last_, !reversed_)) {
            --late_;
        } else {
            exact_ = false;
        }
        last_ = move;
    }

    bool Exact() const { return exact_; }

private:
    static constexpr int kNone = -1;
    static constexpr int kLate = 2;  // au-delà, ce n'est plus du retard : le mauvais sens est joué

    int first_ = 0, last_ = kNone, late_ = 0;
    bool whole_ = true, reversed_ = false, exact_ = true;
};
