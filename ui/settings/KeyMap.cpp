#include "ui/settings/KeyMap.h"

#include <cmath>

using namespace theme;

namespace {

// Clavier sans pavé numérique, en unités : une touche de lettre mesure 1 × 1.
constexpr float kColumns = 18.25f;
constexpr float kRowsHigh = 6.25f;
constexpr float kGap = 3;
constexpr float kRadius = 4;

// Suite de touches de même taille, aux codes de scan consécutifs.
struct Run {
    uint16_t first;
    int count;
    float x, y, w;
};

constexpr float kY0 = 0, kY1 = 1.25f, kY2 = 2.25f, kY3 = 3.25f, kY4 = 4.25f, kY5 = 5.25f;
constexpr float kNav = 15.25f;  // flèches et bloc Inser, Suppr...

constexpr Run kCommon[] = {
    {0x01, 1, 0, kY0, 1},          {0x3B, 4, 2, kY0, 1},             {0x3F, 4, 6.5f, kY0, 1},
    {0x43, 2, 11, kY0, 1},         {0x57, 2, 13, kY0, 1},            {0x137, 1, kNav, kY0, 1},
    {0x46, 1, kNav + 1, kY0, 1},   {key::kPause, 1, kNav + 2, kY0, 1},

    {0x29, 1, 0, kY1, 1},          {0x02, 12, 1, kY1, 1},            {0x0E, 1, 13, kY1, 2},
    {0x152, 1, kNav, kY1, 1},      {0x147, 1, kNav + 1, kY1, 1},     {0x149, 1, kNav + 2, kY1, 1},

    {0x0F, 1, 0, kY2, 1.5f},       {0x10, 12, 1.5f, kY2, 1},
    {0x153, 1, kNav, kY2, 1},      {0x14F, 1, kNav + 1, kY2, 1},     {0x151, 1, kNav + 2, kY2, 1},

    {0x3A, 1, 0, kY3, 1.75f},      {0x1E, 11, 1.75f, kY3, 1},

    {0x2C, 10, 2.25f, kY4, 1},     {0x36, 1, 12.25f, kY4, 2.75f},    {0x148, 1, kNav + 1, kY4, 1},

    {0x1D, 1, 0, kY5, 1.25f},      {0x15B, 1, 1.25f, kY5, 1.25f},    {0x38, 1, 2.5f, kY5, 1.25f},
    {0x39, 1, 3.75f, kY5, 6.25f},  {0x138, 1, 10, kY5, 1.25f},       {0x15C, 1, 11.25f, kY5, 1.25f},
    {0x15D, 1, 12.5f, kY5, 1.25f}, {0x11D, 1, 13.75f, kY5, 1.25f},
    {0x14B, 1, kNav, kY5, 1},      {0x150, 1, kNav + 1, kY5, 1},     {0x14D, 1, kNav + 2, kY5, 1},
};

// Ce qui change entre un clavier européen et un clavier américain.
constexpr Run kEuropean[] = {{0x2B, 1, 12.75f, kY3, 1}, {0x2A, 1, 0, kY4, 1.25f}, {0x56, 1, 1.25f, kY4, 1}};
constexpr Run kAmerican[] = {{0x2B, 1, 13.5f, kY2, 1.5f}, {0x1C, 1, 12.75f, kY3, 2.25f}, {0x2A, 1, 0, kY4, 2.25f}};

// Touches marquées d'un signe : flèches, et double flèche pour les pages. Le chevron pointe vers le bas au repos.
constexpr struct {
    uint16_t code;
    float degrees;
    bool twice;
} kArrows[] = {{0x150, 0, false},  {0x14B, 90, false},  {0x148, 180, false},
               {0x14D, -90, false}, {0x149, 180, true}, {0x151, 0, true}};

}  // namespace

// ---------------------------------------------------------------- disposition

void KeyMap::Build(bool ansi) {
    keys_.clear();
    const auto add = [this](const Run& run) {
        for (int i = 0; i < run.count; ++i) {
            Key key{};
            key.code = uint16_t(run.first + i);
            key.place = {run.x + float(i) * run.w, run.y, run.w, 1};
            keys_.push_back(std::move(key));
        }
    };
    for (const Run& run : kCommon) add(run);
    if (ansi) {
        for (const Run& run : kAmerican) add(run);
    } else {
        for (const Run& run : kEuropean) add(run);
        Key enter{};
        enter.code = 0x1C;
        enter.place = {13.75f, kY2, 1.25f, 2};
        enter.shoulder = 0.25f;
        keys_.push_back(std::move(enter));
    }
    ansi_ = ansi;
}

