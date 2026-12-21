// The launcher's window: fills the screens from the ScreenModel and moves the focus (DESIGN.md 4.5's navigation):
// (round L1d: the link screen, mockup 05, and Settings > Updates' Download access row; round L1b: Home's Track Packs
// panel, Settings > Discs and Track Packs, the first start's offer, disc images dropped on the window)
// the stick or D-pad and the arrows move it by rows of buttons, south / Enter selects, east / Esc goes back, the
// shoulders / Q and E change tabs, north / S opens Settings; the mouse hovers and clicks. Pad presses arrive from
// PadInput only while the window is active.
using Avalonia;
using Avalonia.Controls;
using Avalonia.Input;
using Avalonia.Interactivity;
using Avalonia.Media;
using Avalonia.Media.Imaging;
using Avalonia.Platform.Storage;
using SSX3Plus.Core;
using SSX3Plus.Launcher.Controls;
using SSX3Plus.Launcher.Pad;

namespace SSX3Plus.Launcher;

/// <summary>The screens a window shows.</summary>
public enum Screen { Home, Settings, AlreadyOpen, Link }

/// <summary>Settings' tabs, in order.</summary>
public static class SettingsTab
{
    public const int General = 0, Updates = 1, Discs = 2, Packs = 3, About = 4, Count = 5;
}

public partial class MainWindow : Window
{
    const string LicencesText = "Avalonia, SkiaSharp, HarfBuzzSharp and .NET (MIT); ANGLE (BSD); SDL 3 (zlib); the "
                                + "fonts Audiowide and Saira (SIL OFL 1.1). The texts are in launcher\\licenses.";
    const string SourceText = "The launcher is in the project's public repository (launcher/); the game's "
                              + "SOURCE_OFFER.txt names it.";
    const string SettingsNoteText = "The launcher changes none of the game's settings: graphics, controls and the "
                                    + "console stay in the game's Options. It never downloads game data: the game "
                                    + "reads your own disc.";
    const string LinkIntroText = "The launcher downloads updates for testers. Link it once to your account on the "
                                 + "website: it can only download SSX3+ releases. It can't sign in, play or change "
                                 + "anything as you.";
    const string LinkNoteText = "Without a link, Play still works and the game stays as it is. Install from a file "
                                + "takes the zip from the website's Get page.";
    const string DiscsNoteText = "Choose a disc image, or drop it on this window. The launcher reads only your own "
                                 + "discs and never downloads game data; disc.ini (Settings and saves) keeps the "
                                 + "paths.";
    const string PacksNoteText = "Conversions run while SSX 3 is closed, each pack locked while the launcher writes "
                                 + "it. In the game, the Track Packs menu picks the courses.";
    const string OfferBodyText = "SSX3+ can add 20 courses from SSX Tricky and SSX (2000) to SSX 3, converted on "
                                 + "this PC from your own discs. The launcher looked beside your SSX 3 disc image:";
    const string OfferNoteText = "About 600 MB and a few minutes. Play works meanwhile: the rest converts next time. "
                                 + "Settings > Track Packs adds or removes them later.";
    const string AlreadyText = "Another launcher of this install is running, in another Windows session or as another "
                               + "user. One launcher at a time keeps the game's files safe: close that one, then start "
                               + "this one again.";

    readonly ScreenModel _m;
    readonly ILauncherActions _a;
    int _tab;                                       // Settings: SettingsTab

    /// <summary>The XAML loader's constructor: sample data, no actions.</summary>
    public MainWindow() : this(new ScreenModel(), new NoActions()) { }

