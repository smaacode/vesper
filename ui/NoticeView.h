// Avertissement affiché au lancement, jusqu'à ce que l'utilisateur choisisse de le masquer.
// La macro reste hors service tant qu'il n'est pas validé.
#pragma once

#include <functional>

#include "ui/View.h"

class NoticeView : public View {
public:
    std::function<void(bool hideNextTime)> onAccept;

    NoticeView();

    void Localize() override;
    void Draw(Canvas& canvas) override;
    Widget* Default() override { return &accept_; }

private:
    Checkbox hide_;
    Button accept_;
};
