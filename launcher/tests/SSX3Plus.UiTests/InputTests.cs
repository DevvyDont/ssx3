// Round LC1: what the mouse, the keyboard and a controller do, on the window itself: the mouse moved and clicked at each
// control's place, keys pressed, the pads' actions as PadInput gives them. Every button is found by the mouse (the hand,
// a hover state) and by the keyboard and a pad (nothing out of reach); Play signed out; Settings > Games' states; the
// focus frame and the controller's bar only after their own input.
using Avalonia;
using Avalonia.Controls;
using Avalonia.Controls.Primitives;
using Avalonia.Headless;
using Avalonia.Input;
using Avalonia.Media;
using Avalonia.VisualTree;
using SSX3Plus.Core;
using SSX3Plus.Launcher;
using SSX3Plus.Launcher.Controls;
using SSX3Plus.Launcher.Pad;

namespace SSX3Plus.UiTests;

public sealed class InputTests
{
    static CancellationToken Ct => TestContext.Current.CancellationToken;

    static Task Run(Action body) => HeadlessApp.Session.Dispatch(body, Ct);

    // ---- helpers ------------------------------------------------------------------------------------------------

    static List<Button> ButtonsOf(MainWindow w)
    {
        Control root = new[] { "NoticeLayer", "SignInLayer", "OfferLayer" }.Select(n => w.FindControl<Panel>(n)!)
            .FirstOrDefault(l => l.IsVisible) ?? (Control)w;
        return [.. root.GetVisualDescendants().OfType<Button>().Where(b => b is { TemplatedParent: null,
            IsEffectivelyVisible: true, IsEffectivelyEnabled: true })];
    }

    static Button Find(MainWindow w, string name) =>
        ButtonsOf(w).FirstOrDefault(b => MainWindow.NameOf(b) == name)
        ?? throw new InvalidOperationException($"no {name} to click: {string.Join(' ', ButtonsOf(w).Select(MainWindow.NameOf))}");

    static Point Centre(MainWindow w, Control c)
    {
        c.BringIntoView();
        Ui.Tick();
        return c.TranslatePoint(new Point(c.Bounds.Width / 2, c.Bounds.Height / 2), w)!.Value;
    }

    static void Click(MainWindow w, string name)
    {
        var at = Centre(w, Find(w, name));
        w.MouseMove(at);
        w.MouseDown(at, MouseButton.Left);
        w.MouseUp(at, MouseButton.Left);
        Ui.Tick();
    }

    static void Key(MainWindow w, Key k, PhysicalKey pk, RawInputModifiers mod = RawInputModifiers.None)
    {
        w.KeyPress(k, mod, pk, null);
        w.KeyRelease(k, mod, pk, null);
        Ui.Tick();
    }

    static void Tab(MainWindow w, bool back = false) =>
        Key(w, Avalonia.Input.Key.Tab, PhysicalKey.Tab, back ? RawInputModifiers.Shift : RawInputModifiers.None);

    static Chamfer? ShapeOf(Button b) => b.GetVisualDescendants().OfType<Chamfer>().FirstOrDefault(c => c.Name == "PART_Shape");

    static string Look(Button b) => string.Join('|', b.GetVisualDescendants().Select(v => v switch {
        Chamfer c => $"{Say(c.Fill)} {Say(c.Line)} {c.GlowRadius}", Border x => Say(x.Background), _ => "" })
        .Where(t => t.Length > 0)) + Say(b.Foreground);

    static string Say(IBrush? b) => b is IGradientBrush g ? string.Join(',', g.GradientStops.Select(x => x.Color))
                                                          : b?.ToString() ?? "";

    // ---- the mouse ----------------------------------------------------------------------------------------------

    [Fact]
    public Task TheMouseFindsEveryButton() => Run(() => {
        int n = 0;
        foreach (var s in Screens.All()) {
            var w = Ui.Open(s);
            w.MouseMove(new Point(2, 2));
            w.MouseMove(new Point(20, 20));                 // (the controller's bar goes)
            Ui.Tick();
            foreach (var b in ButtonsOf(w)) {
                string where = $"{s.Name}: {MainWindow.NameOf(b)}";
                Assert.True(b.Cursor?.ToString() == "Hand", $"{where}: the cursor is {b.Cursor?.ToString() ?? "none"}");
                var at = Centre(w, b);
                var hit = w.InputHitTest(at) as Visual;
                Assert.True(hit is not null && (hit == b || b.IsVisualAncestorOf(hit)),
                            $"{where}: something else is under the mouse: {hit}");
                w.MouseMove(new Point(2, 2));
                Ui.Tick();
                string rest = Look(b);
                w.MouseMove(at);
                Ui.Tick();
                Assert.True(b.IsPointerOver && Look(b) != rest, $"{where}: no hover state");
                string hover = Look(b);
                w.MouseDown(at, MouseButton.Left);
                Ui.Tick();
                Assert.True(b is ToggleButton || Look(b) != hover, $"{where}: no pressed state");
                w.MouseMove(new Point(2, 2));               // let go elsewhere: no click
                w.MouseUp(new Point(2, 2), MouseButton.Left);
                Ui.Tick();
                n++;
            }
            w.Close();
        }
        Assert.True(n > 300, $"{n} buttons");
    });

