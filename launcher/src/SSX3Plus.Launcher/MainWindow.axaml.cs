// The launcher's window: fills the screens from the ScreenModel and turns what the player does into actions
// (DESIGN.md 4.5). Round LC1: for the mouse first. Every action is a visible button; the keyboard works as in any
// Windows program (Tab, the arrows, Enter, Space, Esc, Ctrl+Tab between Settings' tabs); a controller is an extra: the
// stick or D-pad moves the focus to the nearest button that way, the bottom button selects, the right one goes back,
// the top one opens Settings, the shoulders change tabs. The focus frame shows only after the keyboard or a controller
// was used, the bottom bar with the controller's own buttons only after the controller was: the mouse hides both at
// once. Pad presses arrive from PadInput only while the window is active. The games (Home's Track Packs panel, Settings >
// Games, the first start's offer, dropped files): MainWindow.Games.cs.
using Avalonia;
using Avalonia.Controls;
using Avalonia.Controls.Primitives;
using Avalonia.Input;
using Avalonia.Interactivity;
using Avalonia.Media;
using Avalonia.Media.Imaging;
using Avalonia.VisualTree;
using SSX3Plus.Core;
using SSX3Plus.Launcher.Controls;
using SSX3Plus.Launcher.Pad;

namespace SSX3Plus.Launcher;

/// <summary>The screens a window shows.</summary>
public enum Screen { Home, Settings, AlreadyOpen, Link }

/// <summary>Settings' tabs, in order.</summary>
public static class SettingsTab
{
    public const int General = 0, Updates = 1, Games = 2, About = 3, Count = 4;
}

/// <summary>What the player used last: the focus frame needs the keyboard or a controller, the bottom bar a
/// controller.</summary>
public enum InputMode { Mouse, Keyboard, Pad }

public partial class MainWindow : Window
{
    const string LicencesText = "Avalonia, SkiaSharp, HarfBuzzSharp and .NET (MIT); ANGLE (BSD); SDL 3 (zlib); the "
                                + "fonts Audiowide and Saira (SIL OFL 1.1); the button pictures (CC0)";
    const string SourceText = "In the project's public repository (launcher\\); the game's SOURCE_OFFER.txt names it";
    const string LinkIntroText = "The launcher downloads updates for testers. Link it once to your account on the "
                                 + "website: it can only download SSX3+ releases. It can't sign in, play or change "
                                 + "anything as you.";
    const string LinkNoteText = "Without a link, Play still works and the game stays as it is. Install from a file "
                                + "takes the zip from the website's Get page.";
    const string AlreadyText = "Another launcher of this install is running, in another Windows session or as another "
                               + "user. Close that one, then start this one again.";

    readonly ScreenModel _m;
    readonly ILauncherActions _a;
    int _tab;                                       // Settings: SettingsTab
    Button[] _tabs = [];
    PadFamily _family;                              // the last pad used (Mode is Pad)
    PadFamily? _promptsSetting;
    Point? _mouse;                                  // where the mouse was last seen
    bool _signInShown;                              // the sign-in layer: while one runs, and its end until it is closed
    Notice? _noticeShown;
    Control? _layer;                                // the layer the focus was last moved into (null: the screen)
    Control? _focusBefore;                          // the screen's focus before a layer opened

    /// <summary>The XAML loader's constructor: sample data, no actions.</summary>
    public MainWindow() : this(new ScreenModel(), new NoActions()) { }

