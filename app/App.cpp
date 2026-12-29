#include "app/App.h"

#include <algorithm>

#include "app/Compat.h"
#include "app/Config.h"
#include "app/Storage.h"
#include "app/System.h"
#include "ui/Strings.h"

namespace {

constexpr UINT_PTR kSaveTimer = 1;  // 2 appartient à la zone de notification
constexpr UINT_PTR kUsageTimer = 3;
constexpr UINT kSaveDelay = 300;
constexpr UINT kUsageInterval = 1000;

int Fail(const wchar_t* message) {
    storage::Log(message, GetLastError());
    MessageBoxW(nullptr, message, text::kAppTitle.Get(), MB_OK | MB_ICONERROR);
    return 1;
}

motion::Level LevelOf(MotionChoice choice) {
    switch (choice) {
        case MotionChoice::Reduced: return motion::Level::Reduced;
        case MotionChoice::None: return motion::Level::None;
        default: return motion::Level::Full;
    }
}

text::Language LanguageOf(LanguageChoice choice) {
    const bool french = choice == LanguageChoice::Windows ? sys::PrefersFrench() : choice == LanguageChoice::French;
    return french ? text::Language::French : text::Language::English;
}

const text::Text& NameOf(setup::Kind kind) {
    using setup::Kind;
    switch (kind) {
        case Kind::Program: return text::kItemProgram;
        case Kind::Shortcut: return text::kItemShortcut;
        case Kind::AppEntry: return text::kItemEntry;
        case Kind::Startup: return text::kItemStartup;
        case Kind::Settings: return text::kItemSettings;
        case Kind::Journal: return text::kItemJournal;
        case Kind::Temporary: return text::kItemTemporary;
        default: return text::kItemFolder;
    }
}

// Nom de fichier tiré d'un nom de profil.
std::wstring FileName(std::wstring name) {
    for (wchar_t& c : name)
        if (c < 0x20 || std::wstring(L"<>:\"/\\|?*").find(c) != std::wstring::npos) c = L'-';
    return name;
}

}  // namespace

UINT App::ShowMessage() {
    static const UINT message = RegisterWindowMessageW(compat::kShowMessage);
    return message;
}

int App::Run(const Launch& launch) {
    settings_ = Settings::Parse(storage::ReadSettings());
    text::Current() = LanguageOf(settings_.language);

    if (!window_.Create(text::kAppTitle.Get())) return Fail(text::kDisplayFailed.Get());
    if (!input_.Start(window_.Handle())) return Fail(text::kInputFailed.Get());
    setup::RepairStartup();

    ConnectWindow();
    ConnectPages();
    ConnectHome();
    ConnectSettings();
    tray_.Attach(window_.Handle());
    Apply(false);

    // Sans avertissement à valider, la macro répond dès maintenant, pendant l'écran de chargement.
    ready_ = !settings_.showNotice && !launch.uninstall;
    input_.SetReady(ready_);
    settingsView_.Open(launch.uninstall ? Section::Removal : Section::Profiles, false);
    navigation_.Go(launch.uninstall ? Page::Settings : ready_ ? Page::Home : Page::Notice, false);
    started_ = true;

    // Un avertissement à valider doit rester à portée de clic : la fenêtre n'est alors que réduite.
    const Window::Opening opening = !launch.withWindows        ? Window::Opening::Normal
                                    : settings_.tray && ready_ ? Window::Opening::Hidden
                                                               : Window::Opening::Minimized;
    window_.Open(navigation_, splash_, Navigation::LogoBox(), opening);

    const int code = window_.Run();
    Shutdown();
    input_.Stop();
    if (erase_) setup::EraseOnExit(false);
    return code;
}

// ---------------------------------------------------------------- liaisons