    [Fact]
    public Task AClickDoesWhatTheButtonSays() => Run(() => {
        var signedOut = SignInView.SignedOut;
        // the screen, the click, what it asks for (or the screen it opens)
        var cases = new (ScreenModel M, int Tab, string Button, string Want)[] {
            (Screens.Model(), -1, "PlayButton", "play"),
            (Screens.Model(), -1, "LogsButton", @"open C:\Users\Rider\AppData\Local\SSX3\logs"),
            (Screens.Model(), -1, "QuitButton", "quit"),
            (Screens.Model(), -1, "UpdateButton", "update CheckNow"),
            (Screens.Model(), -1, "SettingsButton", "screen Settings"),
            (Screens.Model(), -1, "PacksButton", "screen Settings"),
            (Screens.Model(m => m.SignIn = signedOut), -1, "SignInButton", "sign-in"),
            (Screens.Model(m => m.SignIn = signedOut), -1, "AccountButton", "sign-in"),
            (Screens.Model(m => m.SignIn = signedOut), 0, "AccountButton", "sign-in"),
            (Screens.Model(m => m.Online = new OnlineStatus(OnlineState.Unreachable)), -1, "RetryButton",
             "retry status"),
            (Screens.Model(), 0, "SettingsButton", "screen Home"),
            (Screens.Model(), 0, "BackButton", "screen Home"),
            (Screens.Model(), 0, "CheckSwitch", "save False Tray True"),
            (Screens.Model(), 0, "WhileMinimize", "save True Minimize True"),
            (Screens.Model(m => m.Settings = m.Settings with { WhilePlaying = WhilePlaying.Minimize }), 0, "WhileTray",
             "save True Tray True"),
            (Screens.Model(), 0, "AskSwitch", "save True Tray False"),
            (Screens.Model(m => m.Settings = m.Settings with { AskSignIn = false }), 0, "AskSwitch",
             "save True Tray True"),
            (Screens.Model(), 0, "LogsOpen", @"open C:\Users\Rider\AppData\Local\SSX3\logs"),
            (Screens.Model(), 0, "CrashOpen", @"open C:\Users\Rider\AppData\Local\SSX3\crashes"),
            (Screens.Model(), 1, "CheckNowButton", "update CheckNow"),
            (Screens.Model(m => m.Update = new UpdateView(UpdateStage.Available, "An update", "", null,
                UpdateAction.Install, "Install update")), 1, "CheckNowButton", "update Install"),
            (Screens.Model(m => m.Update = new UpdateView(UpdateStage.Available, "An update", "", null,
                UpdateAction.Link, "Link this PC")), 1, "CheckNowButton", "link"),
            (Screens.Model(), 1, "VerifyButton", "verify"),
            (Screens.Model(), 1, "FileButton", "file"),
            (Screens.Model(m => m.Update = new UpdateView(UpdateStage.Problems, "2 files", "", null, UpdateAction.Repair,
                                                          "Repair")), 1, "VerifyButton", "update Repair"),
            (Screens.Model(m => m.LinkedPc = ""), 1, "LinkButton", "link"),
            (Screens.Model(), 2, "CardSsx3.Change", "choose iso"),
            (Screens.Model(), 2, "CardTricky.Change", "choose tricky"),
            (Screens.Model(), 2, "CardOg.Change", "choose ssx"),
            (Screens.Model(), 2, "FindDiscs", "search"),
            (Screens.Model(), 3, "InstallOpen", @"open C:\Games\SSX3"),
            (Screens.Model(), 3, "DataOpen", @"open C:\Users\Rider\AppData\Roaming\SSX3"),
            (Screens.Model(), 3, "LicencesOpen",
             "open " + Path.Combine(@"C:\Games\SSX3", "launcher", "licenses")),
        };
        foreach (var (m, tab, button, want) in cases) {
            var r = new Recorder();
            var w = Ui.Open(m, r);
            if (tab >= 0)
                w.ShowScreen(Screen.Settings, tab);
            Ui.Tick();
            Click(w, button);
            Assert.Equal((button, want), (button, r.Calls.Count > 0 ? string.Join(", ", r.Calls)
                                                                    : $"screen {w.CurrentScreen}"));
            w.Close();
        }
    });