    public MainWindow(ScreenModel model, ILauncherActions actions)
    {
        _m = model;
        _a = actions;
        InitializeComponent();
        AboutLicences.Text = LicencesText;
        AboutSource.Text = SourceText;
        SettingsNote.Text = SettingsNoteText;
        AlreadyBody.Text = AlreadyText;
        LinkIntro.Text = LinkIntroText;
        LinkNote.Text = LinkNoteText;
        PlayButton.Click += (_, _) => _a.Play();
        SettingsButton.Click += (_, _) => ShowScreen(Screen.Settings);
        LogsButton.Click += (_, _) => _a.OpenFolder(_m.LogsDir);
        QuitButton.Click += (_, _) => _a.Quit();
        AlreadyQuit.Click += (_, _) => _a.Quit();
        RowCheck.Click += (_, _) => ChangeChoice(RowCheck, +1);
        RowWhile.Click += (_, _) => ChangeChoice(RowWhile, +1);
        RowLogs.Click += (_, _) => _a.OpenFolder(_m.LogsDir);
        RowCrash.Click += (_, _) => _a.OpenFolder(_m.CrashDir);
        RowAboutInstall.Click += (_, _) => _a.OpenFolder(_m.InstallDir);
        RowAboutData.Click += (_, _) => _a.OpenFolder(_m.RoamingDir);
        UpdateButton.Click += (_, _) => {
            if (_m.Update.Action == UpdateAction.Link)
                ShowLink();
            else
                _a.Update(_m.Update.Action);
        };
        LinkPrimary.Click += (_, _) => LinkPrimaryClick();
        LinkFile.Click += (_, _) => {
            LeaveLink();
            _a.InstallFromFile();
        };
        LinkLater.Click += (_, _) => LeaveLink();
        RowLink.Click += (_, _) => {
            if (_m.LinkedPc.Length > 0) {
                _m.Notice = Notice.ConfirmUnlink(_m.LinkedPc);
                Refresh();
                FocusFirst();
            } else if (_m.CanLink) {
                ShowLink();
            }
        };
        RowCheckNow.Click += (_, _) => _a.Update(UpdateAction.CheckNow);
        SignInButton.Click += (_, _) => {           // round AV3
            switch (_m.SignIn.State) {
            case SignInState.SignedIn:
                _m.Notice = Notice.ConfirmSignOut();
                Refresh();
                FocusFirst();
                break;
            case SignInState.Code: _a.OpenSignInPage(); break;
            case SignInState.SignedOut: _a.StartSignIn(); break;
            }
        };
        SignInCancel.Click += (_, _) => _a.CancelSignIn();
        RowVerify.Click += (_, _) => {
            if (_m.Update.Stage == UpdateStage.Problems && _m.Update.Action == UpdateAction.Repair)
                _a.Update(UpdateAction.Repair);
            else
                _a.VerifyFiles();
        };
        RowFile.Click += (_, _) => _a.InstallFromFile();
        // round L1b
        PacksButton.Click += (_, _) => {
            if (_m.Packs.Job == PackJobKind.Converting)
                _a.FinishNextTime();
            else
                ShowScreen(Screen.Settings, tab: SettingsTab.Packs);
        };
        RowDiscIso.Click += (_, _) => _a.ChooseDisc("iso");
        RowDiscTricky.Click += (_, _) => _a.ChooseDisc(PackDef.Tricky.Id);
        RowDiscOg.Click += (_, _) => _a.ChooseDisc(PackDef.Og.Id);
        RowDiscSearch.Click += (_, _) => _a.SearchDiscs();
        RowPackTricky.Click += (_, _) => PackRowClick(PackDef.Tricky);
        RowPackOg.Click += (_, _) => PackRowClick(PackDef.Og);
        RemoveTricky.Click += (_, _) => AskRemove(PackDef.Tricky);
        RemoveOg.Click += (_, _) => AskRemove(PackDef.Og);
        RowPictures.Click += (_, _) => {
            if (!_m.Packs.Busy)
                _a.MakePictures();
        };
        RowPacksFolder.Click += (_, _) => _a.OpenFolder(_m.PacksDir);
        OfferConvert.Click += (_, _) => _a.FirstRunAnswer(true);
        OfferLater.Click += (_, _) => _a.FirstRunAnswer(false);
        OfferChoose.Click += (_, _) => {
            _a.FirstRunAnswer(false);
            ShowScreen(Screen.Settings, tab: SettingsTab.Discs);
        };
        DragDrop.SetAllowDrop(this, true);
        AddHandler(DragDrop.DragEnterEvent, OnDrag);
        AddHandler(DragDrop.DragOverEvent, OnDrag);
        AddHandler(DragDrop.DragLeaveEvent, (_, _) => DropHint.IsVisible = false);
        AddHandler(DragDrop.DropEvent, OnDrop);
        AddHandler(KeyDownEvent, OnKey, RoutingStrategies.Tunnel);
        CurrentScreen = model.AlreadyOpen ? Screen.AlreadyOpen : Screen.Home;
        Refresh();
    }

    /// <summary>The screen shown (under the notice layer, if any).</summary>
    public Screen CurrentScreen { get; private set; }

    /// <summary>The focused control's name (the tests' focus paths).</summary>
    public string FocusedName => (FocusManager?.GetFocusedElement() as Control)?.Name ?? "(none)";

    /// <summary>Shows <paramref name="s"/> and focuses its first row.</summary>
    public void ShowScreen(Screen s, bool about = false, bool updates = false, int tab = -1)
    {
        CurrentScreen = s;
        _tab = tab >= 0 ? tab : about ? SettingsTab.About : updates ? SettingsTab.Updates : SettingsTab.General;
        Refresh();
        FocusFirst();
    }

    /// <summary>The link screen, and a new link unless one runs (round L1d).</summary>
    public void ShowLink()
    {
        ShowScreen(Screen.Link);
        if (!_m.Link.Running)
            _a.StartLink();
        Refresh();
    }

    void LeaveLink()
    {
        _a.LeaveLink();
        ShowScreen(Screen.Home);
    }

    void LinkPrimaryClick()
    {
        switch (_m.Link.State) {
        case LinkState.Code: _a.OpenLinkPage(); break;
        case LinkState.Starting: break;
        case LinkState.Linked: LeaveLink(); break;
        default: _a.StartLink(); break;
        }
    }