void App::ConnectWindow() {
    window_.on.frame = [this] {
        RefreshLive();
        navigation_.HideLogo(splash_.Active());
    };
    window_.on.opened = [this] { OnOpened(); };
    window_.on.deactivated = [this] { EndCapture(); };
    window_.on.pointerDown = [this](const Widget* widget) {
        if (!capturing_) return;
        for (ShortcutPage* page : shortcutPages_) {
            const ShortcutRow* row = page->Row(captureAction_);
            if (row && widget == &row->field) return;  // son propre clic gère l'annulation
        }
        EndCapture();
    };
    // Espace ou Entrée peuvent servir de touche de strafe : elles n'actionnent alors aucun bouton. Pendant
    // l'écriture d'un nom, elles redeviennent des touches comme les autres.
    window_.on.keysCaptured = [this] {
        return capturing_ || (input_.TriggerHeld() && !(input_.Paused() & InputThread::kTyping));
    };
    window_.on.closing = [this] { Shutdown(); };
    window_.on.systemChanged = [this] { Apply(true); };
    window_.on.locked = [this](bool locked) {
        input_.SetPaused(InputThread::kLocked, locked);
        window_.Invalidate();
    };
    window_.on.minimizing = [this] { return settings_.tray; };
    window_.on.message = [this](UINT message, WPARAM w, LPARAM l) { OnMessage(message, w, l); };
}

void App::ConnectPages() {
    navigation_.Add(Page::Notice, notice_);
    navigation_.Add(Page::Settings, settingsView_);
    navigation_.Add(Page::Updates, updates_);
    navigation_.Add(Page::Credits, credits_);
    navigation_.Add(Page::Licenses, licenses_);
    navigation_.Add(Page::Confirm, confirm_);
    navigation_.on.theme = [this] {
        settings_.theme = light_ ? ThemeChoice::Dark : ThemeChoice::Light;
        Commit();
    };
    navigation_.on.minimize = [this] { window_.Minimize(); };
    navigation_.on.close = [this] { window_.Close(); };
    navigation_.on.wake = [this](UINT milliseconds) { window_.Wake(milliseconds); };
    navigation_.on.opened = [this](Page page) { OnPage(page); };
    navigation_.onFocus = [this](Widget* widget) { window_.Focus(widget); };
    navigation_.onArrange = [this] { window_.RefreshHover(); };

    credits_.onLicenses = [this] { navigation_.Go(Page::Licenses); };
    licenses_.onBack = [this] { navigation_.Go(Page::Credits); };
    notice_.onAccept = [this](bool hide) { AcceptNotice(hide); };
}

void App::ConnectHome() {
    const auto arm = [this](bool armed) { input_.SetArmed(armed); };
    const auto select = [this](size_t index) { SelectProfile(index); };
    const auto capture = [this](Action action) { BeginCapture(action); };
    main_.on.capture = compact_.on.capture = settingsView_.keys.onCapture = capture;
    main_.on.armed = compact_.on.armed = arm;
    main_.on.profile = compact_.on.profile = settingsView_.profiles.on.select = select;
    main_.on.direction = compact_.on.direction = [this](bool reversed) {
        settings_.Current().reversed = reversed;
        Commit();
    };
    main_.on.first = compact_.on.first = [this](int move) {
        settings_.Current().first = move;
        Commit();
    };
    main_.on.mode = [this](Mode mode) {
        settings_.Current().mode = mode;
        Commit();
    };
    main_.on.delay = [this](int milliseconds) {
        settings_.Current().delayMs = milliseconds;
        Commit();
    };
    main_.on.manage = [this] {
        settingsView_.Open(Section::Profiles, false);
        navigation_.Go(Page::Settings);
    };
}