void KeyMap::Place(const Rect& area) {
    unit_ = (area.w + kGap) / kColumns;
    bounds = {area.x, area.y, area.w, unit_ * kRowsHigh - kGap};
}

void KeyMap::Load(const Settings& settings) {
    if (keys_.empty() || ansi_ != key::IsAnsi()) {
        Build(key::IsAnsi());
        pointed_ = pressing_ = -1;
    }
    const Profile& profile = settings.Current();
    for (Key& key : keys_) {
        key.label = key::Cap(key.code);
        key.mark = Mark::None;
        for (Action action : kSharedActions)
            if (settings.For(action).key == key.code) key.mark = Mark::Shortcut;
        if (profile.MoveOf(key.code) >= 0) key.mark = Mark::Move;
        if (profile.strafe.key == key.code) key.mark = Mark::Strafe;
        key.first = key.mark == Mark::Move && profile.MoveOf(key.code) == profile.first;
    }
}

Rect KeyMap::BoxOf(const Key& key) const {
    return {bounds.x + key.place.x * unit_, bounds.y + key.place.y * unit_, key.place.w * unit_ - kGap,
            key.place.h * unit_ - kGap};
}

Rect KeyMap::BoundsOf(uint16_t code) const {
    for (const Key& key : keys_)
        if (key.code == code) return BoxOf(key);
    return bounds;
}

// ---------------------------------------------------------------- souris et clavier

int KeyMap::At(float x, float y) const {
    for (size_t i = 0; i < keys_.size(); ++i)
        if (BoxOf(keys_[i]).Inflate(kGap / 2).Contains(x, y)) return int(i);
    return -1;
}

void KeyMap::Point(int index) {
    if (index == pointed_) return;
    pointed_ = index;
    if (onPoint) onPoint();
}

uint16_t KeyMap::Pointed() const {
    const bool shown = pointed_ >= 0 && (Hovered() || focus_.Target() > 0);
    return shown ? keys_[size_t(pointed_)].code : key::kNone;
}

void KeyMap::PointerDown(float x, float y) {
    Point(At(x, y));
    pressing_ = pointed_;
}

void KeyMap::Activate() {
    if (pointed_ >= 0 && onPick) onPick(keys_[size_t(pointed_)].code);
}

// Les flèches vont à la touche voisine, jugée sur sa distance et son alignement.
bool KeyMap::Adjust(WPARAM vk) {
    if (vk != VK_LEFT && vk != VK_RIGHT && vk != VK_UP && vk != VK_DOWN) return false;
    if (pointed_ < 0) {
        Point(At(bounds.CenterX() - 3 * unit_, bounds.CenterY()));
        return true;
    }
    const bool sideways = vk == VK_LEFT || vk == VK_RIGHT;
    const float way = vk == VK_LEFT || vk == VK_UP ? -1.0f : 1.0f;
    const Rect from = keys_[size_t(pointed_)].place;
    int best = -1;
    float least = 1e9f;
    for (size_t i = 0; i < keys_.size(); ++i) {
        const Rect& to = keys_[i].place;
        const float dx = to.CenterX() - from.CenterX(), dy = to.CenterY() - from.CenterY();
        const float along = way * (sideways ? dx : dy), aside = std::fabs(sideways ? dy : dx);
        if (along < 0.45f || (sideways && aside > 0.6f)) continue;
        const float distance = sideways ? along + 4 * aside : 3 * along + aside;
        if (distance < least) {
            least = distance;
            best = int(i);
        }
    }
    if (best >= 0) Point(best);
    return true;
}

// ---------------------------------------------------------------- dessin