    /// <summary>Sets every text from the model.</summary>
    public void Refresh()
    {
        var inst = _m.Installed;
        bool ready = inst.Status == InstallStatus.Ready;
        HomeScreen.IsVisible = CurrentScreen == Screen.Home;
        SettingsScreen.IsVisible = CurrentScreen == Screen.Settings;
        AlreadyScreen.IsVisible = CurrentScreen == Screen.AlreadyOpen;
        LinkScreen.IsVisible = CurrentScreen == Screen.Link;

        // the top bar and the footer
        var (dot, _) = OnlineLook(_m.Online.State);
        ChipDot.Fill = dot;
        ChipText.Text = _m.Online.Chip;
        bool missing = inst.Status == InstallStatus.GameMissing;       // round AV3: quarantined, most likely
        VersionChip.Text = ready ? inst.Label : missing ? "ssx3.exe missing" : "Not installed";
        FooterVersion.Text = $"SSX3+ Launcher {_m.LauncherVersion}";

        // Home: PLAY and the version's state
        var pk = _m.Packs;
        bool converting = pk.Job == PackJobKind.Converting;
        PlayButton.IsEnabled = !_m.GameRunning && !_m.Update.Busy;
        PlayText.Text = _m.GameRunning ? "RUNNING" : converting ? "PLAY NOW" : "PLAY";
        StateTick.IsVisible = ready;
        StateBang.IsVisible = !ready;
        StateDot.Fill = !ready ? Brush("Bad") : _m.GameRunning ? Brush("Warn") : Brush("Lime");
        StateLabel.Text = ready ? inst.Label : missing ? "ssx3.exe is missing" : "SSX 3 isn't installed here";
        StateWord.Text = !ready ? "" : _m.GameRunning ? "Running" : "Ready";
        StateWord.Foreground = _m.GameRunning ? Brush("Warn") : Brush("Lime");
        StateDetail.Text = missing ? Notice.RestoreText : !ready ? inst.Problem
            : _m.GameRunning ? "SSX 3 is running. The launcher comes back when it closes."
            : converting ? "Play now stops the conversion: the courses done stay, the rest converts next time."
            : pk.Job == PackJobKind.Pictures ? "Play stops the course pictures: the game makes the rest later."
            : "";
        StateDetail.IsVisible = StateDetail.Text.Length > 0;

        // Home: the online status and this install
        var (odot, head) = OnlineLook(_m.Online.State);
        OnlineDot.Fill = odot;
        OnlineHead.Text = head;
        OnlineMessage.Text = OnlineText(_m.Online);
        OnlineMessage.IsVisible = OnlineMessage.Text.Length > 0;
        RefreshSignIn();
        InfoGame.Text = ready ? inst.Label : "-";
        InfoBuild.Text = inst.State?.Game ?? "-";
        InfoLauncher.Text = _m.LauncherVersion;
        InfoFolder.Text = _m.InstallDir;

        RefreshPacks();

        // Home: the update area (round L1c2)
        var u = _m.Update;
        UpdatesHead.Text = u.Head;
        UpdatesHead.Foreground = u.Stage switch {
            UpdateStage.Failed or UpdateStage.Problems => Brush("Bad"),
            UpdateStage.UpToDate or UpdateStage.Repaired => Brush("Lime"),
            UpdateStage.Available or UpdateStage.Waiting => Brush("Warn"),
            _ => Brush("Soft") };
        UpdatesText.Text = u.Body;
        UpdatesText.IsVisible = u.Body.Length > 0;
        UpdatesBar.IsVisible = u.Progress is not null;
        UpdatesFill.Width = 520 * Math.Clamp(u.Progress ?? 0, 0, 1);
        UpdateButton.IsVisible = u.Action != UpdateAction.None;
        UpdateButton.Content = u.ActionText;
        UpdateButton.IsEnabled = !_m.GameRunning || u.Action is UpdateAction.CheckNow;

        // Settings
        foreach (var (t, box, i) in new[] { (TabGeneral, TabGeneralBox, SettingsTab.General),
                                            (TabUpdates, TabUpdatesBox, SettingsTab.Updates),
                                            (TabDiscs, TabDiscsBox, SettingsTab.Discs),
                                            (TabPacks, TabPacksBox, SettingsTab.Packs),
                                            (TabAbout, TabAboutBox, SettingsTab.About) }) {
            t.Classes.Set("on", _tab == i);
            box.BorderBrush = _tab == i ? Brush("Orange") : Brushes.Transparent;
        }
        GeneralRows.IsVisible = _tab == SettingsTab.General;
        UpdatesRows.IsVisible = _tab == SettingsTab.Updates;
        DiscsRows.IsVisible = _tab == SettingsTab.Discs;
        PacksRows.IsVisible = _tab == SettingsTab.Packs;
        AboutRows.IsVisible = _tab == SettingsTab.About;
        bool packsTab = _tab is SettingsTab.Discs or SettingsTab.Packs;
        SettingsNote.Text = packsTab && pk.Message.Length > 0 ? pk.Message
            : _tab == SettingsTab.Discs ? DiscsNoteText : _tab == SettingsTab.Packs ? PacksNoteText : SettingsNoteText;
        SettingsNote.Foreground = packsTab && pk.Message.Length > 0 ? pk.MessageBad ? Brush("Bad") : Brush("Lime")
                                                                    : Brush("Muted");
        SourceValue.Text = _m.UpdateSource;
        CheckNowValue.Text = u.Stage is UpdateStage.Checking ? "Checking..." : _m.Settings.CheckUpdates
            ? "When the launcher opens" : "Only when I ask";
        VerifyValue.Text = (ready ? inst.Label + "  " : "") + _m.FilesState;
        VerifyChoice.Text = u.Stage == UpdateStage.Problems && u.Action == UpdateAction.Repair ? "Repair"
                                                                                               : "Verify files";
        CheckValue.Text = _m.Settings.CheckUpdates ? "When the launcher opens" : "Only when I ask";
        CheckChoice.Text = _m.Settings.CheckUpdates ? "< On >" : "< Off >";
        WhileValue.Text = _m.Settings.WhilePlaying == WhilePlaying.Tray
            ? "Hide the launcher to the notification area" : "Minimize the launcher";
        WhileChoice.Text = _m.Settings.WhilePlaying == WhilePlaying.Tray ? "< Hide >" : "< Minimize >";
        LogsValue.Text = _m.LogsDir;
        CrashValue.Text = _m.CrashDir;
        AboutLauncher.Text = $"Version {_m.LauncherVersion}";
        AboutGame.Text = ready ? $"{inst.Label}: build {inst.State!.Game}, converter {inst.Release!.Converter[..16]}"
                               : "Not installed";
        AboutInstall.Text = _m.InstallDir;
        AboutData.Text = _m.RoamingDir;
        LinkValue.Text = _m.LinkedPc.Length > 0 ? $"This PC is linked to your account on the website ({_m.LinkedPc})"
            : !_m.CanLink ? "This build has no website address to link with (SSX3PLUS_ORIGIN)"
            : _m.LinkEnded ? "The website ended this PC's link: link it again to download updates"
            : "Not linked: updates download once this PC is linked to your account on the website";
        LinkChoice.Text = _m.LinkedPc.Length > 0 ? "Unlink this PC" : _m.CanLink ? "Link this PC" : "";
        RefreshLink();

        // The notice layer
        NoticeLayer.IsVisible = _m.Notice is not null;
        NoticeButtons.Children.Clear();
        if (_m.Notice is { } n) {
            NoticeTitle.Text = n.Title;
            NoticeBody.Text = n.Body;
            int i = 0;
            foreach (var b in n.Buttons) {
                var btn = new Button { Name = $"Notice{i++}", Content = b.Text,
                                       Theme = (Avalonia.Styling.ControlTheme)this.FindResource("HubButton")! };
                var action = b.Action;
                btn.Click += (_, _) => NoticeClick(action);
                NoticeButtons.Children.Add(btn);
            }
        }
        Prompts.ItemsSource = PromptsNow();
    }

