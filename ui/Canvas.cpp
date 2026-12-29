#include "ui/Canvas.h"

#include <d2d1helper.h>

#include <algorithm>
#include <cmath>

#include "app/Storage.h"
#include "app/System.h"
#include "res/resource.h"

namespace {

using CreateDirect2D = HRESULT(WINAPI*)(D2D1_FACTORY_TYPE, REFIID, const D2D1_FACTORY_OPTIONS*, void**);
using CreateDirectWrite = HRESULT(WINAPI*)(DWRITE_FACTORY_TYPE, REFIID, IUnknown**);

constexpr float kInvisible = 0.004f;  // en dessous, rien ne se voit : inutile de dessiner
constexpr size_t kCachedLayouts = 160;  // le clavier dessiné en demande une centaine

D2D1_RECT_F ToD2D(const Rect& r) { return D2D1::RectF(r.x, r.y, r.Right(), r.Bottom()); }

D2D1_COLOR_F ToColor(uint32_t color, float alpha) {
    const auto channel = [color](int shift) { return float((color >> shift) & 0xFF) / 255.0f; };
    return D2D1::ColorF(channel(16), channel(8), channel(0), alpha);
}

// Nombre décimal simple, comme ceux de ui/Icons.h.
float ReadNumber(const char*& text) {
    const auto digit = [&text] { return *text >= '0' && *text <= '9'; };
    while (*text == ' ') ++text;
    const float sign = *text == '-' ? -1.0f : 1.0f;
    if (*text == '-') ++text;
    float value = 0;
    for (; digit(); ++text) value = value * 10 + float(*text - '0');
    if (*text == '.') ++text;
    float unit = 0.1f;
    for (; digit(); ++text) {
        value += float(*text - '0') * unit;
        unit /= 10;
    }
    return sign * value;
}

// Lit un tracé de ui/Icons.h : M, L, C et Z, en coordonnées absolues.
void TracePath(const char* path, ID2D1GeometrySink& sink, D2D1_FIGURE_BEGIN begin) {
    bool open = false;
    const auto point = [&path] {
        const float x = ReadNumber(path);
        return D2D1::Point2F(x, ReadNumber(path));
    };
    const auto close = [&](D2D1_FIGURE_END how) {
        if (open) sink.EndFigure(how);
        open = false;
    };
    while (*path) {
        switch (*path++) {
            case 'M':
                close(D2D1_FIGURE_END_OPEN);
                sink.BeginFigure(point(), begin);
                open = true;
                break;
            case 'L': sink.AddLine(point()); break;
            case 'C': {
                D2D1_BEZIER_SEGMENT curve;
                curve.point1 = point();
                curve.point2 = point();
                curve.point3 = point();
                sink.AddBezier(curve);
                break;
            }
            case 'Z': close(D2D1_FIGURE_END_CLOSED); break;
            default: break;
        }
    }
    close(D2D1_FIGURE_END_OPEN);
}

}  // namespace

// ---------------------------------------------------------------- initialisation

Canvas::~Canvas() {
    layouts_.clear();
    for (auto& format : formats_) format.Reset();
    fonts_.Reset();
    if (fontLoader_ && write_) write_->UnregisterFontFileLoader(fontLoader_.Get());
}

bool Canvas::Init() {
    const auto createDirect2D = sys::Import<CreateDirect2D>(L"d2d1.dll", "D2D1CreateFactory");
    const auto createDirectWrite = sys::Import<CreateDirectWrite>(L"dwrite.dll", "DWriteCreateFactory");
    if (!createDirect2D || !createDirectWrite) return false;
    if (FAILED(createDirect2D(D2D1_FACTORY_TYPE_SINGLE_THREADED, __uuidof(ID2D1Factory), nullptr,
                              reinterpret_cast<void**>(factory_.Out()))))
        return false;
    if (FAILED(createDirectWrite(DWRITE_FACTORY_TYPE_SHARED, __uuidof(IDWriteFactory),
                                 reinterpret_cast<IUnknown**>(write_.Out()))))
        return false;

    const D2D1_STROKE_STYLE_PROPERTIES round = D2D1::StrokeStyleProperties(
        D2D1_CAP_STYLE_ROUND, D2D1_CAP_STYLE_ROUND, D2D1_CAP_STYLE_ROUND, D2D1_LINE_JOIN_ROUND);
    if (FAILED(factory_->CreateStrokeStyle(round, nullptr, 0, round_.Out()))) return false;

    if (!LoadFonts()) storage::Log(L"Police intégrée indisponible, Segoe UI utilisée", GetLastError());
    return CreateIcons() && CreateFormats();
}

