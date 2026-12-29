// Surface de dessin : Direct2D pour les formes, DirectWrite pour le texte.
#pragma once

#include <d2d1.h>
#include <dwrite_3.h>

#include <cstdint>
#include <string>
#include <utility>
#include <vector>

#include "app/Com.h"
#include "ui/Icons.h"
#include "ui/Theme.h"

struct Rect {
    float x = 0, y = 0, w = 0, h = 0;

    float Right() const { return x + w; }
    float Bottom() const { return y + h; }
    float CenterX() const { return x + w / 2; }
    float CenterY() const { return y + h / 2; }
    bool Contains(float px, float py) const { return px >= x && px < Right() && py >= y && py < Bottom(); }
    Rect Offset(float dx, float dy) const { return {x + dx, y + dy, w, h}; }
    Rect Inflate(float d) const { return {x - d, y - d, w + 2 * d, h + 2 * d}; }

    // Boîte centrée en hauteur sur une ligne : toute la mise en page part de là.
    static Rect Line(float x, float centerY, float w, float h) { return {x, centerY - h / 2, w, h}; }
};

enum class Align { Left, Center, Right };

class Canvas {
public:
    ~Canvas();
    bool Init();

    // Prépare une image. Faux si aucune surface n'est disponible pour l'instant.
    bool Begin(HWND hwnd, UINT dpi);
    // Faux si l'image est perdue : il faut la redessiner.
    bool End();
    void Resize(UINT width, UINT height);

    // Opacité et décalage hérités par tout ce qui est dessiné ensuite.
    class Group {
    public:
        Group(Canvas& canvas, float alpha, float dx = 0, float dy = 0);
        ~Group();
        Group(const Group&) = delete;
        Group& operator=(const Group&) = delete;

    private:
        Canvas& canvas_;
        float alpha_, dx_, dy_;
    };

    // ---- formes
    void Clear(uint32_t color);
    void Fill(const Rect& r, float radius, uint32_t color, float alpha = 1);
    void Stroke(const Rect& r, float radius, uint32_t color, float width = 1, float alpha = 1);
    void Circle(float x, float y, float radius, uint32_t color, float alpha = 1);
    void Ring(float x, float y, float radius, uint32_t color, float width, float alpha = 1);
    void Line(float x0, float y0, float x1, float y1, uint32_t color, float width = 1, float alpha = 1);
    void Shadow(const Rect& r, float radius, float blur, float dy, float alpha);
    void PushClip(const Rect& r);
    void PopClip();

    // Icône de la grille 16 × 16, centrée dans `box`.
    void Draw(Icon icon, const Rect& box, uint32_t color, float alpha = 1, float degrees = 0, float scale = 1);

    // Logo d'origine, tracé à partir de la géométrie de app.ico. `box` est son cadre exact :
    // sa hauteur vaut `kLogoRatio` fois sa largeur. `crisp` cale les touches sur les pixels.
    static constexpr float kLogoRatio = 154.0f / 238.0f;
    void Logo(const Rect& box, float alpha = 1, bool crisp = false);

    // ---- texte
    // Centré verticalement dans `box`, sur la hauteur des capitales. Avec `wrap`, il
    // commence en haut de la boîte et passe à la ligne.
    void Text(Type type, const std::wstring& text, const Rect& box, Align align, uint32_t color, float alpha = 1,
              bool wrap = false);
    // Centré dans la boîte, réduit si nécessaire pour y tenir (noms de raccourcis longs).
    void TextFit(Type type, const std::wstring& text, const Rect& box, uint32_t color, float alpha = 1);
    // Aligné à gauche, coupé par des points de suspension s'il dépasse. Un chemin de fichier est
    // coupé par le début : son nom compte plus que le disque.
    void TextClip(Type type, const std::wstring& text, const Rect& box, uint32_t color, float alpha = 1);
    // Aligné à gauche et centré verticalement, même sur plusieurs lignes.
    void TextBlock(Type type, const std::wstring& text, const Rect& box, uint32_t color, float alpha = 1);

    float Measure(Type type, const std::wstring& text);  // largeur sur une ligne
    float Height(Type type, const std::wstring& text, float width);  // hauteur, avec retours à la ligne
    std::vector<float> Stops(Type type, const std::wstring& text);  // début de chaque caractère, et fin du texte
    static float LineHeight(Type type) { return theme::kTextStyles[int(type)].lineHeight; }

    // Aligne sur les pixels réels : les bords restent nets à 125 % ou 150 %.
    float Snap(float v) const;
    Rect Crisp(const Rect& r) const;

private:
    struct CachedLayout {
        Type type;
        float width;
        bool wrap;
        std::wstring text;
        Com<IDWriteTextLayout> layout;
        float textWidth, textHeight;
        unsigned lastUse;
    };

    bool LoadFonts();
    bool CreateFormats();
    bool CreateIcons();
    bool CreateTarget(HWND hwnd);
    const CachedLayout* Layout(Type type, const std::wstring& text, float width, bool wrap);
    ID2D1SolidColorBrush* Brush(uint32_t color, float alpha);
    float PixelWidth(float width) const;
    void DrawLayout(const CachedLayout& layout, float x, float y, uint32_t color, float alpha);

    Com<ID2D1Factory> factory_;
    Com<ID2D1HwndRenderTarget> target_;
    Com<ID2D1SolidColorBrush> brush_;
    Com<ID2D1StrokeStyle> round_;
    Com<ID2D1PathGeometry> icons_[int(Icon::Count)];
    Com<IDWriteFactory> write_;
    Com<IDWriteInMemoryFontFileLoader> fontLoader_;
    Com<IDWriteFontCollection> fonts_;
    Com<IDWriteTextFormat> formats_[int(Type::Count)];
    Com<IDWriteTypography> tabular_;
    Com<IDWriteRenderingParams> textParams_;
    std::vector<CachedLayout> layouts_;
    unsigned frame_ = 0;
    float scale_ = 1;

    float alpha_ = 1, dx_ = 0, dy_ = 0;
};