    // Round L1b: Home's Track Packs panel, Settings > Discs and Track Packs, the first start's offer
    void RefreshPacks()
    {
        var pk = _m.Packs;
        bool home = CurrentScreen == Screen.Home;
        PacksPanel.IsVisible = pk.Available;
        bool job = pk.Job is PackJobKind.Converting or PackJobKind.Pictures or PackJobKind.Searching;
        PacksJob.IsVisible = job;
        PacksLines.IsVisible = !job;
        PacksJobHead.Text = pk.JobHead;
        PacksJobBody.Text = pk.JobBody;
        PacksBar.IsVisible = pk.Progress is not null;
        PacksFill.Width = 564 * Math.Clamp(pk.Progress ?? 0, 0, 1);
        foreach (var (def, dot, line) in new[] { (PackDef.Tricky, PackDotTricky, PackLineTricky),
                                                 (PackDef.Og, PackDotOg, PackLineOg) }) {
            var r = pk.Row(def);
            (dot.Fill, line.Text) = r is null ? (Brush("Muted"), def.Name)
                : r.Job == PackJob.Converting ? (Brush("Orange"), $"{def.Name}: converting")
                : r.Job == PackJob.Waiting ? (Brush("Orange"), $"{def.Name}: waiting")
                : r.State switch {
                    PackState.Ready => (Brush("Lime"), $"{def.Name}: {r.Have} courses ready"),
                    PackState.Partial => (Brush("Warn"), $"{def.Name}: {r.Have} of {def.Courses} courses"),
                    PackState.NeedsUpdate => (Brush("Warn"), $"{def.Name}: needs updating"),
                    _ => (Brush("Muted"), $"{def.Name}: not added"),
                };
        }
        PacksNote.Text = pk.Message.Length > 0 && !job ? pk.Message
            : !job && pk.Packs.All(r => r.State == PackState.NotAdded)
                ? "20 courses from your own SSX Tricky and SSX (2000) discs." : "";
        PacksNote.Foreground = pk.Message.Length > 0 && !job ? pk.MessageBad ? Brush("Bad") : Brush("Soft")
                                                             : Brush("Muted");
        PacksNote.IsVisible = PacksNote.Text.Length > 0;
        PacksButton.Content = pk.Job == PackJobKind.Converting ? "Finish next time" : "Manage";
        PacksButton.IsVisible = pk.Available;

        // Settings > Discs
        var d = _m.Discs;
        DiscIsoValue.Text = d.Iso.Length > 0 ? d.Iso : "Not set: SSX 3 asks for it at its next start";
        foreach (var (def, value) in new[] { (PackDef.Tricky, DiscTrickyValue), (PackDef.Og, DiscOgValue) }) {
            var f = d.Of(def);
            value.Text = f?.Path is { } path ? path + (f.From == DiscFrom.FoundBeside ? "  (found beside SSX 3's)" : "")
                : d.Searching ? "Looking..."
                : f?.Gone == true ? "Not where it was: choose it again, or drop it on this window"
                : "Not found beside SSX 3's disc image: choose it, or drop it on this window";
        }
        DiscSearchValue.Text = "Beside your SSX 3 disc image and in its folders, by each disc's serial number";
        DiscSearchChoice.Text = d.Searching ? "Looking..." : "Search now";

        // Settings > Track Packs
        foreach (var (def, value, choice, remove) in new[] {
                     (PackDef.Tricky, PackTrickyValue, PackTrickyChoice, RemoveTricky),
                     (PackDef.Og, PackOgValue, PackOgChoice, RemoveOg) }) {
            var r = pk.Row(def);
            bool disc = d.Of(def)?.Path is not null;
            value.Text = r is null ? ""
                : r.Held ? "In use by SSX 3: close it to change this pack"
                : r.Job == PackJob.Converting ? pk.JobBody.Split(':')[0] is var at && at.Length < 40
                                                  ? $"Converting: {at}" : "Converting"
                : r.Job == PackJob.Waiting ? "Waiting for the conversion before it"
                : r.State switch {
                    PackState.Ready => $"{r.Have} courses ready ({r.Megabytes} MB)",
                    PackState.Partial => $"{r.Have} of {def.Courses} courses: Add the rest converts the others",
                    PackState.NeedsUpdate => $"Needs updating: this version converts it again ({r.Have} courses now)",
                    _ => disc ? $"Not added: about {def.ApproxMb} MB, {def.ApproxMinutes} minutes from your disc"
                              : "Not added: choose its disc image in Discs first",
                };
            choice.Text = r is null ? "" : r.Job == PackJob.Converting ? "Finish next time"
                : r.Job == PackJob.Waiting ? ""
                : r.State switch {
                    PackState.NotAdded => "Add", PackState.Partial => "Add the rest",
                    PackState.NeedsUpdate => "Update", _ => "" };
            remove.IsVisible = r is { Have: > 0, Job: PackJob.None };
        }
        PicturesValue.Text = pk.Job == PackJobKind.Pictures ? pk.JobBody
            : pk.Pictures.Length > 0 ? pk.Pictures
            : "SSX 3 draws one per course from your disc after each conversion, for its Track Packs menu";
        PicturesChoice.Text = pk.Job == PackJobKind.Pictures ? "Making..." : pk.Busy ? "" : "Make now";
        PacksFolderValue.Text = _m.PacksDir;

        // the first start's offer
        bool offer = _m.FirstRun && _m.Notice is null && home;
        OfferLayer.IsVisible = offer;
        OfferBody.Text = OfferBodyText;
        OfferNote.Text = OfferNoteText;
        bool any = false;
        foreach (var (def, dot, text) in new[] { (PackDef.Tricky, OfferDotTricky, OfferTricky),
                                                 (PackDef.Og, OfferDotOg, OfferOg) }) {
            var f = d.Of(def);
            any |= f?.Path is not null;
            (dot.Fill, text.Text) = f?.Path is { } path
                ? (Brush("Lime"), $"{def.Name}: found ({path[(path.LastIndexOfAny(['\\', '/']) + 1)..]}), "
                                    + $"{def.Courses} courses")
                : d.Searching ? (Brush("Muted"), $"{def.Name}: looking...")
                : (Brush("Muted"), $"{def.Name}: not found (Choose discs... picks it)");
        }
        OfferConvert.IsEnabled = any && !d.Searching;
    }