bool Canvas::CreateIcons() {
    for (int i = 0; i < int(Icon::Count); ++i) {
        Com<ID2D1GeometrySink> sink;
        if (FAILED(factory_->CreatePathGeometry(icons_[i].Out())) || FAILED(icons_[i]->Open(sink.Out()))) return false;
        sink->SetFillMode(D2D1_FILL_MODE_WINDING);
        TracePath(kIcons[i].path, *sink.Get(),
                  kIcons[i].stroke > 0 ? D2D1_FIGURE_BEGIN_HOLLOW : D2D1_FIGURE_BEGIN_FILLED);
        if (FAILED(sink->Close())) return false;
    }
    return true;
}

// Les polices sont dans l'exécutable et chargées en mémoire : rien n'est installé ni extrait.
bool Canvas::LoadFonts() {
    Com<IDWriteFactory5> factory;
    if (!write_.As(factory)) return false;
    if (FAILED(factory->CreateInMemoryFontFileLoader(fontLoader_.Out()))) return false;
    if (FAILED(write_->RegisterFontFileLoader(fontLoader_.Get()))) {
        fontLoader_.Reset();
        return false;
    }

    Com<IDWriteFontSetBuilder1> builder;
    if (FAILED(factory->CreateFontSetBuilder(builder.Out()))) return false;
    for (int id : {IDR_FONT_REGULAR, IDR_FONT_MEDIUM, IDR_FONT_SEMIBOLD}) {
        const sys::Blob data = sys::Resource(id);
        if (!data.bytes) return false;
        Com<IDWriteFontFile> file;
        if (FAILED(fontLoader_->CreateInMemoryFontFileReference(write_.Get(), data.bytes, data.size, nullptr,
                                                                file.Out())))
            return false;
        if (FAILED(builder->AddFontFile(file.Get()))) return false;
    }

    Com<IDWriteFontSet> set;
    Com<IDWriteFontCollection1> collection;
    if (FAILED(builder->CreateFontSet(set.Out()))) return false;
    if (FAILED(factory->CreateFontCollectionFromFontSet(set.Get(), collection.Out()))) return false;
    UINT32 index = 0;
    BOOL found = FALSE;
    if (FAILED(collection->FindFamilyName(theme::kFontFamily, &index, &found)) || !found) return false;
    return collection.As(fonts_);
}

bool Canvas::CreateFormats() {
    const wchar_t* family = fonts_ ? theme::kFontFamily : theme::kFallbackFamily;

    // Hauteur des capitales : elle sert à centrer le texte à l'œil dans les boutons.
    float capRatio = 0.7f;
    Com<IDWriteFontCollection> collection = fonts_;
    if (!collection) write_->GetSystemFontCollection(collection.Out(), FALSE);
    UINT32 index = 0;
    BOOL found = FALSE;
    if (collection && SUCCEEDED(collection->FindFamilyName(family, &index, &found)) && found) {
        Com<IDWriteFontFamily> fontFamily;
        Com<IDWriteFont> font;
        if (SUCCEEDED(collection->GetFontFamily(index, fontFamily.Out())) &&
            SUCCEEDED(fontFamily->GetFirstMatchingFont(DWRITE_FONT_WEIGHT_MEDIUM, DWRITE_FONT_STRETCH_NORMAL,
                                                       DWRITE_FONT_STYLE_NORMAL, font.Out()))) {
            DWRITE_FONT_METRICS metrics{};
            font->GetMetrics(&metrics);
            if (metrics.designUnitsPerEm && metrics.capHeight)
                capRatio = float(metrics.capHeight) / float(metrics.designUnitsPerEm);
        }
    }

    for (int i = 0; i < int(Type::Count); ++i) {
        const theme::TextStyle& style = theme::kTextStyles[i];
        if (FAILED(write_->CreateTextFormat(family, fonts_.Get(), DWRITE_FONT_WEIGHT(style.weight),
                                            DWRITE_FONT_STYLE_NORMAL, DWRITE_FONT_STRETCH_NORMAL, style.size, L"fr-FR",
                                            formats_[i].Out())))
            return false;
        const float baseline = (style.lineHeight + capRatio * style.size) / 2;
        formats_[i]->SetLineSpacing(DWRITE_LINE_SPACING_METHOD_UNIFORM, style.lineHeight, baseline);
    }

    // Chiffres de largeur fixe, pour que la valeur ne tremble pas pendant le réglage.
    if (SUCCEEDED(write_->CreateTypography(tabular_.Out()))) {
        const DWRITE_FONT_FEATURE feature = {DWRITE_FONT_FEATURE_TAG_TABULAR_FIGURES, 1};
        tabular_->AddFontFeature(feature);
    }

    Com<IDWriteRenderingParams> defaults;
    if (SUCCEEDED(write_->CreateRenderingParams(defaults.Out())))
        write_->CreateCustomRenderingParams(defaults->GetGamma(), defaults->GetEnhancedContrast(), 0,
                                            DWRITE_PIXEL_GEOMETRY_FLAT, DWRITE_RENDERING_MODE_NATURAL_SYMMETRIC,
                                            textParams_.Out());
    return true;
}