    [Fact]
    public Task SettingsTabsAreClicked() => Run(() => {
        var w = Ui.Open(Screens.Model(), new Recorder());
        Click(w, "SettingsButton");
        foreach (var (tab, page) in new[] { ("TabUpdates", "UpdatesPage"), ("TabGames", "GamesPage"),
                                            ("TabAbout", "AboutPage"), ("TabGeneral", "GeneralPage") }) {
            Click(w, tab);
            Assert.Equal([page], new[] { "GeneralPage", "UpdatesPage", "GamesPage", "AboutPage" }
                         .Where(p => w.FindControl<Control>(p)!.IsVisible));
            Assert.Equal([tab], new[] { "TabGeneral", "TabUpdates", "TabGames", "TabAbout" }
                         .Where(t => w.FindControl<Button>(t)!.Classes.Contains("on")));
        }
        Click(w, "BackButton");
        Assert.Equal(Screen.Home, w.CurrentScreen);
        w.Close();
    });

    [Fact]
    public Task TheWheelScrollsWhatIsTaller() => Run(() => {
        var w = Ui.Open(Screens.Longest().First(s => s.Name == "L9_games"));
        var page = w.FindControl<ScrollViewer>("SettingsScroll")!;
        page.Offset = default;
        Ui.Tick();
        Assert.True(page.Extent.Height > page.Viewport.Height);
        w.MouseMove(new Point(500, 400));
        for (int i = 0; i < 30; i++)
            w.MouseWheel(new Point(500, 400), new Vector(0, -1));
        Ui.Tick();
        Assert.Equal(page.Extent.Height - page.Viewport.Height, page.Offset.Y, 1);
        w.Close();

        w = Ui.Open(Screens.Longest().First(s => s.Name == "L1_home"));      // an update's long notes, on Home
        var notes = w.FindControl<ScrollViewer>("UpdatesScroll")!;
        var at = notes.TranslatePoint(new Point(60, 60), w)!.Value;
        w.MouseWheel(at, new Vector(0, -3));
        Ui.Tick();
        Assert.True(notes.Offset.Y > 0);
        w.Close();
    });

    // ---- Play signed out ----------------------------------------------------------------------------------------

    [Fact]
    public Task PlaySignedOutAsksOnce() => Run(() => {
        var r = new Recorder();
        var m = Screens.Model(x => x.SignIn = SignInView.SignedOut);
        var w = Ui.Open(m, r);
        Assert.Equal("PLAY OFFLINE", w.FindControl<TextBlock>("PlayText")!.Text);
        Assert.Equal(0, Grid.GetColumn(w.FindControl<Button>("SignInButton")!));       // Sign in leads
        Click(w, "PlayButton");
        Assert.Equal("You're not signed in", m.Notice?.Title);
        Assert.Empty(r.Calls);
        Click(w, "NoticeClose");                            // the cross: neither
        Assert.Null(m.Notice);
        Assert.Empty(r.Calls);

        Click(w, "PlayButton");                             // Play offline, no tick: asks again next time
        Click(w, "Notice1");
        Assert.Equal(["play"], r.Calls);
        Click(w, "PlayButton");
        Assert.NotNull(m.Notice);
        Click(w, "NoticeTick");                             // the tick kept, then no more questions
        Click(w, "Notice1");
        Assert.Equal(["play", "save True Tray False", "play"], r.Calls);
        Click(w, "PlayButton");
        Assert.Null(m.Notice);
        Assert.Equal(["play", "save True Tray False", "play", "play"], r.Calls);

        w.ShowScreen(Screen.Settings);                      // Settings > General brings it back
        Click(w, "AskSwitch");
        Click(w, "BackButton");
        Click(w, "PlayButton");
        Assert.NotNull(m.Notice);
        r.Calls.Clear();
        Click(w, "Notice0");                                // Sign in: the game starts after it
        Assert.Equal(["sign-in then play"], r.Calls);
        w.Close();
    });

