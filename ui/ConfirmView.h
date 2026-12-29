// Question posée avant toute action définitive : ce qui va disparaître, ce qui reste, et deux
// boutons. Entrée et Échap annulent. La même page affiche ensuite le compte rendu.
#pragma once

#include <functional>
#include <string>
#include <vector>

#include "ui/View.h"

struct Question {
    struct Item {
        std::wstring name, detail;  // ce que c'est, et où
    };
    struct Group {
        std::wstring title;
        std::vector<Item> items;
    };

    std::wstring title, note;
    std::vector<Group> groups;
    std::wstring footer;

    std::wstring accept, cancel;  // sans `cancel`, un seul bouton : c'est un compte rendu
    std::function<void()> onAccept, onCancel;
};

class ConfirmView : public View {
public:
    ConfirmView();

    void Ask(Question question);

    Widget* Default() override { return cancel_.visible ? &cancel_ : &accept_; }
    bool Key(WPARAM vk) override;
    bool Wheel(float notches) override { return scroll_.Wheel(notches); }
    void Draw(Canvas& canvas) override;

private:
    Question question_;
    Scroller scroll_;
    Button accept_, cancel_;
};