// ---------------------------------------------------------------- image

// Rendu logiciel d'abord : la fenêtre est petite et presque toujours immobile, à côté d'un jeu
// qui a besoin de la carte graphique. Le pilote graphique n'est donc pas chargé dans le
// processus, ce qui économise de la mémoire et du temps au démarrage.
bool Canvas::CreateTarget(HWND hwnd) {
    RECT client;
    GetClientRect(hwnd, &client);
    const auto window =
        D2D1::HwndRenderTargetProperties(hwnd, D2D1::SizeU(UINT32(client.right), UINT32(client.bottom)));
    for (const auto type : {D2D1_RENDER_TARGET_TYPE_SOFTWARE, D2D1_RENDER_TARGET_TYPE_DEFAULT}) {
        const auto properties =
            D2D1::RenderTargetProperties(type, D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_IGNORE));
        if (FAILED(factory_->CreateHwndRenderTarget(properties, window, target_.Out()))) continue;
        if (SUCCEEDED(target_->CreateSolidColorBrush(D2D1::ColorF(0, 0, 0), brush_.Out()))) {
            // Niveaux de gris : le texte garde le même aspect pendant les fondus.
            target_->SetTextAntialiasMode(D2D1_TEXT_ANTIALIAS_MODE_GRAYSCALE);
            if (textParams_) target_->SetTextRenderingParams(textParams_.Get());
            return true;
        }
        target_.Reset();
    }
    return false;
}

bool Canvas::Begin(HWND hwnd, UINT dpi) {
    scale_ = float(dpi) / 96;
    if (!target_ && !CreateTarget(hwnd)) return false;
    target_->SetDpi(float(dpi), float(dpi));
    target_->BeginDraw();
    ++frame_;
    return true;
}

bool Canvas::End() {
    const bool drawn = SUCCEEDED(target_->EndDraw());
    if (!drawn) {  // tout sera recréé à la prochaine image
        brush_.Reset();
        target_.Reset();
    }
    // Les textes qui ne servent plus sont oubliés.
    if (layouts_.size() > kCachedLayouts)
        layouts_.erase(std::remove_if(layouts_.begin(), layouts_.end(),
                                      [this](const CachedLayout& c) { return frame_ - c.lastUse > 2; }),
                       layouts_.end());
    return drawn;
}

void Canvas::Resize(UINT width, UINT height) {
    if (target_ && FAILED(target_->Resize(D2D1::SizeU(width, height)))) {
        brush_.Reset();
        target_.Reset();
    }
}

Canvas::Group::Group(Canvas& canvas, float alpha, float dx, float dy)
    : canvas_(canvas), alpha_(canvas.alpha_), dx_(canvas.dx_), dy_(canvas.dy_) {
    canvas.alpha_ *= alpha;
    canvas.dx_ += dx;
    canvas.dy_ += dy;
}