    [Fact]
    public Task PlaySignedOutAsksNothingWhenSigningInWontHelp() => Run(() => {
        foreach (var state in new[] { OnlineState.Unreachable, OnlineState.Maintenance, OnlineState.UpdateNeeded }) {
            var r = new Recorder();
            var m = Screens.Model(x => { x.SignIn = SignInView.SignedOut; x.Online = new OnlineStatus(state); });
            var w = Ui.Open(m, r);
            Assert.Equal(0, Grid.GetColumn(w.FindControl<Button>("PlayButton")!));     // Play offline leads
            Assert.Equal("PLAY OFFLINE", w.FindControl<TextBlock>("PlayText")!.Text);
            Click(w, "PlayButton");
            Assert.Null(m.Notice);
            Assert.Equal(["play"], r.Calls);
            w.Close();
        }
        // not installed: the session's own notice, not this one first
        var r2 = new Recorder();
        var m2 = Screens.Model(x => {
            x.SignIn = SignInView.SignedOut;
            x.Installed = new Installed(InstallStatus.GameMissing, x.Installed.State, null, null, "missing");
        });
        var w2 = Ui.Open(m2, r2);
        Click(w2, "PlayButton");
        Assert.Null(m2.Notice);
        Assert.Equal(["play"], r2.Calls);
        w2.Close();
        // signed in: nothing asked, whatever the setting
        var w3 = Ui.Open(Screens.Model(), r2);
        Assert.Equal("PLAY", w3.FindControl<TextBlock>("PlayText")!.Text);
        w3.Close();
    });

    [Fact]
    public Task TheSignInLayer() => Run(() => {
        var r = new Recorder();
        var m = Screens.Model(x => x.SignIn = SignInView.SignedOut);
        var w = Ui.Open(m, r);
        w.ShowScreen(Screen.Settings);                      // from any screen: the top bar's chip
        Click(w, "AccountButton");
        m.SignIn = new SignInView(SignInState.Code, UserCode: "BCDF-GHJK", Opened: true);
        w.Refresh();
        Ui.Tick();
        Click(w, "SignInPage");
        Click(w, "SignInCancel");
        Assert.Equal(["sign-in", "sign-in page", "sign-in cancel"], r.Calls);
        m.SignIn = SignInView.SignedOut;                    // cancelled: the layer goes, no reason shown
        w.Refresh();
        Assert.False(w.FindControl<Panel>("SignInLayer")!.IsVisible);

        r.Calls.Clear();                                    // at Play, declined: why, Try again (for Play too), Play offline
        m.SignInThenPlay = true;
        m.SignIn = new SignInView(SignInState.Code, UserCode: "BCDF-GHJK");
        w.Refresh();
        m.SignIn = SignInView.SignedOut with { Detail = "The sign-in was declined." };
        w.Refresh();
        Ui.Tick();
        Assert.Equal("The sign-in was declined.", w.FindControl<TextBlock>("SignInNote")!.Text);
        Click(w, "SignInAgain");
        Click(w, "SignInOffline");
        Assert.Equal(["sign-in then play", "play"], r.Calls);
        Assert.False(w.FindControl<Panel>("SignInLayer")!.IsVisible);
        w.ShowScreen(Screen.Home);                          // the reason stays on Home
        Assert.Equal("The sign-in was declined.", w.FindControl<TextBlock>("SignInDetail")!.Text);
        w.Close();
    });

    // ---- the games ----------------------------------------------------------------------------------------------

