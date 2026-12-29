// Diagnostic : ce que l'application consomme en ce moment, et l'intégrité de ses fichiers.
#pragma once

#include "app/Diagnostics.h"
#include "app/Integrity.h"
#include "ui/settings/SettingsPage.h"

class DiagnosticsPage : public SettingsPage {
public:
    // Ce que la vérification a trouvé. `ignored` : lignes du fichier de réglages qui n'ont pas servi.
    struct Findings {
        integrity::Report program;
        bool saved = false;
        int ignored = 0;
    };
    struct Handlers {
        std::function<Findings()> check;
        std::function<void(const std::wstring&)> copy;
        std::function<void(bool)> watch;  // la page s'ouvre ou se ferme
    } on;

    DiagnosticsPage();

    struct Reading {
        Usage usage;
        float frame = 0;                      // durée du dessin d'une image, en millisecondes
        uint32_t average = 0, deviation = 0;  // temps entre deux touches envoyées, en microsecondes. 0 : à l'arrêt
    };
    void SetReading(const Reading& reading) { reading_ = reading; }

    void Load(const Settings&, bool) override {}
    const text::Text& Footer() const override { return text::kOffline; }

    void Localize() override;
    void Shown(bool visible) override;
    bool Tick(float dt) override;
    void Draw(Canvas& canvas) override;

private:
    void Check();
    void DrawFindings(Canvas& canvas) const;

    Reading reading_;
    Findings findings_;
    bool checked_ = false;
    std::wstring hash_;
    motion::Spring shown_{0, motion::kFade};
    Button check_;
    TextLink copy_;
    float copiedFor_ = 0;
};