Canvas::Group::~Group() {
    canvas_.alpha_ = alpha_;
    canvas_.dx_ = dx_;
    canvas_.dy_ = dy_;
}

// ---------------------------------------------------------------- formes

ID2D1SolidColorBrush* Canvas::Brush(uint32_t color, float alpha) {
    brush_->SetColor(ToColor(color, alpha * alpha_));
    return brush_.Get();
}

float Canvas::Snap(float v) const { return std::round(v * scale_) / scale_; }

Rect Canvas::Crisp(const Rect& r) const {
    const float x = Snap(r.x), y = Snap(r.y);
    return {x, y, Snap(r.Right()) - x, Snap(r.Bottom()) - y};
}

// Épaisseur d'un trait, arrondie à un nombre entier de pixels pour rester nette.
float Canvas::PixelWidth(float width) const { return std::max(1.0f, std::round(width * scale_)) / scale_; }

void Canvas::Clear(uint32_t color) { target_->Clear(ToColor(color, 1)); }

void Canvas::Fill(const Rect& r, float radius, uint32_t color, float alpha) {
    if (alpha * alpha_ <= kInvisible || r.w <= 0 || r.h <= 0) return;
    const D2D1_RECT_F rect = ToD2D(r.Offset(dx_, dy_));
    if (radius <= 0) {
        target_->FillRectangle(rect, Brush(color, alpha));
    } else {
        radius = std::min(radius, std::min(r.w, r.h) / 2);
        target_->FillRoundedRectangle(D2D1::RoundedRect(rect, radius, radius), Brush(color, alpha));
    }
}

void Canvas::Stroke(const Rect& r, float radius, uint32_t color, float width, float alpha) {
    if (alpha * alpha_ <= kInvisible) return;
    width = PixelWidth(width);
    const Rect inner = r.Offset(dx_, dy_).Inflate(-width / 2);  // le trait reste dans la boîte
    const float inside = std::max(0.0f, radius - width / 2);
    target_->DrawRoundedRectangle(D2D1::RoundedRect(ToD2D(inner), inside, inside), Brush(color, alpha), width);
}

void Canvas::Circle(float x, float y, float radius, uint32_t color, float alpha) {
    if (alpha * alpha_ <= kInvisible || radius <= 0) return;
    target_->FillEllipse(D2D1::Ellipse(D2D1::Point2F(x + dx_, y + dy_), radius, radius), Brush(color, alpha));
}

void Canvas::Ring(float x, float y, float radius, uint32_t color, float width, float alpha) {
    if (alpha * alpha_ <= kInvisible || radius <= 0) return;
    target_->DrawEllipse(D2D1::Ellipse(D2D1::Point2F(x + dx_, y + dy_), radius, radius), Brush(color, alpha), width);
}

void Canvas::Line(float x0, float y0, float x1, float y1, uint32_t color, float width, float alpha) {
    if (alpha * alpha_ <= kInvisible) return;
    if (x0 == x1 || y0 == y1) {  // filet horizontal ou vertical : un rectangle net
        const float w = PixelWidth(width);
        const Rect r = x0 == x1 ? Rect{Snap(x0), y0, w, y1 - y0} : Rect{x0, Snap(y0), x1 - x0, w};
        target_->FillRectangle(ToD2D(r.Offset(dx_, dy_)), Brush(color, alpha));
        return;
    }
    target_->DrawLine(D2D1::Point2F(x0 + dx_, y0 + dy_), D2D1::Point2F(x1 + dx_, y1 + dy_), Brush(color, alpha), width,
                      round_.Get());
}

// Ombre douce : des couches très transparentes, de plus en plus larges.
void Canvas::Shadow(const Rect& r, float radius, float blur, float dy, float alpha) {
    alpha *= theme::Colors().shadow;
    if (alpha * alpha_ <= kInvisible) return;
    constexpr int kLayers = 6;
    for (int i = kLayers; i >= 1; --i) {
        const float spread = blur * float(i) / kLayers;
        Fill(r.Offset(0, dy).Inflate(spread - blur * 0.35f), radius + spread, 0x000000, alpha / kLayers);
    }
}

void Canvas::PushClip(const Rect& r) {
    target_->PushAxisAlignedClip(ToD2D(r.Offset(dx_, dy_)), D2D1_ANTIALIAS_MODE_PER_PRIMITIVE);
}