    public MainWindow(ScreenModel model, ILauncherActions actions)
    {
        _m = model;
        _a = actions;
        InitializeComponent();
        AboutLicences.Text = LicencesText;
        AboutSource.Text = SourceText;
        AlreadyBody.Text = AlreadyText;
        LinkIntro.Text = LinkIntroText;
        LinkNote.Text = LinkNoteText;
        _tabs = [TabGeneral, TabUpdates, TabGames, TabAbout];
        // the top bar
        SettingsButton.Click += (_, _) => {
            if (CurrentScreen == Screen.Link)
                _a.LeaveLink();
            ShowScreen(CurrentScreen == Screen.Settings ? Screen.Home : Screen.Settings);
        };
        AccountButton.Click += (_, _) => _a.StartSignIn(false);
        // Home
        PlayButton.Click += (_, _) => PressPlay();
        SignInButton.Click += (_, _) => _a.StartSignIn(false);
        SignOutButton.Click += (_, _) => Ask(Notice.ConfirmSignOut());
        RetryButton.Click += (_, _) => _a.RetryStatus();
        UpdateButton.Click += (_, _) => UpdateClick(_m.Update.Action);
        LogsButton.Click += (_, _) => _a.OpenFolder(_m.LogsDir);
        QuitButton.Click += (_, _) => _a.Quit();
        AlreadyQuit.Click += (_, _) => _a.Quit();
        // the sign-in layer
        SignInPage.Click += (_, _) => _a.OpenSignInPage();
        SignInAgain.Click += (_, _) => _a.StartSignIn(_m.SignInThenPlay);
        SignInOffline.Click += (_, _) => {
            CloseSignIn();
            _a.Play();
        };
        SignInCancel.Click += (_, _) => CloseSignIn();
        NoticeClose.Click += (_, _) => NoticeClick(NoticeAction.Dismiss);
        // Settings
        BackButton.Click += (_, _) => ShowScreen(Screen.Home);
        for (int i = 0; i < _tabs.Length; i++) {
            int t = i;
            _tabs[i].Click += (_, _) => ShowTab(t);
        }
        CheckSwitch.Click += (_, _) => Save(_m.Settings with { CheckUpdates = CheckSwitch.IsChecked == true });
        AskSwitch.Click += (_, _) => Save(_m.Settings with { AskSignIn = AskSwitch.IsChecked == true });
        WhileTray.Click += (_, _) => Save(_m.Settings with { WhilePlaying = WhilePlaying.Tray });
        WhileMinimize.Click += (_, _) => Save(_m.Settings with { WhilePlaying = WhilePlaying.Minimize });
        LogsOpen.Click += (_, _) => _a.OpenFolder(_m.LogsDir);
        CrashOpen.Click += (_, _) => _a.OpenFolder(_m.CrashDir);
        InstallOpen.Click += (_, _) => _a.OpenFolder(_m.InstallDir);
        DataOpen.Click += (_, _) => _a.OpenFolder(_m.RoamingDir);
        LicencesOpen.Click += (_, _) => _a.OpenFolder(Path.Combine(_m.InstallDir, "launcher", "licenses"));
        CheckNowButton.Click += (_, _) => UpdateClick(UpdatesRowAction(_m.Update));
        VerifyButton.Click += (_, _) => {
            if (_m.Update.Stage == UpdateStage.Problems && _m.Update.Action == UpdateAction.Repair)
                _a.Update(UpdateAction.Repair);
            else
                _a.VerifyFiles();
        };
        LinkButton.Click += (_, _) => {
            if (_m.LinkedPc.Length > 0)
                Ask(Notice.ConfirmUnlink(_m.LinkedPc));
            else if (_m.CanLink)
                ShowLink();
        };
        FileButton.Click += (_, _) => _a.InstallFromFile();
        // Link this PC
        LinkBack.Click += (_, _) => LeaveLink();
        LinkPrimary.Click += (_, _) => LinkPrimaryClick();
        LinkFile.Click += (_, _) => {
            LeaveLink();
            _a.InstallFromFile();
        };
        LinkLater.Click += (_, _) => LeaveLink();
        WireGames();
        AddHandler(KeyDownEvent, OnKey, RoutingStrategies.Tunnel);
        AddHandler(PointerMovedEvent, OnMouseMoved, RoutingStrategies.Tunnel, true);
        AddHandler(PointerPressedEvent, (_, _) => SetMode(InputMode.Mouse), RoutingStrategies.Tunnel, true);
        AddHandler(PointerWheelChangedEvent, (_, _) => SetMode(InputMode.Mouse), RoutingStrategies.Tunnel, true);
        CurrentScreen = model.AlreadyOpen ? Screen.AlreadyOpen : Screen.Home;
        Refresh();
    }

    /// <summary>The screen shown (under the layers, if any).</summary>
    public Screen CurrentScreen { get; private set; }

    /// <summary>What the player used last.</summary>
    public InputMode Mode { get; private set; }

    /// <summary>The game's Button prompts setting when it names a controller (PadPrompts.OfSetting): its pictures
    /// instead of the pad's own.</summary>
    public PadFamily? PromptsSetting
    {
        get => _promptsSetting;
        set {
            _promptsSetting = value;
            RefreshPrompts();
        }
    }

    /// <summary>The focused control's name, a game's card before its buttons' (the tests' focus paths).</summary>
    public string FocusedName => FocusManager?.GetFocusedElement() is Control c ? NameOf(c) : "(none)";

    public static string NameOf(Control c) =>
        (c.FindAncestorOfType<GameCard>() is { } g ? g.Name + "." : "") + (c.Name ?? "(unnamed)");

    /// <summary>The bottom bar as text, "" when it is hidden (the tests).</summary>
    public string PromptsText => !PadBar.IsVisible ? ""
        : string.Join(", ", (Prompts.ItemsSource as IEnumerable<Prompt> ?? []).Select(p => $"{p.Button} {p.Text}"));

    /// <summary>Round LC1: the window no larger than the screen's free area (at 200 % a 1920 x 1080 screen has 960 x 540
    /// units, less the taskbar): the first size and the smallest one. Before the window shows.</summary>
    public void FitToScreen()
    {
        if ((Screens.Primary ?? Screens.All.FirstOrDefault()) is { Scaling: > 0 } s)
            FitTo(new Size(s.WorkingArea.Width / s.Scaling, s.WorkingArea.Height / s.Scaling));
    }