    [Fact]
    public Task EachGameStateHasItsButton() => Run(() => {
        var gone = Screens.GoneDisc;
        var none = Screens.NoDisc;
        var disc = Screens.TrickyDisc;
        var cases = new (PackState S, DiscFound D, string Status, string Main, string Call)[] {
            (PackState.NotAdded, none, "Disc not found", "Choose disc", "choose tricky"),
            (PackState.NotAdded, gone, "Its disc image isn't where it was", "Choose disc", "choose tricky"),
            (PackState.NotAdded, disc, "Ready to add: 11 courses, about 800 MB, 2 minutes", "Add", "pack Convert tricky"),
            (PackState.Partial, disc, "4 of 11 courses ready", "Add the rest", "pack Convert tricky"),
            (PackState.Partial, gone, "4 of 11 courses ready", "Choose disc", "choose tricky"),
            (PackState.NeedsUpdate, disc, "Update available", "Update", "pack Convert tricky"),
            (PackState.NeedsUpdate, none, "Update available", "Choose disc", "choose tricky"),
            (PackState.Ready, disc, "11 courses ready (402 MB)", "", ""),
            (PackState.Ready, gone, "11 courses ready (402 MB)", "", ""),
        };
        foreach (var (state, d, status, main, call) in cases) {
            var r = new Recorder();
            var m = Screens.Model(x => Screens.PacksModel(x, Screens.Packs(state, PackState.Ready), Screens.Discs(tricky: d)));
            var w = Ui.Open(m, r);
            Click(w, "PacksButton");                        // Home's Manage leads here
            var card = w.FindControl<GameCard>("CardTricky")!;
            Assert.Equal(status, card.FindControl<TextBlock>("Status")!.Text);
            var button = card.FindControl<Button>("Main")!;
            Assert.Equal(main, button.IsVisible ? button.Content : "");
            if (call.Length > 0)
                Click(w, "CardTricky.Main");
            Assert.Equal(call, string.Join(", ", r.Calls));
            Assert.Equal(state != PackState.NotAdded, card.FindControl<Button>("Remove")!.IsVisible);
            Assert.Equal(d.Path, ToolTip.GetTip(card.FindControl<TextBlock>("Disc")!) as string);
            w.Close();
        }

        // a pack another game reads: its button stays, to try again once that game is closed
        var hr = new Recorder();
        var hw = Ui.Open(Screens.Model(x => Screens.PacksModel(x, Screens.Packs(PackState.NeedsUpdate, PackState.Ready,
                                                                                held: true))), hr);
        hw.ShowScreen(Screen.Settings, SettingsTab.Games);
        Ui.Tick();
        Assert.Equal("In use by SSX 3: close it, then try again",
                     hw.FindControl<GameCard>("CardTricky")!.FindControl<TextBlock>("Status")!.Text);
        Click(hw, "CardTricky.Main");
        Assert.Equal(["pack Convert tricky"], hr.Calls);
        hw.Close();

        // adding: the course and its number, Finish next time; the other pack waits; nothing else to press there
        var ar = new Recorder();
        var aw = Ui.Open(Screens.All().First(s => s.Name == "39_settings_games_adding").Model, ar);
        aw.ShowScreen(Screen.Settings, SettingsTab.Games);
        Ui.Tick();
        Assert.Equal("Adding... 4 of 11: Elysium Alps",
                     aw.FindControl<GameCard>("CardTricky")!.FindControl<TextBlock>("Status")!.Text);
        Assert.Equal(["CardTricky.Finish"], ButtonsOf(aw).Select(MainWindow.NameOf).Where(n => n.StartsWith("Card",
                                                                                          StringComparison.Ordinal)));
        Click(aw, "CardTricky.Finish");
        Assert.Equal(["finish next time"], ar.Calls);
        aw.Close();

        // Remove asks first
        ar = new Recorder();
        aw = Ui.Open(Screens.Model(), ar);
        aw.ShowScreen(Screen.Settings, SettingsTab.Games);
        Click(aw, "CardOg.Remove");
        Assert.Empty(ar.Calls);
        Click(aw, "Notice0");
        Assert.Equal(["pack Remove ssx"], ar.Calls);

        // a game runs: nothing to press
        var gm = Screens.Model(x => x.GameRunning = true);
        var gw = Ui.Open(gm, ar);
        gw.ShowScreen(Screen.Settings, SettingsTab.Games);
        Ui.Tick();
        Assert.DoesNotContain(ButtonsOf(gw).Select(MainWindow.NameOf), n => n.StartsWith("Card", StringComparison.Ordinal)
                                                                            || n == "FindDiscs");
        gw.Close();
        aw.Close();
    });

    [Fact]
    public Task TheOfferTheDiscNoticeAndADropLeadToGames() => Run(() => {
        var r = new Recorder();
        var m = Screens.Model(x => {
            Screens.PacksModel(x, Screens.Packs(PackState.NotAdded, PackState.NotAdded));
            x.FirstRun = true;
        });
        var w = Ui.Open(m, r);
        Click(w, "OfferAdd");
        Click(w, "OfferLater");
        Click(w, "OfferChoose");
        Assert.Equal(["offer now", "offer later", "offer later"], r.Calls);
        Assert.True(w.CurrentScreen == Screen.Settings && w.FindControl<Control>("GamesPage")!.IsVisible);
        w.Close();

        r = new Recorder();
        w = Ui.Open(Screens.Model(x => x.Notice = Notice.ForOutcome(GameOutcome.FromExitCode(3))), r);
        Click(w, "Notice0");
        Assert.Equal(["choose iso"], r.Calls);
        Assert.True(w.CurrentScreen == Screen.Settings && w.FindControl<Control>("GamesPage")!.IsVisible);
        w.Close();

        r = new Recorder();
        w = Ui.Open(Screens.Model(), r);
        w.Dropped("/discs/SSX Tricky (USA).iso");
        Assert.Equal(["drop /discs/SSX Tricky (USA).iso"], r.Calls);
        Assert.True(w.CurrentScreen == Screen.Settings && w.FindControl<Control>("GamesPage")!.IsVisible);
        w.Close();
    });

    // ---- the focus frame, the controller's bar ------------------------------------------------------------------