void App::ConnectSettings() {
    settingsView_.SetEdit([this](const SettingsPage::Change& change) {
        change(settings_);
        Commit();
    });
    settingsView_.onRestore = [this](Category category) { Restore(category); };
    settingsView_.onSection = [this] { EndCapture(); };

    ProfilesPage& profiles = settingsView_.profiles;
    profiles.on.create = [this] { AddProfile(false); };
    profiles.on.duplicate = [this] { AddProfile(true); };
    profiles.on.remove = [this] { AskDeleteProfile(); };
    profiles.on.import = [this] { ImportFile(); };
    profiles.on.save = [this] { ExportFile(); };
    profiles.on.typing = [this](bool typing) { input_.SetPaused(InputThread::kTyping, typing); };
    profiles.on.rename = [this](const std::wstring& name) {
        const std::wstring free = settings_.FreeName(name, int(settings_.active));
        if (free.empty() || free == settings_.Current().name) return;  // un nom vide garde l'ancien
        settings_.Current().name = free;
        Commit();
    };

    KeyboardPage& keyboard = settingsView_.keyboard;
    keyboard.SetSource([this](uint16_t code) { return input_.Pressed(code); },
                       [this](uint16_t code) { return input_.Simulated(code); });
    keyboard.on.watch = [this](bool visible) { input_.Observe(visible); };
    keyboard.on.test = [this](bool test) { input_.SetTest(test); };
    keyboard.on.assign = [this](Action action, uint16_t code) { Assign(action, code); };
    keyboard.on.clear = [this](Action action) {
        settings_.Assign(action, {});
        Commit();
    };

    AdvancedPage& advanced = settingsView_.advanced;
    advanced.on.startup = [this](bool on) {
        if (!setup::SetStartsWithWindows(on)) storage::Log(L"Démarrage avec Windows non modifié", GetLastError());
        settingsView_.advanced.SetStartup(setup::StartsWithWindows(), true);
    };
    advanced.on.install = [this] { AskInstall(); };

    DiagnosticsPage& diagnostics = settingsView_.diagnostics;
    diagnostics.on.check = [this] { return CheckFiles(); };
    diagnostics.on.copy = [this](const std::wstring& text) { sys::WriteClipboard(window_.Handle(), text); };
    diagnostics.on.watch = [this](bool visible) {
        KillTimer(window_.Handle(), kUsageTimer);
        if (!visible) return;
        RefreshUsage();
        SetTimer(window_.Handle(), kUsageTimer, kUsageInterval, nullptr);
    };
    settingsView_.removal.onAsk = [this](setup::Scope scope) { AskRemoval(scope); };
}

void App::OnMessage(UINT message, WPARAM w, LPARAM l) {
    static const UINT taskbarCreated = RegisterWindowMessageW(L"TaskbarCreated");
    if (message == taskbarCreated) {  // l'Explorateur a redémarré
        tray_.OnTaskbarCreated();
        return;
    }
    if (message == ShowMessage()) {
        window_.Show();
        if (w == 1 && navigation_.Current() != Page::Confirm) {
            settingsView_.Open(Section::Removal, false);
            navigation_.Go(Page::Settings);
        }
        return;
    }
    switch (message) {
        case WM_TIMER:
            if (w == kSaveTimer) Save();
            else if (w == kUsageTimer) RefreshUsage();
            else if (w == tray::kTimer) tray_.OnTimer();
            break;
        case tray::kMessage:
            switch (tray_.OnMessage(w, l)) {
                case tray::Request::Open: window_.Show(); break;
                case tray::Request::Menu: ShowTrayMenu(); break;
                default: break;
            }
            break;
        case kMsgCaptured:
            if (capturing_) OnCaptured({uint16_t(w), uint8_t(l & 7)});
            break;
        case kMsgCaptureMods:
            if (!capturing_) break;
            for (ShortcutPage* page : shortcutPages_)
                if (ShortcutRow* row = page->Row(captureAction_))
                    row->SetPartial(uint8_t(w & 7), uint16_t(l), SingleKey(captureAction_));
            break;
        case kMsgCaptureCancelled: EndCapture(); break;
        case kMsgToggled:
            UpdateTrayTip();
            Announce(kAlertArmed, w ? text::kSayArmed : text::kSayDisarmed, w ? tray::Cue::On : tray::Cue::Off);
            break;
        case kMsgNextProfile:
            if (settings_.profiles.size() > 1 && !closing_) {
                SelectProfile((settings_.active + 1) % settings_.profiles.size());
                Announce(kAlertProfile, text::kSayProfile.Get() + settings_.Current().name, tray::Cue::On);
            }
            break;
        case kMsgStopped:
            refused_ = true;
            UpdateTrayTip();
            Announce(kAlertStopped, text::kSayStopped, tray::Cue::Alert);
            break;
        default: break;  // kMsgState, kMsgKeys : l'état est relu à chaque image
    }
    window_.Invalidate();
}