    void PackRowClick(PackDef p)
    {
        var r = _m.Packs.Row(p);
        if (r is null || r.Held)
            return;
        if (r.Job == PackJob.Converting)
            _a.FinishNextTime();
        else if (r.Job == PackJob.None && r.State != PackState.Ready) {
            if (_m.Discs.Of(p)?.Path is null)
                ShowScreen(Screen.Settings, tab: SettingsTab.Discs);
            else
                _a.PackAction(p, PackDo.Convert);
        }
    }

    void AskRemove(PackDef p)
    {
        _m.Notice = Notice.ConfirmRemove(p);
        Refresh();
        FocusFirst();
    }

    void OnDrag(object? sender, DragEventArgs e)
    {
        bool files = e.DataTransfer.TryGetFiles() is { Length: 1 };
        e.DragEffects = files && !_m.GameRunning ? DragDropEffects.Copy : DragDropEffects.None;
        DropHint.IsVisible = files && !_m.GameRunning;
    }

    void OnDrop(object? sender, DragEventArgs e)
    {
        DropHint.IsVisible = false;
        if (e.DataTransfer.TryGetFiles() is [var item] && item.TryGetLocalPath() is { } path)
            _a.DropDisc(path);
    }

    // The link screen's texts by state (mockup 05)
    void RefreshLink()
    {
        var l = _m.Link;
        bool code = l.State is LinkState.Code or LinkState.Starting or LinkState.Idle;
        LinkSteps.IsVisible = code;
        LinkHead.IsVisible = LinkBody.IsVisible = !code;
        LinkCode.IsVisible = l.State == LinkState.Code;
        LinkCode.Text = l.UserCode;
        string minutes = l.Minutes == 1 ? "1 minute" : $"{l.Minutes} minutes";
        LinkStatus.Text = l.State switch {
            LinkState.Code => (l.Opened ? "Opened in your browser: press Link there. "
                                        : $"The code works for {minutes}. ") + "Waiting for the website..."
                              + (l.Detail.Length > 0 ? " " + l.Detail : ""),
            LinkState.Offline or LinkState.Failed => l.Detail,
            LinkState.Linked => "",
            _ when code => "Getting a code from the website...",
            _ => "",
        };
        LinkStatus.IsVisible = LinkStatus.Text.Length > 0;
        (LinkHead.Text, LinkBody.Text, LinkHead.Foreground) = l.State switch {
            LinkState.Linked => ("This PC is linked", $"Your account page on the website lists it as {l.Pc}. Updates "
                                 + "download with this link; Settings > Updates can unlink it.", Brush("Lime")),
            LinkState.Declined => ("The link was declined", "Someone pressed Decline on the website, so this PC isn't "
                                   + "linked. If that was a mistake, get a new code and press Link.", Brush("Bad")),
            LinkState.Expired => ("The code expired", "A code works for 10 minutes and links once. Get a new code to "
                                  + "try again.", Brush("Warn")),
            LinkState.Offline => ("Can't reach the website", "Check this PC's connection, then try again. Play works "
                                  + "without a link.", Brush("Bad")),
            LinkState.Unavailable => ("Linking isn't available right now", l.Detail, Brush("Warn")),
            LinkState.Failed => ("The link didn't work", "Try again; if it keeps failing, the launcher's log (Logs "
                                 + "folder) says why.", Brush("Bad")),
            _ => ("", "", Brush("Soft")),
        };
        LinkPrimaryText.Text = l.State switch {
            LinkState.Code => "OPEN THE WEBSITE",
            LinkState.Linked => "CONTINUE",
            LinkState.Declined or LinkState.Expired => "GET A NEW CODE",
            LinkState.Offline or LinkState.Unavailable or LinkState.Failed => "TRY AGAIN",
            _ => "GETTING A CODE...",
        };
        LinkFile.IsVisible = LinkLater.IsVisible = l.State != LinkState.Linked;
        LinkNote.IsVisible = l.State != LinkState.Linked;
    }