    [Fact]
    public Task TheFrameAndThePromptsFollowTheLastInput() => Run(() => {
        var w = Ui.Open(Screens.Model(), new Recorder());
        bool Frame() => w.FocusManager?.GetFocusedElement() is Button b && ShapeOf(b)?.Ring is not null;
        Assert.Equal(("PlayButton", false, ""), (w.FocusedName, Frame(), w.PromptsText));
        Assert.Equal(0, w.FindControl<Border>("PadBar")!.Bounds.Height);
        w.MouseMove(new Point(300, 300));
        Tab(w);
        Assert.True(Frame());
        Assert.Equal((InputMode.Keyboard, ""), (w.Mode, w.PromptsText));
        w.MouseMove(new Point(301, 300));                   // a mouse at rest that trembles: nothing
        Assert.Equal(InputMode.Keyboard, w.Mode);
        w.MouseMove(new Point(320, 310));
        Ui.Tick();
        Assert.Equal((InputMode.Mouse, false), (w.Mode, Frame()));

        w.DoPad(PadAction.Down, PadFamily.Ps5);             // a controller: its buttons, the frame
        Ui.Tick();
        Assert.True(Frame());
        Assert.Equal("Cross Select, Triangle Settings", w.PromptsText);
        w.DoPad(PadAction.Down, PadFamily.Xbox);            // another one used: its own
        Assert.Equal("A Select, Y Settings", w.PromptsText);
        w.DoPad(PadAction.Up, PadFamily.Switch);
        Assert.Equal("B Select, X Settings", w.PromptsText);
        w.DoPad(PadAction.Up, PadFamily.GameCube);
        Assert.Equal("A Select, Y Settings", w.PromptsText);
        w.DoPad(PadAction.Settings, PadFamily.Switch);
        Assert.Equal("B Select, L R Tabs, A Back", w.PromptsText);
        w.PromptsSetting = PadFamily.Ps4;                   // the game's Button prompts setting wins
        w.DoPad(PadAction.Down, PadFamily.Switch);
        Assert.Equal("Cross Select, L1 R1 Tabs, Circle Back", w.PromptsText);
        w.PromptsSetting = null;
        w.MouseWheel(new Point(320, 310), new Vector(0, -1));       // the wheel, a click and a key hide them too
        Assert.Equal("", w.PromptsText);
        w.DoPad(PadAction.Down, PadFamily.Ps5);
        w.MouseDown(new Point(700, 650), MouseButton.Left);
        w.MouseUp(new Point(700, 650), MouseButton.Left);
        Assert.Equal((InputMode.Mouse, ""), (w.Mode, w.PromptsText));
        w.DoPad(PadAction.Down, PadFamily.Ps5);
        Key(w, Avalonia.Input.Key.Escape, PhysicalKey.Escape);
        Assert.Equal((InputMode.Keyboard, "", Screen.Home), (w.Mode, w.PromptsText, w.CurrentScreen));
        w.DoPad(PadAction.Down, PadFamily.Ps5);
        w.PadGone();                                        // unplugged or asleep
        Ui.Tick();
        Assert.Equal((InputMode.Mouse, ""), (w.Mode, w.PromptsText));
        Assert.Equal(0, w.FindControl<Border>("PadBar") is { IsVisible: true } bar ? bar.Bounds.Height : 0);
        w.Close();
    });

    [Fact]
    public void ThePadFamilies()
    {
        Assert.Equal([PadFamily.Xbox, PadFamily.Xbox, PadFamily.Xbox, PadFamily.Xbox, PadFamily.Ps4, PadFamily.Ps4,
                      PadFamily.Ps5, PadFamily.Switch, PadFamily.Switch, PadFamily.Switch, PadFamily.Switch,
                      PadFamily.GameCube, PadFamily.Xbox], Enumerable.Range(0, 13).Select(PadPrompts.OfType));
        Assert.Equal([null, null, PadFamily.Xbox, PadFamily.Ps4, PadFamily.Ps5, PadFamily.Switch, null, PadFamily.Ps4],
                     new[] { null, "auto", "xbox", "ps4", "ps5", "switch", "keyboard", "ps2" }.Select(PadPrompts.OfSetting));
    }

    // ---- the keyboard and the pad reach everything --------------------------------------------------------------

    [Fact]
    public Task TabReachesEveryButton() => Run(() => {
        foreach (var s in Screens.All()) {
            foreach (bool back in new[] { false, true }) {
                var w = Ui.Open(s);
                // of Settings' tabs only the one that shows is a stop (the arrows reach the others)
                var want = ButtonsOf(w).Where(b => KeyboardNavigation.GetIsTabStop(b)).Select(MainWindow.NameOf)
                                       .Order(StringComparer.Ordinal).ToList();
                var got = new HashSet<string>();
                for (int i = 0; i < want.Count + 2; i++) {
                    got.Add(w.FocusedName);
                    Tab(w, back);
                }
                Assert.Equal((s.Name, string.Join(' ', want)),
                             (s.Name, string.Join(' ', got.Order(StringComparer.Ordinal))));
                w.Close();
            }
        }
    });