void App::RefreshLive() {
    if (closing_) return;
    Live live;
    live.hasTrigger = !settings_.Current().strafe.Empty();
    live.armed = input_.Armed();
    live.held = input_.TriggerHeld();
    live.running = engine_.Running();
    live.locked = input_.Paused() & InputThread::kLocked;
    live.step = engine_.Step();
    live.average = live.running ? engine_.Average() : 0;
    if (live.running) refused_ = false;
    live.refused = refused_;
    main_.SetLive(live);
    compact_.SetLive(live);

    KeyboardPage::Measure measure;
    measure.testing = input_.Testing();
    measure.running = live.running;
    measure.inOrder = input_.ReceivedInOrder();
    measure.average = input_.ReceivedAverage();
    measure.deviation = input_.ReceivedDeviation();
    settingsView_.keyboard.SetMeasure(measure);
}

void App::RefreshUsage() {
    DiagnosticsPage::Reading reading;
    reading.usage = meter_.Read();
    reading.frame = window_.DrawTime();
    if (engine_.Running()) {
        reading.average = engine_.Average();
        reading.deviation = engine_.Deviation();
    }
    settingsView_.diagnostics.SetReading(reading);
}

// ---------------------------------------------------------------- pages

void App::OnPage(Page page) {
    EndCapture();
    FitWindow();
    if (page == Page::Home && !ready_) {  // ouverte pour être désinstallée, finalement gardée
        if (settings_.showNotice) navigation_.Go(Page::Notice, started_);
        else AcceptNotice(false);
        return;
    }
    if (page == Page::Settings) {
        settingsView_.advanced.SetStartup(setup::StartsWithWindows(), false);
        settingsView_.advanced.SetInstallation(setup::RunningInstalled(), setup::Find().version);
    }
    window_.RefreshHover();
}

// Premier lancement : il ne manque que la touche, autant la demander tout de suite.
void App::OnOpened() {
    if (ready_ && settings_.Current().strafe.Empty() && navigation_.Current() == Page::Home && window_.InFront())
        BeginCapture(Action::Strafe);
}

void App::AcceptNotice(bool hideNextTime) {
    if (hideNextTime) {
        settings_.showNotice = false;
        Commit();
    }
    ready_ = true;
    input_.SetReady(true);
    navigation_.Go(Page::Home);
    OnOpened();
}

// ---------------------------------------------------------------- réglages

void App::Commit() {
    Apply(true);
    unsaved_ = true;
    SetTimer(window_.Handle(), kSaveTimer, kSaveDelay, nullptr);
    window_.Invalidate();
}

void App::Apply(bool animate) {
    key::UseLegends(settings_.legends);
    const text::Language language = LanguageOf(settings_.language);
    if (!started_ || language != text::Current()) {
        text::Current() = language;
        main_.Localize();
        compact_.Localize();
        navigation_.Localize();
        SetWindowTextW(window_.Handle(), text::kAppTitle.Get());  // barre des tâches, Alt + Tab
    }
    window_.SetMotion(LevelOf(settings_.motion));
    settingsView_.interface_.SetMotionBlocked(window_.MotionBlocked());
    ApplyTheme(animate);
    window_.SetOpacity(settings_.opacity);
    if (settings_.onTop != onTop_) window_.SetOnTop(settings_.onTop);
    onTop_ = settings_.onTop;
    if (settings_.compact) navigation_.SetHome(compact_, true);
    else navigation_.SetHome(main_, false);
    FitWindow();

    input_.Configure(settings_);
    main_.Load(settings_, animate);
    compact_.Load(settings_, animate);
    settingsView_.Load(settings_, animate);
    tray_.Keep(settings_.tray);
    UpdateTrayTip();
    window_.Invalidate();
}