    /// <summary>Focuses the first row of what is on screen (the notice's first button, PLAY, a settings row).</summary>
    public void FocusFirst()
    {
        var rows = Rows();
        if (rows.Count > 0)
            rows[0][0].Focus(NavigationMethod.Directional);
    }

    /// <summary>One action, from a pad or the keyboard.</summary>
    public void Do(PadAction a)
    {
        switch (a) {
            case PadAction.Up: Move(-1, 0); break;
            case PadAction.Down: Move(+1, 0); break;
            case PadAction.Left:
            case PadAction.Right:
                int d = a == PadAction.Left ? -1 : +1;
                if (_m.Notice is null && CurrentScreen == Screen.Settings
                    && FocusManager?.GetFocusedElement() is Button b && (b == RowCheck || b == RowWhile))
                    ChangeChoice(b, d);
                else
                    Move(0, d);
                break;
            case PadAction.Select:
                if (FocusManager?.GetFocusedElement() is Button f && f.IsEffectivelyEnabled)
                    f.RaiseEvent(new RoutedEventArgs(Button.ClickEvent));
                else
                    FocusFirst();
                break;
            case PadAction.Back:
                if (_m.Notice is not null)
                    NoticeClick(NoticeAction.Dismiss);
                else if (OfferLayer.IsVisible)
                    _a.FirstRunAnswer(false);
                else if (CurrentScreen == Screen.Settings)
                    ShowScreen(Screen.Home);
                else if (CurrentScreen == Screen.Link)
                    LeaveLink();
                else
                    _a.Quit();
                break;
            case PadAction.Settings:
                if (_m.Notice is null && CurrentScreen == Screen.Home && !OfferLayer.IsVisible)
                    ShowScreen(Screen.Settings);
                break;
            case PadAction.TabLeft:
            case PadAction.TabRight:
                if (_m.Notice is null && CurrentScreen == Screen.Settings)
                    ShowScreen(Screen.Settings, tab: (_tab + (a == PadAction.TabRight ? 1 : SettingsTab.Count - 1))
                                                     % SettingsTab.Count);
                break;
        }
    }

