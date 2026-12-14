// DESIGN.md 8.2 test 3 (Linux, headless): Home, Settings (General, About), "game running", "already open" and the
// notices rendered off screen by Avalonia's headless platform with Skia, each frame's pixels hashed and compared with
// goldens.txt (launcher/build.sh goldens accepts new ones; the PNGs go to SSX3PLUS_SHOTS); the focus paths by the
// pad's actions and by the keyboard.
using System.Security.Cryptography;
using Avalonia;
using Avalonia.Headless;
using Avalonia.Input;
using Avalonia.Media.Imaging;
using Avalonia.Threading;
using SSX3Plus.Core;
using SSX3Plus.Launcher;
using SSX3Plus.Launcher.Pad;

namespace SSX3Plus.UiTests;

/// <summary>The headless app: Skia drawing off screen, no window system.</summary>
public static class HeadlessApp
{
    public static AppBuilder BuildAvaloniaApp() => AppBuilder.Configure<App>().UseSkia()
        .UseHeadless(new AvaloniaHeadlessPlatformOptions { UseHeadlessDrawing = false });

    /// <summary>One Avalonia session for the assembly: its own UI thread.</summary>
    public static readonly HeadlessUnitTestSession Session = HeadlessUnitTestSession.StartNew(typeof(HeadlessApp));
}

/// <summary>Records what the screens asked for.</summary>
sealed class Recorder : ILauncherActions
{
    public readonly List<string> Calls = [];
    public void Play() => Calls.Add("play");
    public void Quit() => Calls.Add("quit");
    public void OpenFolder(string path) => Calls.Add("open " + path);
    public void SaveSettings(LauncherSettings s) => Calls.Add($"save {s.CheckUpdates} {s.WhilePlaying}");
    public void Update(UpdateAction a) => Calls.Add("update " + a);
    public void VerifyFiles() => Calls.Add("verify");
    public void InstallFromFile() => Calls.Add("file");
    public void StartLink() => Calls.Add("link");
    public void OpenLinkPage() => Calls.Add("open website");
    public void LeaveLink() => Calls.Add("leave link");
    public void Unlink() => Calls.Add("unlink");
    public void DeleteOldGame() => Calls.Add("delete old game");
}

public sealed class ScreenTests
{
    // 0.7.3's converter version (tools/tracks/convert_pack.py --version: 64 hex digits)
    const string Conv = "4e6e217ebe42cc1f0c879ff0b97fdb077fbf51cd1d77a8c6536b88905d056b9b";

    const string Id = "0.8.0-alpha+3f2a91c0";

    /// <summary>The fixed model the goldens show: made-up versions and paths, no user name.</summary>
    static ScreenModel Model(Action<ScreenModel>? change = null)
    {
        var m = new ScreenModel {
            LauncherVersion = "1.0.0",
            Installed = new Installed(InstallStatus.Ready, new InstallState("alpha", 12, Id, "1.0.0"),
                                      new ReleaseInfo(Id, "ALPHA 0.8.0 (3f2a91c0)", Conv),
                                      $@"C:\Games\SSX3\game\{Id}\ssx3.exe", ""),
            Online = new OnlineStatus(OnlineState.Open, 7, 1, "Alpha weekend: races every evening."),
            InstallDir = @"C:\Games\SSX3",
            RoamingDir = @"C:\Users\Rider\AppData\Roaming\SSX3",
            LogsDir = @"C:\Users\Rider\AppData\Local\SSX3\logs",
            CrashDir = @"C:\Users\Rider\AppData\Local\SSX3\crashes",
        };
        change?.Invoke(m);
        return m;
    }

    static void Tick()
    {
        Dispatcher.UIThread.RunJobs();
        AvaloniaHeadlessPlatform.ForceRenderTimerTick();
        Dispatcher.UIThread.RunJobs();
    }

    static MainWindow Open(ScreenModel m, Recorder r)
    {
        var w = new MainWindow(m, r);
        w.Show();
        Tick();
        w.FocusFirst();
        Tick();
        return w;
    }


    // The frame's pixels (BGRA, row by row) hashed: a golden is exact for the pinned Skia and fonts.
    static unsafe string Hash(WriteableBitmap bmp)
    {
        using var fb = bmp.Lock();
        var bytes = new byte[fb.Size.Width * 4 * fb.Size.Height];
        for (int y = 0; y < fb.Size.Height; y++)
            new ReadOnlySpan<byte>((byte*)fb.Address + y * fb.RowBytes, fb.Size.Width * 4)
                .CopyTo(bytes.AsSpan(y * fb.Size.Width * 4));
        return $"{fb.Size.Width}x{fb.Size.Height} {Convert.ToHexStringLower(SHA256.HashData(bytes))}";
    }