void Canvas::PopClip() { target_->PopAxisAlignedClip(); }

void Canvas::Draw(Icon icon, const Rect& box, uint32_t color, float alpha, float degrees, float scale) {
    if (alpha * alpha_ <= kInvisible || scale <= 0) return;
    const IconData& data = kIcons[int(icon)];
    const float size = std::min(box.w, box.h) / 16 * scale;
    const float angle = degrees * 3.14159265f / 180;
    const float c = size * std::cos(angle), s = size * std::sin(angle);
    const float x = box.CenterX() + dx_, y = box.CenterY() + dy_;
    target_->SetTransform(D2D1::Matrix3x2F(c, s, -s, c, x - 8 * c + 8 * s, y - 8 * s - 8 * c));
    ID2D1PathGeometry* shape = icons_[int(icon)].Get();
    if (data.stroke > 0) target_->DrawGeometry(shape, Brush(color, alpha), data.stroke, round_.Get());
    else target_->FillGeometry(shape, Brush(color, alpha));
    target_->SetTransform(D2D1::Matrix3x2F::Identity());
}

// Géométrie relevée sur l'image de 256 pixels de app.ico : quatre touches de 70 unités, 14 unités
// d'écart, coins de 15, contour de 5. La touche rouge est en bas à gauche.
void Canvas::Logo(const Rect& box, float alpha, bool crisp) {
    const float unit = box.w / 238;
    float size = 70 * unit, gap = 14 * unit, line = 5 * unit, x = box.x, y = box.y;
    if (crisp) {
        size = Snap(size);
        gap = std::max(1 / scale_, Snap(gap));
        x = Snap(x);
        y = Snap(y);
    }
    line = std::max(1 / scale_, crisp ? Snap(line) : line);

    const float step = size + gap, radius = 15 * unit;
    Fill({x, y + step, size, size}, radius, theme::kLogoRed, alpha);
    for (const Rect& key : {Rect{x + step, y, size, size}, Rect{x + step, y + step, size, size},
                            Rect{x + 2 * step, y + step, size, size}}) {
        Fill(key, radius, theme::kLogoInk, alpha);
        Fill(key.Inflate(-line), std::max(0.0f, radius - line), theme::kLogoKey, alpha);
    }
}

// ---------------------------------------------------------------- texte

const Canvas::CachedLayout* Canvas::Layout(Type type, const std::wstring& text, float width, bool wrap) {
    if (!wrap) width = 4096;
    for (CachedLayout& c : layouts_) {
        if (c.type == type && c.wrap == wrap && c.width == width && c.text == text) {
            c.lastUse = frame_;
            return &c;
        }
    }

    CachedLayout c{type, width, wrap, text, {}, 0, 0, frame_};
    const theme::TextStyle& style = theme::kTextStyles[int(type)];
    if (FAILED(write_->CreateTextLayout(text.c_str(), UINT32(text.size()), formats_[int(type)].Get(), width, 4096,
                                        c.layout.Out())))
        return nullptr;
    const DWRITE_TEXT_RANGE all = {0, UINT32(text.size())};
    c.layout->SetWordWrapping(wrap ? DWRITE_WORD_WRAPPING_WRAP : DWRITE_WORD_WRAPPING_NO_WRAP);
    if (style.tabular && tabular_) c.layout->SetTypography(tabular_.Get(), all);
    if (style.tracking != 0) {
        Com<IDWriteTextLayout1> spaced;
        if (c.layout.As(spaced)) spaced->SetCharacterSpacing(0, style.tracking * style.size, 0, all);
    }
    DWRITE_TEXT_METRICS metrics{};
    c.layout->GetMetrics(&metrics);
    c.textWidth = metrics.widthIncludingTrailingWhitespace;
    c.textHeight = float(std::max<UINT32>(1, metrics.lineCount)) * style.lineHeight;
    layouts_.push_back(std::move(c));
    return &layouts_.back();
}

void Canvas::DrawLayout(const CachedLayout& c, float x, float y, uint32_t color, float alpha) {
    target_->DrawTextLayout(D2D1::Point2F(x + dx_, y + dy_), c.layout.Get(), Brush(color, alpha));
}