    /// <summary>Renders the window to a PNG (the tests' screenshots).</summary>
    public void Shot(string path)
    {
        var size = new PixelSize((int)Bounds.Width, (int)Bounds.Height);
        using var rtb = new RenderTargetBitmap(size);
        rtb.Render(this);
        rtb.Save(path, PngBitmapEncoderOptions.Default);
    }

    void NoticeClick(NoticeAction action)
    {
        _m.Notice = null;
        Refresh();
        FocusFirst();
        switch (action) {
            case NoticeAction.OpenCrashFolder: _a.OpenFolder(_m.CrashDir); break;
            case NoticeAction.OpenLogs: _a.OpenFolder(_m.LogsDir); break;
            case NoticeAction.Play: _a.Play(); break;
            case NoticeAction.Repair: _a.Update(UpdateAction.Repair); break;
            case NoticeAction.Unlink: _a.Unlink(); break;
            case NoticeAction.DeleteOldGame: _a.DeleteOldGame(); break;
            case NoticeAction.RemoveTricky: _a.PackAction(PackDef.Tricky, PackDo.Remove); break;
            case NoticeAction.RemoveOg: _a.PackAction(PackDef.Og, PackDo.Remove); break;
            case NoticeAction.ChooseIso: _a.ChooseDisc("iso"); break;
            case NoticeAction.SignOut: _a.SignOut(); break;
        }
    }

    // Round AV3: Home's sign-in lines and buttons (UI text concise)
    void RefreshSignIn()
    {
        var s = _m.SignIn;
        AccountPanel.IsVisible = s.State != SignInState.Off;
        AccountLine.Text = s.State switch {
            SignInState.SignedIn => s.Name.Length > 0 ? $"Signed in as {s.Name}" : "Signed in",
            SignInState.Checking => "Signing in...",
            SignInState.Starting => "Getting a code...",
            SignInState.Code => s.Opened ? "Confirm this code in your browser:"
                                         : "Confirm this code on the sign-in page:",
            _ => "Not signed in",
        };
        AccountCode.Text = s.UserCode;
        AccountCode.IsVisible = s.State == SignInState.Code;
        AccountDetail.Text = s.Detail;
        AccountDetail.IsVisible = s.Detail.Length > 0;
        AccountDetail.Foreground = s.State == SignInState.SignedOut ? Brush("Bad") : Brush("Muted");
        SignInButton.Content = s.State switch {
            SignInState.SignedIn => "Sign out",
            SignInState.Code => "Open page",
            _ => "Sign in with Discord",
        };
        SignInButton.IsVisible = s.State is SignInState.SignedIn or SignInState.SignedOut or SignInState.Code;
        SignInButton.IsEnabled = !(_m.GameRunning && s.State == SignInState.SignedIn);
        SignInCancel.IsVisible = s.Running;
    }

    void ChangeChoice(Button row, int d)
    {
        var s = _m.Settings;
        if (row == RowCheck)
            s = s with { CheckUpdates = !s.CheckUpdates };
        else if (row == RowWhile)
            s = s with { WhilePlaying = s.WhilePlaying == WhilePlaying.Tray ? WhilePlaying.Minimize
                                                                            : WhilePlaying.Tray };
        _ = d;                                      // two values each: either direction flips
        _m.Settings = s;
        _a.SaveSettings(s);
        Refresh();
    }

    // The focusable rows of what is on screen, top to bottom; only enabled, visible buttons.
    List<Control[]> Rows()
    {
        IEnumerable<Control[]> rows;
        if (_m.Notice is not null)
            rows = [NoticeButtons.Children.OfType<Control>().ToArray()];
        else if (OfferLayer.IsVisible)
            rows = [[OfferConvert, OfferChoose, OfferLater]];
        else if (CurrentScreen == Screen.Home)
            rows = [[PlayButton], [UpdateButton], [PacksButton], [SettingsButton, LogsButton, QuitButton],
                    [SignInButton, SignInCancel]];
        else if (CurrentScreen == Screen.Settings && _tab == SettingsTab.Packs)
            rows = [[RowPackTricky, RemoveTricky], [RowPackOg, RemoveOg], [RowPictures], [RowPacksFolder]];
        else if (CurrentScreen == Screen.Link)
            rows = [[LinkPrimary], [LinkFile], [LinkLater]];
        else if (CurrentScreen == Screen.Settings)
            rows = (_tab switch { SettingsTab.About => AboutRows, SettingsTab.Updates => UpdatesRows,
                                  SettingsTab.Discs => DiscsRows, _ => GeneralRows }).Children.OfType<Button>()
                .Select(b => new Control[] { b });
        else
            rows = [[AlreadyQuit]];
        return rows.Select(r => r.Where(c => c.IsEffectivelyEnabled && c.IsVisible).ToArray())
                   .Where(r => r.Length > 0).ToList();
    }