bool KeyMap::Tick(float dt) {
    bool moving = Widget::Tick(dt);
    for (size_t i = 0; i < keys_.size(); ++i) {
        Key& key = keys_[i];
        key.down = pressed && pressed(key.code);
        key.played = simulated && simulated(key.code);
        const bool aimed = int(i) == pointed_ && Hovered();
        const bool clicked = aimed && press_.Target() > 0 && int(i) == pressing_;
        const bool down = key.down || key.played || clicked;
        // L'appui est franc, le relâchement traîne : on lit le rythme même à grande vitesse.
        key.press.To(down ? 1.0f : 0.0f, down ? 0.03f : 0.14f);
        key.lit.To(key.played ? 1.0f : 0.0f, key.played ? 0.03f : 0.14f);
        key.hover.To(aimed || key.down ? 1.0f : 0.0f);
        moving |= key.press.Tick(dt);
        moving |= key.lit.Tick(dt);
        moving |= key.hover.Tick(dt);
    }
    return moving;
}

void KeyMap::DrawKeyCap(Canvas& canvas, const Key& key) const {
    const Palette& c = Colors();
    const float press = motion::Clamp01(key.press), lit = motion::Clamp01(key.lit);
    const float travel = canvas.Snap(1);
    const Rect rest = canvas.Crisp(BoxOf(key));
    const bool known = key.mark != Mark::None;
    const bool macro = key.mark == Mark::Strafe || key.mark == Mark::Move;

    const uint32_t edge = Mix(c.edge, Mix(c.accent, 0x000000, 0.35f), lit);
    const uint32_t quiet = Mix(c.border, c.text, 0.02f + 0.12f * key.hover);
    const uint32_t line = Mix(macro ? c.accent : known ? Mix(c.border, c.text, 0.55f) : quiet, c.accent, lit);
    const uint32_t face =
        Mix(Mix(known ? c.key : Mix(c.surface, c.key, 0.5f), c.text, 0.07f * key.hover), c.accent, lit);
    const float width = canvas.Snap(key.mark == Mark::Strafe ? 2 : 1);

    // La touche Entrée européenne est faite de deux rectangles : le contour passe dessous, la face
    // dessus, et la jointure ne se voit pas.
    const float shoulder = key.shoulder * unit_;
    const Rect upper = canvas.Crisp({rest.x - shoulder, rest.y, rest.w + shoulder, unit_ - kGap});
    const auto layer = [&](float dy, float inset, uint32_t color) {
        canvas.Fill(rest.Offset(0, dy).Inflate(-inset), kRadius - inset, color);
        if (shoulder > 0) canvas.Fill(upper.Offset(0, dy).Inflate(-inset), kRadius - inset, color);
    };
    layer(travel, 0, edge);
    layer(travel * press, 0, line);
    layer(travel * press, width, face);
    const Rect body = rest.Offset(0, travel * press);

    const uint32_t ink = lit > 0.6f ? c.onAccent : Mix(known ? c.text : c.secondary, c.text, key.hover);
    // Touche de départ : le même point que sur l'accueil, dans le coin que la légende laisse libre.
    if (key.first) canvas.Circle(body.Right() - 5, body.y + 5, 1.75f, lit > 0.6f ? c.onAccent : c.accent);
    const float x = body.CenterX(), y = body.CenterY();
    for (const auto& arrow : kArrows) {
        if (arrow.code != key.code) continue;
        const float apart = arrow.twice ? 2.2f : 0;
        canvas.Draw(Icon::Chevron, Rect::Line(x - 6, y - apart, 12, 12), ink, 1, arrow.degrees);
        if (arrow.twice) canvas.Draw(Icon::Chevron, Rect::Line(x - 6, y + apart, 12, 12), ink, 1, arrow.degrees);
        return;
    }
    if (key.code == key::kPause) {
        for (float side : {-2.5f, 2.5f}) canvas.Line(x + side, y - 4, x + side, y + 4, ink, 1.5f);
        return;
    }
    // Les touches de fonction gardent la taille d'une lettre, les mots sont plus petits.
    const bool word = key.label.size() > 3 || (key.label.size() > 1 && key.place.y > 0) || key.code == key::kEscape;
    canvas.TextFit(word ? Type::Legend : Type::Caption, key.label, body.Inflate(key.place.w > 1 ? -4 : -2), ink);
}

void KeyMap::Draw(Canvas& canvas) {
    for (const Key& key : keys_) DrawKeyCap(canvas, key);
    if (pointed_ >= 0)
        canvas.Stroke(BoxOf(keys_[size_t(pointed_)]).Inflate(2), kRadius + 2, Colors().text, 1.5f, focus_);
}