void App::ApplyTheme(bool animate) {
    const bool light =
        settings_.theme == ThemeChoice::Windows ? sys::PrefersLightTheme() : settings_.theme == ThemeChoice::Light;
    if (started_ && light == light_) return;
    light_ = light;
    window_.SetTheme(light, animate);
    navigation_.SetLight(light, animate);
}

// L'accueil compact tient dans une petite fenêtre ; les autres pages reprennent toute leur place.
void App::FitWindow() {
    const bool small = settings_.compact && navigation_.Current() == Page::Home;
    const float width = small ? theme::kCompactWidth : theme::kWidth;
    const float height = small ? theme::kCompactHeight : theme::kHeight;
    navigation_.Resize(width, height);
    window_.SetSize(width, height);
}

void App::Save() {
    KillTimer(window_.Handle(), kSaveTimer);
    unsaved_ = false;
    const bool saved = storage::WriteSettings(settings_.Serialize());
    if (!saved) storage::Log(L"Réglages non enregistrés", GetLastError());
    settingsView_.SetSaved(saved);
    window_.Invalidate();
}

void App::Restore(Category category) {
    settings_.Restore(category);
    if (category == Category::Advanced) {  // ce réglage est gardé par Windows, pas dans notre fichier
        setup::SetStartsWithWindows(false);
        settingsView_.advanced.SetStartup(setup::StartsWithWindows(), true);
    }
    Commit();
}

// ---------------------------------------------------------------- profils

void App::SelectProfile(size_t index) {
    if (index >= settings_.profiles.size() || index == settings_.active) return;
    EndCapture();
    settings_.active = index;
    refused_ = false;
    Commit();
}

void App::AddProfile(bool copy) {
    settings_.NameProfiles(text::kMainProfile);
    Profile profile;
    if (copy) profile = settings_.Current();
    else profile.name = text::kNewProfile;
    if (!settings_.AddProfile(std::move(profile))) {
        settingsView_.Say(text::kTooMany);
        return;
    }
    Commit();
    if (!copy) settingsView_.profiles.Rename();
}

void App::AskDeleteProfile() {
    settings_.NameProfiles(text::kMainProfile);
    const Profile& profile = settings_.Current();
    Question question;
    question.title = text::kAskDeleteProfile.Get() + profile.name + text::kAskEnd.Get();
    question.groups = {{text::kDeleted, {{text::kItemProfile, profile.name}}},
                       {text::kKept, {{text::kItemOthers, {}}}}};
    question.accept = text::kDelete;
    question.cancel = text::kCancel;
    question.onCancel = [this] { BackToSettings(); };
    question.onAccept = [this, index = settings_.active] {  // le profil actif a pu changer entre-temps
        settings_.RemoveProfile(index);
        Commit();
        BackToSettings();
    };
    confirm_.Ask(std::move(question));
    navigation_.Go(Page::Confirm);
}

// Dans la fenêtre de Windows, on écrit un nom de fichier : la macro et ses raccourcis se taisent.
template <class Ask>
bool App::AskFile(Ask ask) {
    input_.SetPaused(InputThread::kTyping, true);
    const bool chosen = ask();
    input_.SetPaused(InputThread::kTyping, false);
    return chosen;
}

void App::ImportFile() {
    sys::FileChoice choice;
    if (!AskFile([&] { return sys::ChooseFileToOpen(window_.Handle(), text::kProfileFile, choice); })) return;
    Imported file = ReadExport(storage::ReadText(choice.path));
    if (file.content == Imported::Content::Unreadable) {
        settingsView_.Say(text::kImportFailed);
        return;
    }
    if (file.content == Imported::Content::Profiles) {
        settings_.NameProfiles(text::kMainProfile);
        bool room = true;
        for (Profile& profile : file.settings.profiles) {
            if (profile.name.empty()) profile.name = text::kMainProfile;
            room = room && settings_.AddProfile(std::move(profile));
        }
        Commit();
        settingsView_.Say(room ? text::kImported : text::kTooMany);
        return;
    }

    // Tous les réglages : ceux d'ici vont disparaître, il faut le dire avant.
    Question question;
    question.title = text::kAskReplace;
    Question::Group lost = {text::kDeleted, {}}, added = {text::kAdded, {}};
    for (const Profile& p : settings_.profiles) lost.items.push_back({text::kItemProfile, NameOf(p)});
    for (const Profile& p : file.settings.profiles) added.items.push_back({text::kItemProfile, NameOf(p)});
    question.groups = {lost, added};
    question.accept = text::kReplace;
    question.cancel = text::kCancel;
    question.onCancel = [this] { BackToSettings(); };
    question.onAccept = [this, imported = file.settings] {
        settings_ = imported;
        Commit();
        BackToSettings();
        settingsView_.Say(text::kReplacedAll);
    };
    confirm_.Ask(std::move(question));
    navigation_.Go(Page::Confirm);
}