    [Fact]
    public Task APadReachesEveryButton() => Run(() => {
        foreach (var s in Screens.All()) {
            var w = Ui.Open(s);
            w.FocusFirst();
            var byName = ButtonsOf(w).Where(b => KeyboardNavigation.GetIsTabStop(b)).ToDictionary(MainWindow.NameOf);
            var seen = new HashSet<string> { w.FocusedName };
            var queue = new Queue<string>(seen);
            string tab = w.FindControl<Control>("SettingsScreen")!.IsVisible ? "Tab" : "?";
            while (queue.TryDequeue(out var at))
                foreach (var a in new[] { PadAction.Up, PadAction.Down, PadAction.Left, PadAction.Right }) {
                    if (at.StartsWith(tab, StringComparison.Ordinal) && a is PadAction.Left or PadAction.Right)
                        continue;                           // (Left and Right there change the page)
                    byName[at].Focus(NavigationMethod.Directional);
                    w.DoPad(a, PadFamily.Xbox);
                    Ui.Tick();
                    if (seen.Add(w.FocusedName))
                        queue.Enqueue(w.FocusedName);
                }
            Assert.Equal((s.Name, string.Join(' ', byName.Keys.Order(StringComparer.Ordinal))),
                         (s.Name, string.Join(' ', seen.Order(StringComparer.Ordinal))));
            w.Close();
        }
    });

    [Fact]
    public Task TheFocusPathsByPadAndKeyboard() => Run(() => {
        // a pad: Settings, the tabs by the shoulders, a switch, Back
        var r = new Recorder();
        var w = Ui.Open(Screens.Model(), r);
        var path = new List<string> { w.FocusedName };
        foreach (var a in new[] { PadAction.Down, PadAction.Down, PadAction.Right, PadAction.Up, PadAction.Settings,
                                  PadAction.Select, PadAction.Down, PadAction.Left, PadAction.Select, PadAction.TabRight,
                                  PadAction.Up, PadAction.Right, PadAction.Down, PadAction.Back, PadAction.Back,
                                  PadAction.Select }) {
            w.DoPad(a, PadFamily.Ps5);
            Ui.Tick();
            path.Add(w.FocusedName);
        }
        Assert.Equal("PlayButton UpdateButton LogsButton QuitButton UpdateButton CheckSwitch CheckSwitch "
                     + "WhileMinimize WhileTray WhileTray CheckNowButton TabUpdates TabGames CardSsx3.Change PlayButton "
                     + "PlayButton PlayButton", string.Join(' ', path));
        Assert.Equal(["save False Tray True", "save False Tray True", "play"], r.Calls);
        w.Close();

        // the keyboard: the arrows, Enter, Space, Ctrl+Tab, Esc; letters do nothing
        r = new Recorder();
        w = Ui.Open(Screens.Model(), r);
        path = [w.FocusedName];
        var ctrl = RawInputModifiers.Control;
        foreach (var (k, pk, mod) in new[] {
                     (Avalonia.Input.Key.Up, PhysicalKey.ArrowUp, RawInputModifiers.None),
                     (Avalonia.Input.Key.S, PhysicalKey.S, RawInputModifiers.None),
                     (Avalonia.Input.Key.Right, PhysicalKey.ArrowRight, RawInputModifiers.None),
                     (Avalonia.Input.Key.Enter, PhysicalKey.Enter, RawInputModifiers.None),
                     (Avalonia.Input.Key.Space, PhysicalKey.Space, RawInputModifiers.None),
                     (Avalonia.Input.Key.Tab, PhysicalKey.Tab, ctrl), (Avalonia.Input.Key.Tab, PhysicalKey.Tab, ctrl),
                     (Avalonia.Input.Key.Tab, PhysicalKey.Tab, ctrl | RawInputModifiers.Shift),
                     (Avalonia.Input.Key.Q, PhysicalKey.Q, RawInputModifiers.None),
                     (Avalonia.Input.Key.Escape, PhysicalKey.Escape, RawInputModifiers.None),
                     (Avalonia.Input.Key.Escape, PhysicalKey.Escape, RawInputModifiers.None),
                     (Avalonia.Input.Key.Enter, PhysicalKey.Enter, RawInputModifiers.None) }) {
            Key(w, k, pk, mod);
            path.Add(w.FocusedName);
        }
        Assert.Equal("PlayButton SettingsButton SettingsButton SettingsButton CheckSwitch CheckSwitch CheckNowButton "
                     + "CardSsx3.Change CheckNowButton CheckNowButton PlayButton PlayButton PlayButton",
                     string.Join(' ', path));
        Assert.Equal(["save False Tray True", "play"], r.Calls);
        w.Close();

        // a notice keeps the focus among its buttons; Back closes it and the focus returns where it was
        r = new Recorder();
        w = Ui.Open(Screens.Model(), r);
        w.ShowScreen(Screen.Settings, SettingsTab.Updates);
        w.DoPad(PadAction.Down, PadFamily.Xbox);
        w.DoPad(PadAction.Down, PadFamily.Xbox);
        path = [w.FocusedName];
        foreach (var a in new[] { PadAction.Select, PadAction.Right, PadAction.Up, PadAction.Down, PadAction.Back }) {
            w.DoPad(a, PadFamily.Xbox);
            Ui.Tick();
            path.Add(w.FocusedName);
        }
        Assert.Equal("LinkButton Notice0 Notice1 NoticeClose Notice1 LinkButton", string.Join(' ', path));
        Assert.Empty(r.Calls);
        w.Close();

        // a game runs: PLAY is greyed and never takes the focus
        r = new Recorder();
        w = Ui.Open(Screens.Model(m => m.GameRunning = true), r);
        Assert.NotEqual("PlayButton", w.FocusedName);
        w.DoPad(PadAction.Up, PadFamily.Xbox);
        Assert.NotEqual("PlayButton", w.FocusedName);
        w.Close();

        // "already open": the only button quits, and Back
        r = new Recorder();
        w = Ui.Open(Screens.Model(m => m.AlreadyOpen = true), r);
        Assert.Equal("AlreadyQuit", w.FocusedName);
        w.DoPad(PadAction.Select, PadFamily.Xbox);
        w.DoPad(PadAction.Back, PadFamily.Xbox);
        Assert.Equal(["quit", "quit"], r.Calls);
        w.Close();
    });