    public void FitTo(Size work)
    {
        const double titleBar = 34;
        double w = Math.Min(1280, work.Width * 0.95), h = Math.Min(720, (work.Height - titleBar) * 0.97);
        MinWidth = Math.Min(960, w);
        MinHeight = Math.Min(540, h);
        Width = w;
        Height = h;
    }

    // ---- the screens ---------------------------------------------------------------------------------------------

    /// <summary>Shows <paramref name="s"/> and focuses its first button.</summary>
    public void ShowScreen(Screen s, int tab = SettingsTab.General)
    {
        CurrentScreen = s;
        _tab = tab;
        SettingsScroll.Offset = default;
        Refresh();
        if (_layer is null)
            FocusFirst();
        else
            _focusBefore = null;
    }

    void ShowTab(int tab)
    {
        _tab = tab;
        SettingsScroll.Offset = default;
        Refresh();
        _tabs[tab].Focus(Method);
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

    void UpdateClick(UpdateAction a)
    {
        if (a == UpdateAction.Link)
            ShowLink();
        else
            _a.Update(a);
    }

    // Settings > Updates' first row: what the update found needs (as Home's panel), else Check now
    static UpdateAction UpdatesRowAction(UpdateView u) =>
        u.Action is UpdateAction.Install or UpdateAction.Retry or UpdateAction.Link ? u.Action : UpdateAction.CheckNow;

    void Ask(Notice n)
    {
        _m.Notice = n;
        Refresh();
    }

    void Save(LauncherSettings s)
    {
        _m.Settings = s;
        _a.SaveSettings(s);
        Refresh();
    }

    // Round LC1: Play signed out asks once to sign in first, when signing in would help (ScreenModel.SignInHelps) and
    // the game can start; otherwise it plays.
    void PressPlay()
    {
        if (_m.SignInHelps && _m.Settings.AskSignIn && !_m.SignIn.Running && !_m.GameRunning
            && _m.Installed.Status == InstallStatus.Ready)
            Ask(Notice.NotSignedIn(_m.SignIn.Detail));
        else
            _a.Play();
    }

    void CloseSignIn()
    {
        bool running = _m.SignIn.Running;
        _signInShown = false;
        if (running)
            _a.CancelSignIn();                      // (the layer goes once the session says it ended)
        Refresh();
    }

    void NoticeClick(NoticeAction action)
    {
        bool tick = NoticeTick.IsVisible && NoticeTick.IsChecked == true;
        _m.Notice = null;
        if (tick && action is NoticeAction.SignInToPlay or NoticeAction.PlayOffline)
            Save(_m.Settings with { AskSignIn = false });
        else
            Refresh();
        switch (action) {
            case NoticeAction.OpenCrashFolder: _a.OpenFolder(_m.CrashDir); break;
            case NoticeAction.OpenLogs: _a.OpenFolder(_m.LogsDir); break;
            case NoticeAction.Play: PressPlay(); break;
            case NoticeAction.Repair: _a.Update(UpdateAction.Repair); break;
            case NoticeAction.Unlink: _a.Unlink(); break;
            case NoticeAction.DeleteOldGame: _a.DeleteOldGame(); break;
            case NoticeAction.RemoveTricky: _a.PackAction(PackDef.Tricky, PackDo.Remove); break;
            case NoticeAction.RemoveOg: _a.PackAction(PackDef.Og, PackDo.Remove); break;
            case NoticeAction.ChooseIso:
                ShowScreen(Screen.Settings, SettingsTab.Games);
                _a.ChooseDisc("iso");
                break;
            case NoticeAction.SignOut: _a.SignOut(); break;
            case NoticeAction.SignInToPlay: _a.StartSignIn(true); break;
            case NoticeAction.PlayOffline: _a.Play(); break;
        }
    }

    // ---- the texts -----------------------------------------------------------------------------------------------

    /// <summary>Sets every text from the model.</summary>
    public void Refresh()
    {
        var inst = _m.Installed;
        bool ready = inst.Status == InstallStatus.Ready;
        HomeScreen.IsVisible = CurrentScreen == Screen.Home;
        SettingsScreen.IsVisible = CurrentScreen == Screen.Settings;
        AlreadyScreen.IsVisible = CurrentScreen == Screen.AlreadyOpen;
        LinkScreen.IsVisible = CurrentScreen == Screen.Link;

        // the top bar
        var (dot, head) = OnlineLook(_m.Online.State);
        ChipDot.Fill = dot;
        ChipText.Text = _m.Online.Chip;
        bool missing = inst.Status == InstallStatus.GameMissing;       // round AV3: quarantined, most likely
        SetTrimmed(VersionChip, ready ? inst.Label : missing ? "ssx3.exe missing" : "Not installed");
        SettingsButton.IsVisible = CurrentScreen != Screen.AlreadyOpen;
        SettingsButton.Classes.Set("on", CurrentScreen == Screen.Settings);

        RefreshPlates(ready);

        // Home: the version's state
        var pk = _m.Packs;
        bool converting = pk.Job == PackJobKind.Converting;
        StateTick.IsVisible = ready;
        StateBang.IsVisible = !ready;
        StateDot.Fill = !ready ? Brush("Bad") : _m.GameRunning ? Brush("Warn") : Brush("Lime");
        SetTrimmed(StateLabel, ready ? inst.Label : missing ? "ssx3.exe is missing" : "SSX 3 isn't installed here");
        StateWord.Text = !ready ? "" : _m.GameRunning ? "Running" : "Ready";
        StateWord.Foreground = _m.GameRunning ? Brush("Warn") : Brush("Lime");
        StateDetail.Text = missing ? Notice.RestoreText
            : !ready ? inst.Problem == _m.Update.Body ? "" : inst.Problem
            : _m.GameRunning ? "The launcher comes back when SSX 3 closes."
            : converting ? "Play stops adding courses: the rest are added next time."
            : "";
        StateDetail.IsVisible = StateDetail.Text.Length > 0;
        LauncherText.Text = $"SSX3+ Launcher {_m.LauncherVersion}";

        // Home: the online status
        OnlineDot.Fill = dot;
        OnlineHead.Text = head;
        OnlineMessage.Text = OnlineText(_m.Online);
        OnlineMessage.IsVisible = OnlineMessage.Text.Length > 0;
        RetryButton.IsVisible = _m.Online.State == OnlineState.Unreachable;

        // Home: the update area (round L1c2)
        var u = _m.Update;
        UpdatesPanel.IsVisible = u != UpdateView.Idle;
        UpdatesHead.Text = u.Head;
        UpdatesHead.Foreground = u.Stage switch {
            UpdateStage.Failed or UpdateStage.Problems => Brush("Bad"),
            UpdateStage.UpToDate or UpdateStage.Repaired => Brush("Lime"),
            UpdateStage.Available or UpdateStage.Waiting => Brush("Warn"),
            _ => Brush("Soft") };
        UpdatesText.Text = u.Body;
        UpdatesScroll.IsVisible = u.Body.Length > 0;
        UpdatesBar.IsVisible = u.Progress is not null;
        UpdatesFill.Value = u.Progress ?? 0;
        UpdateButton.IsVisible = u.Action != UpdateAction.None;
        UpdateButton.Content = u.ActionText;
        UpdateButton.Classes.Set("main", u.Action is UpdateAction.Install or UpdateAction.Repair or UpdateAction.Link
                                         && u.Stage is UpdateStage.Available or UpdateStage.Problems);
        UpdateButton.IsEnabled = !_m.GameRunning || u.Action is UpdateAction.CheckNow;

        // Settings: the tabs (Tab reaches the one that shows, the arrows the others) and their pages
        for (int i = 0; i < _tabs.Length; i++) {
            _tabs[i].Classes.Set("on", _tab == i);
            KeyboardNavigation.SetIsTabStop(_tabs[i], _tab == i);
        }
        GeneralPage.IsVisible = _tab == SettingsTab.General;
        UpdatesPage.IsVisible = _tab == SettingsTab.Updates;
        GamesPage.IsVisible = _tab == SettingsTab.Games;
        AboutPage.IsVisible = _tab == SettingsTab.About;
        CheckSwitch.IsChecked = _m.Settings.CheckUpdates;
        CheckSwitch.Content = _m.Settings.CheckUpdates ? "On" : "Off";
        AskSwitch.IsChecked = _m.Settings.AskSignIn;
        AskSwitch.Content = _m.Settings.AskSignIn ? "On" : "Off";
        AskRow.IsVisible = _m.SignIn.State != SignInState.Off;
        WhileTray.Classes.Set("on", _m.Settings.WhilePlaying == WhilePlaying.Tray);
        WhileMinimize.Classes.Set("on", _m.Settings.WhilePlaying == WhilePlaying.Minimize);
        LogsValue.Text = _m.LogsDir;
        CrashValue.Text = _m.CrashDir;
        SourceValue.Text = _m.UpdateSource;
        CheckNowValue.Text = (u.Head == "Updates" ? "" : u.Head)
            + (u.Progress is { } done ? FormattableString.Invariant($" ({done * 100:F0} %)") : "")
            + (u.Stage == UpdateStage.Failed && u.Body.Length > 0 ? ": " + u.Body : "");
        bool act = UpdatesRowAction(u) != UpdateAction.CheckNow;
        CheckNowButton.Content = act ? u.ActionText : "Check now";
        CheckNowButton.Classes.Set("main", act && u.Stage == UpdateStage.Available);
        VerifyValue.Text = (ready ? inst.Label + "  " : "") + _m.FilesState;
        VerifyButton.Content = u.Stage == UpdateStage.Problems && u.Action == UpdateAction.Repair ? "Repair"
                                                                                                  : "Verify files";
        VerifyButton.IsEnabled = FileButton.IsEnabled = !Working(u);
        CheckNowButton.IsEnabled = !Working(u) && (!act || !_m.GameRunning);
        LinkValue.Text = _m.LinkedPc.Length > 0 ? $"This PC is linked to your account on the website ({_m.LinkedPc})"
            : !_m.CanLink ? "This build has no website address to link with (SSX3PLUS_ORIGIN)"
            : _m.LinkEnded ? "The website ended this PC's link: link it again to download updates"
            : "Not linked: updates need this PC linked to your account on the website";
        LinkButton.Content = _m.LinkedPc.Length > 0 ? "Unlink this PC" : "Link this PC";
        LinkButton.IsVisible = _m.LinkedPc.Length > 0 || _m.CanLink;
        AboutLauncher.Text = $"Version {_m.LauncherVersion}";
        AboutGame.Text = ready ? $"{inst.Label}: build {inst.State!.Game}, converter {inst.Release!.Converter[..16]}"
                               : "Not installed";
        AboutInstall.Text = _m.InstallDir;
        AboutData.Text = _m.RoamingDir;

        RefreshGames();
        RefreshLink();
        RefreshSignIn();
        FollowLayer(RefreshNotice());
        RefreshPrompts();
    }

    static bool Working(UpdateView u) =>
        u.Stage is UpdateStage.Checking or UpdateStage.Downloading or UpdateStage.Installing or UpdateStage.Waiting;

    // Home's plates: Play alone, or (signed out) Sign in and Play offline, the one that leads in orange and first: Sign
    // in when that gets the player online, Play offline when SSX 3 Online can't be used now
    void RefreshPlates(bool ready)
    {
        bool two = ready && _m.SignIn.State is SignInState.SignedOut or SignInState.Starting or SignInState.Code;
        bool signInLeads = _m.SignInHelps;
        PlayButton.IsEnabled = !_m.GameRunning && !_m.Update.Busy;
        PlayText.Text = _m.GameRunning ? "RUNNING" : two ? "PLAY OFFLINE"
            : _m.Packs.Job == PackJobKind.Converting ? "PLAY NOW" : "PLAY";
        bool playLeads = !two || !signInLeads;
        PlayText.FontSize = !two ? 52 : playLeads ? 27 : 21;
        PlayText.LetterSpacing = two ? 1 : 3;
        SignInText.FontSize = signInLeads ? 34 : 24;
        PlayButton.Classes.Set("second", !playLeads);
        SignInButton.Classes.Set("second", playLeads);
        SignInButton.IsVisible = two;
        if (Plates.ColumnDefinitions.Count != (two ? 3 : 1))
            Plates.ColumnDefinitions = new ColumnDefinitions(two ? "310*,14,236*" : "*");
        var (first, second) = playLeads ? (PlayButton, SignInButton) : (SignInButton, PlayButton);
        Grid.SetColumn(first, 0);
        Grid.SetColumn(second, two ? 2 : 0);
    }

    // The top bar's sign-in, Home's account line, the sign-in layer (round LC1; UI text concise)
    void RefreshSignIn()
    {
        var s = _m.SignIn;
        bool alive = CurrentScreen != Screen.AlreadyOpen;
        bool signedIn = s.State is SignInState.SignedIn or SignInState.Checking;
        AccountButton.IsVisible = alive && s.State == SignInState.SignedOut;
        AccountChip.IsVisible = alive && s.State is not (SignInState.Off or SignInState.SignedOut);
        AccountDot.Fill = signedIn ? Brush("Lime") : Brush("Warn");
        AccountText.Text = !signedIn ? "Signing in..." : s.Name.Length > 0 ? s.Name : "Signed in";
        AccountPanel.IsVisible = s.State != SignInState.Off;
        AccountLine.Text = !signedIn ? "Not signed in" : s.Name.Length > 0 ? $"Signed in as {s.Name}" : "Signed in";
        AccountLine.Foreground = signedIn ? Brush("Ink") : Brush("Warn");
        SignOutButton.IsVisible = signedIn;
        SignOutButton.IsEnabled = !_m.GameRunning;

        if (s.Running)
            _signInShown = true;
        else if (s.State != SignInState.SignedOut || s.Detail.Length == 0)
            _signInShown = false;
        SignInDetail.Text = s.State == SignInState.SignedOut && !_signInShown ? s.Detail : "";
        SignInDetail.IsVisible = SignInDetail.Text.Length > 0;
        SignInLayer.IsVisible = _signInShown;
        SignInLine.Text = s.State switch {
            SignInState.Starting => "Getting a code...",
            SignInState.Code => s.Opened ? "Confirm this code in your browser:"
                                         : "Confirm this code on the sign-in page:",
            _ => "You're not signed in.",
        };
        SignInCode.Text = s.UserCode;
        SignInCode.IsVisible = s.State == SignInState.Code;
        SignInNote.Text = s.Detail.Length > 0 ? s.Detail
            : s.Running && _m.SignInThenPlay ? "SSX 3 starts when you're signed in." : "";
        SignInNote.Foreground = s.Detail.Length == 0 ? Brush("Muted") : s.Running ? Brush("Warn") : Brush("Bad");
        SignInNote.IsVisible = SignInNote.Text.Length > 0;
        SignInPage.Content = s.Opened ? "Open the page again" : "Open the page";
        SignInPage.IsVisible = s.State == SignInState.Code;
        SignInAgain.IsVisible = !s.Running;
        SignInOffline.IsVisible = !s.Running && _m.SignInThenPlay;
        SignInCancel.Content = s.Running ? "Cancel" : "Close";
    }

    // -> another notice than before: its buttons are new
    bool RefreshNotice()
    {
        NoticeLayer.IsVisible = _m.Notice is not null;
        if (ReferenceEquals(_m.Notice, _noticeShown))
            return false;                           // (its buttons stay under the mouse while other work refreshes)
        _noticeShown = _m.Notice;
        NoticeButtons.Children.Clear();
        if (_m.Notice is not { } n)
            return false;
        NoticeTitle.Text = n.Title;
        NoticeBody.Text = n.Body;
        NoticeScroll.Offset = default;
        NoticeTick.IsVisible = n.Tick.Length > 0;
        NoticeTick.Content = n.Tick;
        NoticeTick.IsChecked = false;
        int i = 0;
        foreach (var b in n.Buttons) {
            var btn = new Button { Name = $"Notice{i++}", Content = b.Text,
                                   Theme = (Avalonia.Styling.ControlTheme)this.FindResource("HubButton")! };
            btn.Classes.Set("main", b.Main);
            var action = b.Action;
            btn.Click += (_, _) => NoticeClick(action);
            NoticeButtons.Children.Add(btn);
        }
        return true;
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

    // ---- the mouse, the keyboard, the controller -------------------------------------------------------------------

    /// <summary>The last input's kind: the frame and the bottom bar follow it.</summary>
    void SetMode(InputMode mode, PadFamily family = default)
    {
        if (mode == Mode && (mode != InputMode.Pad || family == _family))
            return;
        Mode = mode;
        _family = family;
        Classes.Set("keys", mode != InputMode.Mouse);
        RefreshPrompts();
    }

    // A move counts from 3 units on: a window shown, scrolled or laid out again under a mouse at rest reports one too
    void OnMouseMoved(object? sender, PointerEventArgs e)
    {
        var at = e.GetPosition(this);
        if (_mouse is { } was && Math.Abs(was.X - at.X) + Math.Abs(was.Y - at.Y) < 3)
            return;
        if (_mouse is not null)
            SetMode(InputMode.Mouse);
        _mouse = at;
    }

    NavigationMethod Method => Mode == InputMode.Mouse ? NavigationMethod.Unspecified : NavigationMethod.Directional;

    /// <summary>The layer over the screen, or null.</summary>
    Control? TopLayer => NoticeLayer.IsVisible ? NoticeLayer : SignInLayer.IsVisible ? SignInLayer
                         : OfferLayer.IsVisible ? OfferLayer : null;

    // A layer that opened takes the focus; one that closed gives it back to where it was
    void FollowLayer(bool newNotice)
    {
        var top = TopLayer;
        if (top == _layer) {
            // another notice, or the sign-in's next state without the button that had the focus
            if (newNotice || top is not null && FocusManager?.GetFocusedElement() is not
                    Control { IsEffectivelyVisible: true, IsEffectivelyEnabled: true })
                FocusFirst();
            return;
        }
        if (_layer is null)
            _focusBefore = FocusManager?.GetFocusedElement() as Control;
        _layer = top;
        if (top is null && _focusBefore is { IsEffectivelyVisible: true, IsEffectivelyEnabled: true } was)
            was.Focus(Method);
        else
            FocusFirst();
    }

    /// <summary>Focuses the first button of what is on screen (a layer's first button, Home's leading plate, a Settings
    /// page's first).</summary>
    public void FocusFirst()
    {
        UpdateLayout();                             // (a page shown for the first time has no buttons before)
        var all = Buttons();
        Control? first = _layer is not null ? all.Find(c => c is not CheckBox && c != NoticeClose)
            : CurrentScreen == Screen.Home ? all.Find(c => c == (Grid.GetColumn(SignInButton) == 0
                                                                 && SignInButton.IsVisible ? SignInButton : PlayButton))
            : CurrentScreen == Screen.Settings ? all.Find(c => SettingsScroll.IsVisualAncestorOf(c)) ?? _tabs[_tab]
            : CurrentScreen == Screen.Link ? all.Find(c => c == LinkPrimary) : null;
        (first ?? all.Find(c => !TopBar.IsVisualAncestorOf(c)) ?? all.FirstOrDefault())?.Focus(Method);
    }

    // What the focus can reach now: the visible, enabled buttons of the top layer, else of the screen and the top bar
    // (of Settings' tabs only the one that shows; none of a scroll bar's own)
    List<Control> Buttons()
    {
        var root = TopLayer ?? Canvas;
        return [.. root.GetVisualDescendants().OfType<Button>()
                       .Where(b => b is { TemplatedParent: null, IsEffectivelyVisible: true, IsEffectivelyEnabled: true }
                                   && (Array.IndexOf(_tabs, b) is var t && (t < 0 || t == _tab)))];
    }

    Rect RectOf(Control c)
    {
        var at = c.TranslatePoint(default, Canvas) ?? default;
        return Array.IndexOf(_tabs, c) >= 0 ? new Rect(0, at.Y, Canvas.Bounds.Width, c.Bounds.Height)   // (the row)
                                            : new Rect(at, c.Bounds.Size);
    }

    // The nearest button that way: the distance, and twice the distance aside; none: the page scrolls
    void Move(PadAction dir)
    {
        UpdateLayout();
        var all = Buttons();
        if (FocusManager?.GetFocusedElement() is not Control cur || !all.Contains(cur)) {
            FocusFirst();
            return;
        }
        var f = RectOf(cur);
        Control? best = null;
        double bestScore = double.MaxValue;
        foreach (var c in all) {
            if (c == cur)
                continue;
            var r = RectOf(c);
            bool vertical = dir is PadAction.Up or PadAction.Down;
            double ahead = dir switch {
                PadAction.Up => f.Top - r.Bottom, PadAction.Down => r.Top - f.Bottom,
                PadAction.Left => f.Left - r.Right, _ => r.Left - f.Right };
            if (ahead < -4)
                continue;
            double aside = vertical ? Math.Max(0, Math.Max(r.Left - f.Right, f.Left - r.Right))
                                    : Math.Max(0, Math.Max(r.Top - f.Bottom, f.Top - r.Bottom));
            double off = vertical ? Math.Abs(r.Left - f.Left) : Math.Abs(r.Center.Y - f.Center.Y);
            double score = ahead + 2 * aside + 0.02 * off;
            if (score < bestScore)
                (best, bestScore) = (c, score);
        }
        if (best is not null)
            best.Focus(NavigationMethod.Directional);
        else if (dir is PadAction.Up or PadAction.Down && Page() is { } page)
            page.Offset = new Vector(0, page.Offset.Y + (dir == PadAction.Down ? 120 : -120));
    }

    ScrollViewer? Page() => NoticeLayer.IsVisible ? NoticeScroll : TopLayer is not null ? null
        : CurrentScreen == Screen.Settings ? SettingsScroll : CurrentScreen == Screen.Link ? LinkScroll
        : CurrentScreen == Screen.Home ? HomeRight : null;

    /// <summary>One action of a controller, whose buttons the bottom bar then shows.</summary>
    public void DoPad(PadAction a, PadFamily family)
    {
        SetMode(InputMode.Pad, family);
        Do(a);
    }

    /// <summary>The controller used last went away (unplugged, asleep): its buttons go too.</summary>
    public void PadGone()
    {
        if (Mode == InputMode.Pad)
            SetMode(InputMode.Mouse);
    }

    /// <summary>One action, from a pad or the keyboard.</summary>
    public void Do(PadAction a)
    {
        switch (a) {
            case PadAction.Left or PadAction.Right
                when TopLayer is null && CurrentScreen == Screen.Settings
                     && FocusManager?.GetFocusedElement() == _tabs[_tab]:
                ShowTab((_tab + (a == PadAction.Right ? 1 : SettingsTab.Count - 1)) % SettingsTab.Count);
                break;
            case PadAction.Up or PadAction.Down or PadAction.Left or PadAction.Right:
                Move(a);
                break;
            case PadAction.Select:
                if (FocusManager?.GetFocusedElement() is Button f && f.IsEffectivelyEnabled && f.IsEffectivelyVisible) {
                    if (f is ToggleButton t)        // (raising Click doesn't toggle)
                        t.IsChecked = t.IsChecked != true;
                    f.RaiseEvent(new RoutedEventArgs(Button.ClickEvent));
                } else {
                    FocusFirst();
                }
                break;
            case PadAction.Back:
                if (_m.Notice is not null)
                    NoticeClick(NoticeAction.Dismiss);
                else if (SignInLayer.IsVisible)
                    CloseSignIn();
                else if (OfferLayer.IsVisible)
                    _a.FirstRunAnswer(false);
                else if (CurrentScreen == Screen.Settings)
                    ShowScreen(Screen.Home);
                else if (CurrentScreen == Screen.Link)
                    LeaveLink();
                else if (CurrentScreen == Screen.AlreadyOpen)
                    _a.Quit();
                break;                              // (Home: nothing; Quit is a button)
            case PadAction.Settings:
                if (TopLayer is null && CurrentScreen == Screen.Home)
                    ShowScreen(Screen.Settings);
                break;
            case PadAction.TabLeft or PadAction.TabRight:
                if (TopLayer is null && CurrentScreen == Screen.Settings) {
                    bool onTab = FocusManager?.GetFocusedElement() == _tabs[_tab];
                    ShowTab((_tab + (a == PadAction.TabRight ? 1 : SettingsTab.Count - 1)) % SettingsTab.Count);
                    if (!onTab)
                        FocusFirst();
                }
                break;
        }
    }

    // The keyboard. Enter and Space press the focused button themselves (Avalonia's Button), Tab moves the focus.
    void OnKey(object? sender, KeyEventArgs e)
    {
        PadAction? a = (e.Key, e.KeyModifiers) switch {
            (Key.Up, KeyModifiers.None) => PadAction.Up, (Key.Down, KeyModifiers.None) => PadAction.Down,
            (Key.Left, KeyModifiers.None) => PadAction.Left, (Key.Right, KeyModifiers.None) => PadAction.Right,
            (Key.Escape, KeyModifiers.None) => PadAction.Back,
            (Key.Tab, KeyModifiers.Control) => PadAction.TabRight,
            (Key.Tab, KeyModifiers.Control | KeyModifiers.Shift) => PadAction.TabLeft,
            _ => null };
        // Esc and the letters bring no focus frame to a mouse user, but they end the controller's turn
        if (e.Key is Key.Tab or Key.Up or Key.Down or Key.Left or Key.Right or Key.Enter or Key.Space
            || Mode == InputMode.Pad)
            SetMode(InputMode.Keyboard);
        if (a is { } act) {
            Do(act);
            e.Handled = true;
        } else if (e.Key is Key.Enter && FocusManager?.GetFocusedElement() is not Button) {
            FocusFirst();
            e.Handled = true;
        }
    }

    // The bottom bar: hidden, and no room kept for it, unless a controller is used
    void RefreshPrompts()
    {
        bool pad = Mode == InputMode.Pad;
        PadBar.IsVisible = pad;
        if (!pad)
            return;
        var f = PromptsSetting ?? _family;
        List<(PadButton, string)> now = TopLayer is { } layer
            ? [(PadButton.South, "Select"), (PadButton.East, layer == OfferLayer ? "Later" : layer == SignInLayer
                                                             && _m.SignIn.Running ? "Cancel" : "Back")]
            : CurrentScreen switch {
                Screen.Home => [(PadButton.South, "Select"), (PadButton.North, "Settings")],
                Screen.Settings => [(PadButton.South, "Select"), (PadButton.Shoulders, "Tabs"),
                                    (PadButton.East, "Back")],
                Screen.Link => [(PadButton.South, "Select"), (PadButton.East, "Back")],
                _ => [(PadButton.South, "Select"), (PadButton.East, "Quit")],
            };
        var next = now.Select(p => Prompt.Of(f, p.Item1, p.Item2)).ToArray();
        if (Prompts.ItemsSource is not Prompt[] was
            || !was.Select(p => (p.Pictures[0], p.Text)).SequenceEqual(next.Select(p => (p.Pictures[0], p.Text))))
            Prompts.ItemsSource = next;
    }

    /// <summary>Renders the window to a PNG (the tests' screenshots).</summary>
    public void Shot(string path)
    {
        var size = new PixelSize((int)Bounds.Width, (int)Bounds.Height);
        using var rtb = new RenderTargetBitmap(size);
        rtb.Render(this);
        rtb.Save(path, PngBitmapEncoderOptions.Default);
    }

    static void SetTrimmed(TextBlock t, string text)
    {
        t.Text = text;
        ToolTip.SetTip(t, text.Length > 24 ? text : null);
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
        // (an exception's type name is the log's business)
        OnlineState.Unreachable => "Check your connection."
            + (o.Message.Length > 0 && !o.Message.EndsWith("Exception", StringComparison.Ordinal) ? $" ({o.Message})"
                                                                                                  : ""),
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
        public void StartSignIn(bool thenPlay) { }
        public void OpenSignInPage() { }
        public void CancelSignIn() { }
        public void SignOut() { }
        public void RetryStatus() { }
    }
}