void App::ExportFile() {
    settings_.NameProfiles(text::kMainProfile);
    sys::FileChoice choice;
    const std::wstring types[2] = {text::kProfileFile, text::kEverythingFile};
    const std::wstring name = FileName(settings_.Current().name);
    if (!AskFile([&] { return sys::ChooseFileToSave(window_.Handle(), name, types, choice); })) return;
    const std::string content = choice.type == 1 ? ExportAll(settings_) : ExportProfile(settings_.Current());
    const bool written = storage::WriteText(choice.path, content);
    settingsView_.Say(written ? text::kExported : text::kExportFailed);
}

// ---------------------------------------------------------------- saisie d'une touche

void App::BeginCapture(Action action) {
    const bool again = capturing_ && captureAction_ == action;
    EndCapture();
    if (again) return;  // un second clic annule
    capturing_ = true;
    captureAction_ = action;
    input_.BeginCapture(action);
    for (ShortcutPage* page : shortcutPages_)
        if (ShortcutRow* row = page->Row(action)) row->SetListening(true);
    window_.Invalidate();
}

void App::EndCapture() {
    if (!capturing_) return;
    capturing_ = false;
    input_.EndCapture();
    for (ShortcutPage* page : shortcutPages_)
        if (ShortcutRow* row = page->Row(captureAction_)) row->SetListening(false);
    window_.Invalidate();
}

void App::OnCaptured(const Shortcut& shortcut) {
    const Action action = captureAction_;
    const Verdict verdict = settings_.Check(action, shortcut);
    if (!verdict.Accepted()) {  // la saisie continue : une autre touche suffit
        for (ShortcutPage* page : shortcutPages_) {
            if (ShortcutRow* row = page->Row(action)) {
                row->SetPartial(0, 0, true);
                row->Refuse(Explain(verdict, settings_));
            }
        }
        return;
    }
    capturing_ = false;
    settings_.Assign(action, shortcut);
    Commit();
    input_.EndCapture();
    const std::wstring name = IsMove(action) ? key::Cap(shortcut.key) : shortcut.Name();
    for (ShortcutPage* page : shortcutPages_)
        if (ShortcutRow* row = page->Row(action)) row->Accept(name);
}

// Rôle choisi sur le clavier dessiné.
void App::Assign(Action action, uint16_t code) {
    if (settings_.For(action).key == code) return;
    const int from = settings_.Current().MoveOf(code);
    if (from >= 0 && IsMove(action)) {  // deux déplacements échangent leurs touches
        config::Moves& moves = settings_.Current().moves;
        std::swap(moves[size_t(from)], moves[size_t(MoveIndex(action))]);
        Commit();
        return;
    }
    const Verdict verdict = settings_.Check(action, {code, 0});
    if (!verdict.Accepted()) {
        settingsView_.keyboard.Refuse(Explain(verdict, settings_));
        return;
    }
    settings_.Assign(action, {code, 0});
    Commit();
}

// ---------------------------------------------------------------- zone de notification

// Seulement si la fenêtre n'est pas devant l'utilisateur : sinon, il voit déjà ce qui a changé.
void App::Announce(Alert kind, const std::wstring& message, tray::Cue cue) {
    if (window_.InFront() || closing_) return;
    if (settings_.alerts & kind) tray_.Notify(message, kind == kAlertStopped);
    if (settings_.alerts & kAlertSound) tray::Play(cue);
}