void Canvas::Text(Type type, const std::wstring& text, const Rect& box, Align align, uint32_t color, float alpha,
                  bool wrap) {
    if (text.empty() || alpha * alpha_ <= kInvisible) return;
    const CachedLayout* c = Layout(type, text, box.w, wrap);
    if (!c) return;
    float x = box.x;
    if (align == Align::Center) x += (box.w - c->textWidth) / 2;
    if (align == Align::Right) x += box.w - c->textWidth;
    const float y = wrap ? box.y : box.CenterY() - LineHeight(type) / 2;
    DrawLayout(*c, x, y, color, alpha);
}

void Canvas::TextFit(Type type, const std::wstring& text, const Rect& box, uint32_t color, float alpha) {
    if (text.empty() || alpha * alpha_ <= kInvisible) return;
    const CachedLayout* c = Layout(type, text, box.w, false);
    if (!c) return;
    const float ratio = std::min(1.0f, box.w / std::max(1.0f, c->textWidth));
    const D2D1_POINT_2F center = D2D1::Point2F(box.CenterX() + dx_, box.CenterY() + dy_);
    if (ratio < 1) target_->SetTransform(D2D1::Matrix3x2F::Scale(ratio, ratio, center));
    DrawLayout(*c, box.CenterX() - c->textWidth / 2, box.CenterY() - LineHeight(type) / 2, color, alpha);
    if (ratio < 1) target_->SetTransform(D2D1::Matrix3x2F::Identity());
}

void Canvas::TextBlock(Type type, const std::wstring& text, const Rect& box, uint32_t color, float alpha) {
    if (text.empty() || alpha * alpha_ <= kInvisible) return;
    if (const CachedLayout* c = Layout(type, text, box.w, true))
        DrawLayout(*c, box.x, box.CenterY() - c->textHeight / 2, color, alpha);
}

float Canvas::Measure(Type type, const std::wstring& text) {
    const CachedLayout* c = text.empty() ? nullptr : Layout(type, text, 0, false);
    return c ? c->textWidth : 0;
}

float Canvas::Height(Type type, const std::wstring& text, float width) {
    const CachedLayout* c = text.empty() ? nullptr : Layout(type, text, width, true);
    return c ? c->textHeight : 0;
}

std::vector<float> Canvas::Stops(Type type, const std::wstring& text) {
    std::vector<float> stops(text.size() + 1, 0.0f);
    const CachedLayout* c = text.empty() ? nullptr : Layout(type, text, 0, false);
    std::vector<DWRITE_CLUSTER_METRICS> clusters(text.size());
    UINT32 count = 0;
    if (!c || FAILED(c->layout->GetClusterMetrics(clusters.data(), UINT32(clusters.size()), &count))) return stops;
    // Un caractère composé de plusieurs codes n'a qu'une position : son début.
    size_t at = 0;
    float x = 0;
    for (UINT32 i = 0; i < count; ++i) {
        for (UINT32 k = 0; k < clusters[i].length && at < text.size(); ++k) stops[at++] = x;
        x += clusters[i].width;
    }
    for (; at < stops.size(); ++at) stops[at] = x;
    return stops;
}

void Canvas::TextClip(Type type, const std::wstring& text, const Rect& box, uint32_t color, float alpha) {
    if (text.empty() || alpha * alpha_ <= kInvisible) return;
    if (Measure(type, text) <= box.w) {
        Text(type, text, box, Align::Left, color, alpha);
        return;
    }
    constexpr wchar_t kDots[] = L"…";
    const float room = box.w - Measure(type, kDots);
    const std::vector<float> stops = Stops(type, text);
    std::wstring shown;
    for (size_t slash = text.find(L'\\'); slash != std::wstring::npos && shown.empty();
         slash = text.find(L'\\', slash + 1))
        if (stops.back() - stops[slash] <= room) shown = kDots + text.substr(slash);
    if (shown.empty()) {
        size_t end = 0;
        while (end < text.size() && stops[end + 1] <= room) ++end;
        while (end && text[end - 1] == L' ') --end;
        shown = text.substr(0, end) + kDots;
    }
    Text(type, shown, box, Align::Left, color, alpha);
}