    // Round L1d: Home's "Link this PC" opens the link screen and starts a link; Open the website, Install from a file
    // instead, Later, Back, the cog
    [Fact]
    public Task TheLinkScreen() => Run(() => {
        var r = new Recorder();
        var m = Screens.Model(x => x.Update = new UpdateView(UpdateStage.Available, "An update", "Link this PC.",
                                                             Action: UpdateAction.Link, ActionText: "Link this PC"));
        var w = Ui.Open(m, r);
        Click(w, "UpdateButton");
        Assert.Equal(Screen.Link, w.CurrentScreen);
        m.Link = new LinkView(LinkState.Code, "KMPT-RWXZ");
        w.Refresh();
        Click(w, "LinkPrimary");
        Click(w, "LinkFile");                               // leaves, then the picker
        Assert.Equal(Screen.Home, w.CurrentScreen);
        Assert.Equal(["link", "open website", "leave link", "file"], r.Calls);
        r.Calls.Clear();
        m.Link = LinkView.Idle;                             // as the session's LeaveLink leaves it
        w.ShowLink();
        m.Link = new LinkView(LinkState.Expired);
        w.Refresh();
        Click(w, "LinkPrimary");                            // Get a new code
        Click(w, "LinkLater");
        Assert.Equal(["link", "link", "leave link"], r.Calls);
        r.Calls.Clear();
        w.ShowLink();
        Click(w, "LinkBack");
        Assert.Equal(Screen.Home, w.CurrentScreen);
        w.ShowLink();
        Click(w, "SettingsButton");
        Assert.Equal((Screen.Settings, "link, leave link, link, leave link"), (w.CurrentScreen, string.Join(", ", r.Calls)));
        w.Close();
    });

    /// <summary>A notice's buttons stay the same while other work refreshes the screens (a conversion's progress, a few
    /// times a second): a click that spans a refresh counts.</summary>
    [Fact]
    public Task AClickSpansARefresh() => Run(() => {
        var r = new Recorder();
        var m = Screens.Model();
        var w = Ui.Open(m, r);
        w.ShowScreen(Screen.Settings, SettingsTab.Games);
        Click(w, "CardOg.Remove");
        var at = Centre(w, Find(w, "Notice0"));
        w.MouseMove(at);
        w.MouseDown(at, MouseButton.Left);
        w.Refresh();
        Ui.Tick();
        w.MouseUp(at, MouseButton.Left);
        Ui.Tick();
        Assert.Equal(["pack Remove ssx"], r.Calls);
        w.Close();
    });
}