void App::UpdateTrayTip() {
    const Profile& profile = settings_.Current();
    const text::Text& state = profile.strafe.Empty() ? text::kNoTrigger
                              : input_.Armed()       ? text::kActive
                                                     : text::kInactive;
    tray_.SetTip(text::kAppTitle.Get() + (L"\n" + NameOf(profile)) + L"\n" + state.Get());
}

void App::ShowTrayMenu() {
    enum : int { kSeparator, kOpen, kArm, kQuit, kFirstProfile = 100 };
    const Profile& current = settings_.Current();
    std::vector<tray::Entry> profiles;
    for (size_t i = 0; i < settings_.profiles.size(); ++i)
        profiles.push_back({kFirstProfile + int(i), NameOf(settings_.profiles[i]), i == settings_.active, true, {}});
    std::vector<tray::Entry> entries = {{kOpen, text::kOpenWindow, false, true, {}}, {kSeparator, {}, false, true, {}}};
    if (current.mode == Mode::Toggle) {
        const bool usable = ready_ && !current.strafe.Empty();
        entries.push_back({kArm, input_.Armed() ? text::kDisarm : text::kArm, false, usable, {}});
    }
    if (profiles.size() > 1) entries.push_back({kFirstProfile - 1, text::kProfiles, false, true, profiles});
    if (entries.back().id != kSeparator) entries.push_back({kSeparator, {}, false, true, {}});
    entries.push_back({kQuit, text::kQuit, false, true, {}});

    const int chosen = tray::ShowMenu(window_.Handle(), entries);
    if (chosen == kOpen) window_.Show();
    else if (chosen == kArm) input_.SetArmed(!input_.Armed());
    else if (chosen == kQuit) window_.Close();
    else if (chosen >= kFirstProfile) SelectProfile(size_t(chosen - kFirstProfile));
    if (chosen != kQuit) UpdateTrayTip();
}

// ---------------------------------------------------------------- installation et suppression

void App::AskInstall() {
    const bool update = !setup::Find().path.empty();
    Question question;
    question.title = update ? text::kAskUpdate : text::kAskInstall;
    // Chaque élément est rangé d'après ce qui existe : après un changement de nom, l'exécutable et le
    // raccourci sont créés sous le nouveau nom, et seule l'inscription dans Windows est remplacée.
    Question::Group created = {text::kCreated, {}}, replaced = {text::kReplaced, {}};
    for (const setup::Item& item : setup::InstallPlan())
        (setup::InstallReplaces(item) ? replaced : created).items.push_back({NameOf(item.kind), item.path});
    if (!created.items.empty()) question.groups.push_back(created);
    if (!replaced.items.empty()) question.groups.push_back(replaced);
    // Une version installée sous un autre nom de fichier : ce qui porte encore l'ancien nom est retiré.
    Question::Group removed = {text::kDeleted, {}};
    for (const setup::Item& item : setup::InstallRemoves()) removed.items.push_back({NameOf(item.kind), item.path});
    if (!removed.items.empty()) question.groups.push_back(removed);
    question.groups.push_back({text::kKept, {{text::kItemCurrent, setup::ProgramPath()}}});
    question.accept = update ? text::kUpdateAction : text::kInstallAction;
    question.cancel = text::kCancel;
    question.footer = text::kNothingElse;
    question.onCancel = [this] { BackToSettings(); };
    question.onAccept = [this] {
        if (unsaved_) Save();
        if (setup::Install() && setup::StartInstalled()) {  // la copie installée prend le relais
            window_.Close();
            return;
        }
        BackToSettings();
        settingsView_.Say(setup::Find().path.empty() ? text::kInstallFailed : text::kInstalledNote);
    };
    confirm_.Ask(std::move(question));
    navigation_.Go(Page::Confirm);
}