    void Move(int dr, int dc)
    {
        var rows = Rows();
        if (rows.Count == 0)
            return;
        var focused = FocusManager?.GetFocusedElement() as Control;
        int r = rows.FindIndex(x => x.Contains(focused));
        if (r < 0) {
            rows[0][0].Focus(NavigationMethod.Directional);
            return;
        }
        int c = Array.IndexOf(rows[r], focused);
        int nr = Math.Clamp(r + dr, 0, rows.Count - 1);
        int nc = dr != 0 ? Math.Min(c, rows[nr].Length - 1) : Math.Clamp(c + dc, 0, rows[nr].Length - 1);
        rows[nr][nc].Focus(NavigationMethod.Directional);
    }

    void OnKey(object? sender, KeyEventArgs e)
    {
        PadAction? a = e.Key switch {
            Key.Up => PadAction.Up, Key.Down => PadAction.Down,
            Key.Left => PadAction.Left, Key.Right => PadAction.Right,
            Key.Enter or Key.Space => PadAction.Select, Key.Escape => PadAction.Back, Key.S => PadAction.Settings,
            Key.Q => PadAction.TabLeft, Key.E => PadAction.TabRight, _ => null };
        if (a is { } act) {
            Do(act);
            e.Handled = true;
        }
    }

    Prompt[] PromptsNow()
    {
        if (_m.Notice is not null)
            return [new("A", "Enter", "Select"), new("B", "Esc", "Back")];
        if (OfferLayer.IsVisible)
            return [new("A", "Enter", "Select"), new("B", "Esc", "Later")];
        return CurrentScreen switch {
            Screen.Home => [new("A", "Enter", _m.GameRunning ? "Select"
                                              : _m.Packs.Job == PackJobKind.Converting ? "Play now" : "Play"),
                            new("Y", "S", "Settings"),
                            new("B", "Esc", "Quit")],
            Screen.Settings => [new("A", "Enter", "Select"), new("LB RB", "Q E", "Tabs"), new("B", "Esc", "Back")],
            Screen.Link => [new("A", "Enter", "Select"),
                            new("B", "Esc", _m.Link.State == LinkState.Linked ? "Continue" : "Later")],
            _ => [new("A", "Enter", "Quit")],
        };
    }

    IBrush Brush(string key) => (IBrush)this.FindResource(key)!;

    (IBrush Dot, string Head) OnlineLook(OnlineState s) => s switch {
        OnlineState.Open => (Brush("Lime"), "Open"),
        OnlineState.Maintenance => (Brush("Warn"), "Maintenance"),
        OnlineState.UpdateNeeded => (Brush("Warn"), "Update needed by the server"),
        OnlineState.Unreachable => (Brush("Bad"), "Can't reach SSX 3 Online"),
        OnlineState.Checking => (Brush("Muted"), "Checking"),
        _ => (Brush("Muted"), "Not set up"),
    };

    static string OnlineText(OnlineStatus o) => o.State switch {
        OnlineState.Open => $"{Count(o.Riders, "rider")} online, {Count(o.Races, "event")} running."
                            + (o.Message.Length > 0 ? " " + o.Message : ""),
        OnlineState.Maintenance => o.Message.Length > 0 ? o.Message : "Online play is paused for maintenance.",
        OnlineState.UpdateNeeded => "SSX 3 Online accepts a newer version of SSX 3. Get it from the website.",
        OnlineState.Unreachable => "Check your connection." + (o.Message.Length > 0 ? $" ({o.Message})" : ""),
        OnlineState.Checking => "",
        _ => "This build has no online address (SSX3PLUS_ORIGIN, development builds).",
    };

    static string Count(int n, string word) => n == 1 ? $"1 {word}" : $"{n} {word}s";

    sealed class NoActions : ILauncherActions
    {
        public void Play() { }
        public void Quit() { }
        public void OpenFolder(string path) { }
        public void SaveSettings(LauncherSettings settings) { }
        public void Update(UpdateAction action) { }
        public void VerifyFiles() { }
        public void InstallFromFile() { }
        public void StartLink() { }
        public void OpenLinkPage() { }
        public void LeaveLink() { }
        public void Unlink() { }
        public void DeleteOldGame() { }
        public void PackAction(PackDef pack, PackDo what) { }
        public void FinishNextTime() { }
        public void ChooseDisc(string key) { }
        public void DropDisc(string path) { }
        public void SearchDiscs() { }
        public void FirstRunAnswer(bool now) { }
        public void MakePictures() { }
        public void StartSignIn() { }
        public void OpenSignInPage() { }
        public void CancelSignIn() { }
        public void SignOut() { }
    }
}