    [Fact]
    public async Task TheScreensMatchTheirGoldens()
    {
        var shots = Environment.GetEnvironmentVariable("SSX3PLUS_SHOTS")
                    ?? Path.Combine(AppContext.BaseDirectory, "shots");
        Directory.CreateDirectory(shots);
        var crash = Notice.ForOutcome(GameOutcome.FromExitCode(unchecked((int)0xC0000005)));
        var disc = Notice.ForOutcome(GameOutcome.FromExitCode(3));
        var screens = new (string Name, ScreenModel Model, Action<MainWindow>? Act)[] {
            ("01_home", Model(), null),
            ("02_home_game_running", Model(m => m.GameRunning = true), null),
            ("03_settings_general", Model(), w => w.ShowScreen(Screen.Settings)),
            ("04_settings_about", Model(), w => w.ShowScreen(Screen.Settings, about: true)),
            ("05_already_open", Model(m => m.AlreadyOpen = true), null),
            ("06_notice_crash", Model(m => m.Notice = crash), null),
            ("07_notice_disc_check", Model(m => m.Notice = disc), null),
            ("08_home_not_installed", Model(m => {
                m.Installed = new Installed(InstallStatus.NotInstalled, null, null, null,
                                            @"launcher\state.txt is missing");
                m.Online = new OnlineStatus(OnlineState.Unreachable, Message: "timed out");
            }), null),
            // round L1c2: the update area's stages and Settings > Updates
            ("09_update_available", Model(m => m.Update = new UpdateView(UpdateStage.Available,
                "ALPHA 0.8.1 (7c0d55e2) is available", "Faster loading on Track Packs courses; the podium online.",
                Action: UpdateAction.Install, ActionText: "Install update")), null),
            ("10_update_downloading", Model(m => m.Update = new UpdateView(UpdateStage.Downloading,
                "Downloading ALPHA 0.8.1 (7c0d55e2)", "ssx3-game-0.8.1-alpha+7c0d55e2.zip: 7.0 of 16.5 MB", 0.42)),
                null),
            ("11_update_installing", Model(m => m.Update = new UpdateView(UpdateStage.Installing,
                "Installing ALPHA 0.8.1 (7c0d55e2)", "Unpacking and checking 112 files.", 0.8)), null),
            ("12_update_failed", Model(m => m.Update = new UpdateView(UpdateStage.Failed, "The update failed",
                "ssx3-game-0.8.1-alpha+7c0d55e2.zip: 16512345 bytes with another SHA-256 than the signed manifest's; "
                + "deleted. The installed version is unchanged.", Action: UpdateAction.Retry,
                ActionText: "Try again")), null),
            ("13_update_repaired", Model(m => m.Update = new UpdateView(UpdateStage.Repaired, "Repaired",
                "2 files restored from the signed release; every file matches.", Action: UpdateAction.CheckNow,
                ActionText: "Check now")), null),
            ("14_files_problems", Model(m => m.Update = new UpdateView(UpdateStage.Problems, "2 files need repair",
                "Windows Security may have removed or changed ssx3.exe, SDL3.dll. Its Protection history names the "
                + "file and the detection. Repair downloads this release's files once.", Action: UpdateAction.Repair,
                ActionText: "Repair")), null),
            ("15_notice_files_changed", Model(m => m.Notice = Notice.FilesChanged(
                [new FileProblem("game", "ssx3.exe", true)], true)), null),
            ("16_settings_updates", Model(m => {
                m.UpdateSource = "ssx3-plus.example (alpha channel)";
                m.FilesState = "files OK";
            }), w => w.ShowScreen(Screen.Settings, updates: true)),
            // round L1d: the link screen's states (mockup 05), Home offering the link, Download access, Unlink
            ("17_link_code", Model(m => m.Link = new LinkView(LinkState.Code, "KMPT-RWXZ")),
                w => w.ShowScreen(Screen.Link)),
            ("18_link_waiting", Model(m => m.Link = new LinkView(LinkState.Code, "KMPT-RWXZ", Opened: true)),
                w => w.ShowScreen(Screen.Link)),
            ("19_link_linked", Model(m => {
                m.Link = new LinkView(LinkState.Linked, Pc: "PC 1a2b3c4d");
                m.LinkedPc = "PC 1a2b3c4d";
            }), w => w.ShowScreen(Screen.Link)),
            ("20_link_declined", Model(m => m.Link = new LinkView(LinkState.Declined)), w => w.ShowScreen(Screen.Link)),
            ("21_link_expired", Model(m => m.Link = new LinkView(LinkState.Expired)), w => w.ShowScreen(Screen.Link)),
            ("22_link_offline", Model(m => m.Link = new LinkView(LinkState.Offline,
                Detail: "Connection refused (ssx3-plus.example:443)")), w => w.ShowScreen(Screen.Link)),
            ("23_home_link_needed", Model(m => m.Update = new UpdateView(UpdateStage.Available,
                "ALPHA 0.8.1 (7c0d55e2) is available", "Link this PC to your account on the website to download it. "
                + "Play works as before.", Action: UpdateAction.Link, ActionText: "Link this PC")), null),
            ("24_settings_updates_linked", Model(m => {
                m.UpdateSource = "ssx3-plus.example (alpha channel)";
                m.FilesState = "files OK";
                m.LinkedPc = "PC 1a2b3c4d";
            }), w => w.ShowScreen(Screen.Settings, updates: true)),
            ("25_notice_unlink", Model(m => m.Notice = Notice.ConfirmUnlink("PC 1a2b3c4d")), null),
            ("26_notice_old_game", Model(m => m.Notice = Notice.OldGameFiles(
                ["ssx3.exe", "SOURCE_OFFER.txt", "prompts\\", "converter\\", "licenses\\"])), null),
            ("27_notice_old_game_left", Model(m => m.Notice = Notice.OldGameLeft(["ssx3.exe"])), null),
            ("28_notice_welcome", Model(m => m.Notice = Notice.EarlierKept()), null),
        };
        var got = await HeadlessApp.Session.Dispatch(() => {
            var hashes = new List<string>();
            foreach (var (name, model, act) in screens) {
                var w = Open(model, new Recorder());
                act?.Invoke(w);
                Tick();
                var frame = w.CaptureRenderedFrame() ?? throw new InvalidOperationException("nothing rendered");
                frame.Save(Path.Combine(shots, name + ".png"), PngBitmapEncoderOptions.Default);
                hashes.Add($"{name} {Hash(frame)}");
                w.Close();
            }
            return hashes;
        }, TestContext.Current.CancellationToken);

        // build.sh goldens names the source goldens.txt (the compiled source paths are mapped to /_/, PathMap)
        var goldens = Environment.GetEnvironmentVariable("SSX3PLUS_ACCEPT_GOLDENS");
        if (!string.IsNullOrEmpty(goldens)) {
            File.WriteAllLines(goldens, ["# The launcher's screens: NAME WIDTHxHEIGHT SHA-256 of the frame's "
                                         + "BGRA pixels (launcher/build.sh goldens)", .. got]);
            return;
        }
        var want = File.ReadAllLines(Path.Combine(AppContext.BaseDirectory, "goldens.txt"))
                       .Where(l => l.Length > 0 && l[0] != '#').ToArray();
        var differ = got.Where(g => !want.Contains(g)).Select(g => g.Split(' ')[0]).ToArray();
        Assert.True(differ.Length == 0 && want.Length == got.Count,
                    $"screens differ from goldens.txt: {string.Join(", ", differ)} (PNGs in {shots})");
    }