void App::AskRemoval(setup::Scope scope) {
    if (unsaved_) Save();
    const bool reset = scope == setup::Scope::Reset;
    Question question;
    question.title = reset ? text::kAskReset : text::kAskUninstall;
    Question::Group deleted = {text::kDeleted, {}}, kept = {text::kKept, {}};
    for (const setup::Item& item : setup::Inventory())
        (setup::Removes(scope, item) ? deleted : kept).items.push_back({NameOf(item.kind), item.path});
    if (deleted.items.empty()) deleted.items.push_back({text::kItemNoData, {}});
    question.groups = {deleted};
    if (!kept.items.empty()) question.groups.push_back(kept);
    question.accept = reset ? text::kResetAction : text::kUninstallAction;
    question.cancel = text::kCancel;
    question.footer = text::kNothingElse;
    question.onCancel = [this] { BackToSettings(); };
    question.onAccept = [this, scope] { RemoveNow(scope); };
    confirm_.Ask(std::move(question));
    navigation_.Go(Page::Confirm);
}

void App::RemoveNow(setup::Scope scope) {
    // Plus rien ne doit être écrit pendant la suppression, ni après.
    KillTimer(window_.Handle(), kSaveTimer);
    unsaved_ = false;
    input_.SetPaused(InputThread::kRemoving, true);
    storage::Freeze(true);

    const bool reset = scope == setup::Scope::Reset;
    Question::Group removed = {text::kRemoved, {}}, later = {text::kRemovedAtExit, {}}, kept = {text::kKept, {}},
                    stuck = {text::kNotRemoved, {}};
    for (const setup::Outcome& outcome : setup::Remove(scope)) {
        Question::Item line = {NameOf(outcome.item.kind), outcome.item.path};
        switch (outcome.fate) {
            case setup::Fate::Gone: removed.items.push_back(line); break;
            case setup::Fate::AtExit:
                later.items.push_back(line);
                erase_ = true;
                break;
            case setup::Fate::Shared: line.name = text::kItemFolderShared; [[fallthrough]];
            case setup::Fate::Kept: kept.items.push_back(line); break;
            case setup::Fate::Stuck: stuck.items.push_back(line); break;
        }
    }

    Question report;
    const bool clean = stuck.items.empty();
    report.title = !clean ? text::kPartly : reset ? text::kWiped : text::kUninstalled;
    report.note = !clean ? text::kPartlyNote : reset ? text::kWipedNote : text::kVerified;
    if (clean && reset) report.footer = text::kVerified;
    for (Question::Group* group : {&stuck, &removed, &later, &kept})
        if (!group->items.empty()) report.groups.push_back(std::move(*group));
    report.accept = reset ? text::kContinue : text::kFinish;
    report.onAccept = [this, reset] {
        if (reset) StartOver();
        else window_.Close();
    };
    confirm_.Ask(std::move(report));
    window_.Focus(nullptr);
    window_.Invalidate();
}

// Après une remise à zéro, l'application se comporte comme à son tout premier lancement. Rien n'est
// enregistré tant que l'utilisateur ne change pas un réglage.
void App::StartOver() {
    settings_ = Settings{};
    refused_ = false;
    ready_ = false;
    input_.SetReady(false);
    input_.SetPaused(InputThread::kRemoving, false);
    storage::Freeze(false);
    Apply(true);
    settingsView_.Open(Section::Profiles, false);
    navigation_.Go(Page::Notice);
}

DiagnosticsPage::Findings App::CheckFiles() {
    if (unsaved_) Save();
    DiagnosticsPage::Findings findings;
    const std::string recorded = setup::RunningInstalled() ? setup::Find().hash : std::string();
    findings.program = integrity::Check(setup::ProgramPath(), recorded);
    const std::string saved = storage::ReadSettings();
    findings.saved = !saved.empty();
    Settings::Parse(saved, &findings.ignored);
    return findings;
}

// Fermeture de la fenêtre ou de la session : plus aucune touche simulée, réglages enregistrés.
void App::Shutdown() {
    if (closing_) return;
    closing_ = true;
    EndCapture();
    input_.SetTest(false);
    input_.SetReady(false);
    tray_.Keep(false);
    if (unsaved_) Save();
}
