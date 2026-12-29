#include "ui/CreditsView.h"

#include <string>

#include "app/Identity.h"
#include "app/System.h"
#include "res/resource.h"
#include "ui/Strings.h"
#include "version.h"

using namespace theme;

namespace {

constexpr float kSplit = kMargin + 264;       // identité à gauche, technologies à droite
constexpr float kStrip = kPanelTop + 170;     // rappel des règles, sur toute la largeur
constexpr float kLeft = kMargin + kPadding;
constexpr float kRight = kSplit + kPadding;
constexpr float kRoles = kRight + 164;

constexpr float kLogoWidth = 56;
constexpr float kRowName = kPanelTop + 34;
constexpr float kRowAbout = kPanelTop + 104;
constexpr float kRowTechnologies = kPanelTop + 27;
constexpr float kTechnologyStep = 23;

// Uniquement ce qui sert réellement à l'application.
constexpr struct {
    const wchar_t* name;
    text::Text role;
} kTechnologies[] = {
    {L"C++17", text::kRoleLanguage},
    {L"Win32", text::kRoleSystem},
    {L"Direct2D, DirectWrite", text::kRoleDrawing},
    {L"CMake, MinGW-w64", text::kRoleBuild},
    {L"Schibsted Grotesk", text::kRoleFont},
};

}  // namespace

// ---------------------------------------------------------------- crédits

CreditsView::CreditsView() {
    licenses_.bounds = Rect::Line(kPanelRight - 150, kFooter, 150, 24);
    licenses_.align = Align::Right;
    licenses_.onClick = [this] { onLicenses(); };
    widgets_ = {&licenses_};
}

void CreditsView::Localize() { licenses_.label = text::kLicenses; }

void CreditsView::Draw(Canvas& canvas) {
    const Palette& c = Colors();
    canvas.Line(kSplit, kPanelTop, kSplit, kStrip, c.border);
    canvas.Line(kMargin, kStrip, kPanelRight, kStrip, c.border);

    // Identité
    const float logo = kLogoWidth * Canvas::kLogoRatio;
    canvas.Logo(Rect::Line(kLeft, kRowName + 1, kLogoWidth, logo), 1, true);
    const float name = kLeft + kLogoWidth + 16;
    const std::wstring version = std::wstring(text::kVersion) + L"" APP_VERSION_TEXT;
    if (identity::HasOfficialName()) {
        canvas.Text(Type::Title, identity::kOfficialName, Rect::Line(name, kRowName - 9, kSplit - name, 24), Align::Left,
                    c.text);
        canvas.Text(Type::Caption, version, Rect::Line(name, kRowName + 12, kSplit - name, 16), Align::Left, c.secondary);
    } else {  // pas encore de nom officiel : le logo seul, avec la version
        canvas.Text(Type::Label, version, Rect::Line(name, kRowName + 1, kSplit - name, 18), Align::Left, c.secondary);
    }
    canvas.Text(Type::Label, text::kAbout, Rect::Line(kLeft, kRowAbout, kSplit - kLeft, 18), Align::Left, c.text);
    canvas.Text(Type::Caption, text::kAboutOffline, Rect::Line(kLeft, kRowAbout + 21, kSplit - kLeft, 16), Align::Left,
                c.secondary);

    // Technologies
    canvas.Text(Type::Strong, text::kTechnologies, Rect::Line(kRight, kRowTechnologies, 200, 18), Align::Left, c.text);
    float y = kRowTechnologies + kTechnologyStep + 2;
    for (const auto& technology : kTechnologies) {
        canvas.Text(Type::Label, technology.name, Rect::Line(kRight, y, kRoles - kRight, 18), Align::Left, c.text);
        canvas.Text(Type::Caption, technology.role, Rect::Line(kRoles, y, kPanelRight - kRoles, 16), Align::Left,
                    c.secondary);
        y += kTechnologyStep;
    }

    // Règles d'utilisation
    const float middle = (kStrip + kPanelBottom) / 2;
    const float words = kLeft + 30;
    canvas.Draw(Icon::Warning, Rect::Line(kLeft, middle - 0.5f, 18, 18), c.accent);
    canvas.Text(Type::Caption, text::kOnlyWhereAllowed, Rect::Line(words, middle - 9, kPanelRight - words, 16),
                Align::Left, c.text);
    canvas.Text(Type::Caption, text::kResponsibility, Rect::Line(words, middle + 9, kPanelRight - words, 16),
                Align::Left, c.secondary);

    DrawAll(canvas, widgets_);
    canvas.Text(Type::Caption, text::kCopyright, Rect::Line(kMargin, kFooter, 440, 16), Align::Left, c.secondary);
}

// ---------------------------------------------------------------- licences

LicensesView::LicensesView() {
    text_.scroll.view = {kLeft, kPanelTop + 14, kPanelRight - 12 - kLeft, kPanelHeight - 28};
    back_.bounds = Rect::Line(kMargin, kFooter, 140, 24);
    back_.lead = Icon::Back;
    back_.onClick = [this] { onBack(); };
    widgets_ = {&text_.scroll, &back_};
}

void LicensesView::Localize() { back_.label = text::kBackToCredits; }

void LicensesView::Shown(bool visible) {
    if (!visible) return;
    text_.scroll.ToTop();
    if (text_.Empty()) text_.SetText(sys::Widen(sys::ResourceText(IDR_LICENSES)));
}

bool LicensesView::Key(WPARAM vk) {
    if (vk == VK_ESCAPE) {
        onBack();
        return true;
    }
    return text_.scroll.Adjust(vk);  // les flèches défilent sans avoir à choisir le texte
}

void LicensesView::Draw(Canvas& canvas) {
    text_.Draw(canvas);
    DrawAll(canvas, widgets_);
}