    [Fact]
    public async Task TheFocusPathsByPadAndKeyboard()
    {
        await HeadlessApp.Session.Dispatch(() => {
            // The pad's actions (PadInput turns SDL3's buttons into these)
            var r = new Recorder();
            var w = Open(Model(), r);
            var path = new List<string> { w.FocusedName };
            foreach (var a in new[] { PadAction.Down, PadAction.Right, PadAction.Right, PadAction.Right, PadAction.Up,
                                      PadAction.Settings, PadAction.Down, PadAction.Right, PadAction.TabRight,
                                      PadAction.Down, PadAction.Back, PadAction.Select }) {
                w.Do(a);
                Tick();
                path.Add(w.FocusedName);
            }
            Assert.Equal("PlayButton SettingsButton LogsButton QuitButton QuitButton PlayButton RowCheck RowWhile "
                         + "RowWhile RowSource RowCheckNow PlayButton PlayButton", string.Join(' ', path));
            Assert.Equal(["save True Minimize", "play"], r.Calls);
            w.Close();

            // The keyboard: the arrows, S, E, Esc, Enter
            r = new Recorder();
            w = Open(Model(), r);
            path = [w.FocusedName];
            foreach (var (k, pk) in new[] { (Key.Down, PhysicalKey.ArrowDown), (Key.Right, PhysicalKey.ArrowRight),
                                             (Key.Up, PhysicalKey.ArrowUp), (Key.S, PhysicalKey.S),
                                             (Key.Down, PhysicalKey.ArrowDown), (Key.Enter, PhysicalKey.Enter),
                                             (Key.E, PhysicalKey.E), (Key.Escape, PhysicalKey.Escape),
                                             (Key.Enter, PhysicalKey.Enter) }) {
                w.KeyPress(k, RawInputModifiers.None, pk, null);
                w.KeyRelease(k, RawInputModifiers.None, pk, null);
                Tick();
                path.Add(w.FocusedName);
            }
            Assert.Equal("PlayButton SettingsButton LogsButton PlayButton RowCheck RowWhile RowWhile RowSource "
                         + "PlayButton PlayButton", string.Join(' ', path));
            Assert.Equal(["save True Minimize", "play"], r.Calls);
            w.Close();

            // A notice keeps the focus among its buttons; Back closes it and PLAY has the focus again
            r = new Recorder();
            w = Open(Model(m => m.Notice = Notice.ForOutcome(GameOutcome.FromExitCode(unchecked((int)0xC0000005)))), r);
            path = [w.FocusedName];
            foreach (var a in new[] { PadAction.Right, PadAction.Up, PadAction.Down, PadAction.Left, PadAction.Select })
            {
                w.Do(a);
                Tick();
                path.Add(w.FocusedName);
            }
            Assert.Equal("Notice0 Notice1 Notice1 Notice1 Notice0 PlayButton", string.Join(' ', path));
            Assert.Equal([@"open C:\Users\Rider\AppData\Local\SSX3\crashes"], r.Calls);
            w.Close();

            // A game runs: PLAY is greyed and never takes the focus
            r = new Recorder();
            w = Open(Model(m => m.GameRunning = true), r);
            path = [w.FocusedName];
            foreach (var a in new[] { PadAction.Up, PadAction.Select }) {
                w.Do(a);
                Tick();
                path.Add(w.FocusedName);
            }
            Assert.Equal("SettingsButton SettingsButton RowCheck", string.Join(' ', path));
            Assert.Empty(r.Calls);
            w.Close();

            // Round L1d: Home's "Link this PC" opens the link screen and starts a link; Open the website, Install
            // from a file instead, Later; Back leaves too
            r = new Recorder();
            var lm = Model(m => m.Update = new UpdateView(UpdateStage.Available, "An update", "Link this PC.",
                                                          Action: UpdateAction.Link, ActionText: "Link this PC"));
            w = Open(lm, r);
            path = [w.FocusedName];
            w.Do(PadAction.Down);
            path.Add(w.FocusedName);
            w.Do(PadAction.Select);
            Tick();
            Assert.Equal(Screen.Link, w.CurrentScreen);
            lm.Link = new LinkView(LinkState.Code, "KMPT-RWXZ");
            w.Refresh();
            path.Add(w.FocusedName);
            foreach (var a in new[] { PadAction.Select, PadAction.Down, PadAction.Down, PadAction.Down, PadAction.Up,
                                      PadAction.Up, PadAction.Select }) {
                w.Do(a);
                Tick();
                path.Add(w.FocusedName);
            }
            Assert.Equal("PlayButton UpdateButton LinkPrimary LinkPrimary LinkFile LinkLater LinkLater LinkFile "
                         + "LinkPrimary LinkPrimary", string.Join(' ', path));
            Assert.Equal(["link", "open website", "open website"], r.Calls);
            w.Do(PadAction.Down);
            w.Do(PadAction.Select);                         // Install from a file instead: leaves, then the picker
            Tick();
            Assert.Equal(Screen.Home, w.CurrentScreen);
            Assert.Equal(["link", "open website", "open website", "leave link", "file"], r.Calls);
            lm.Link = LinkView.Idle;                        // as the session's LeaveLink leaves it
            w.ShowLink();
            lm.Link = new LinkView(LinkState.Expired);
            w.Refresh();
            Tick();
            Assert.Equal("LinkPrimary", w.FocusedName);
            w.Do(PadAction.Select);                         // Get a new code
            w.Do(PadAction.Back);                           // Later
            Tick();
            Assert.Equal(Screen.Home, w.CurrentScreen);
            Assert.Equal(["link", "open website", "open website", "leave link", "file", "link", "link", "leave link"],
                         r.Calls);
            w.Close();

            // Settings > Updates: Download access; linked, its Unlink asks first
            r = new Recorder();
            w = Open(Model(m => m.LinkedPc = "PC 1a2b3c4d"), r);
            w.ShowScreen(Screen.Settings, updates: true);
            path = [w.FocusedName];
            foreach (var a in new[] { PadAction.Down, PadAction.Down, PadAction.Down, PadAction.Select,
                                      PadAction.Select }) {
                w.Do(a);
                Tick();
                path.Add(w.FocusedName);
            }
            Assert.Equal("RowSource RowCheckNow RowVerify RowLink Notice0 RowSource", string.Join(' ', path));
            Assert.Equal(["unlink"], r.Calls);
            w.Close();

            // Back on Home quits; on "already open" the only button quits
            r = new Recorder();
            w = Open(Model(m => m.AlreadyOpen = true), r);
            Assert.Equal("AlreadyQuit", w.FocusedName);
            w.Do(PadAction.Select);
            w.Do(PadAction.Back);
            Assert.Equal(["quit", "quit"], r.Calls);
            w.Close();
        }, TestContext.Current.CancellationToken);
    }
}
