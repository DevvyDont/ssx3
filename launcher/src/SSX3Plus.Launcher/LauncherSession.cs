// The running launcher (DESIGN.md 5, 8.2): its install and data folders, the log, the per-install lock, the Show
// event, running.txt, the player's settings, the online status, and Play: the game started with the launcher's
// environment, its process held, the window hidden to the notification area (or minimized) while it runs and back
// with the outcome when it ends. Round L1d: the link screen's actions (DESIGN.md 2.4) and their test switches.
// Round L1b: the Track Packs work (Packs.cs) after the update work, Play stopping it first, the discs chosen or
// dropped, and the test switches of its shots. Round AV3: the online sign-in (HubSession: the device flow, the stored
// token, its renewals) and the game's sign-in channel at Play; while a game holds the channel, Quit hides the launcher
// to the notification area until the game closes (it renews the game's sign-in).
using System.ComponentModel;
using System.Diagnostics;
using Avalonia;
using Avalonia.Controls;
using Avalonia.Controls.ApplicationLifetimes;
using Avalonia.Platform;
using Avalonia.Platform.Storage;
using Avalonia.Threading;
using SSX3Plus.Core;
using SSX3Plus.Launcher.Pad;

namespace SSX3Plus.Launcher;

/// <summary>The launcher's state and its actions.</summary>
public sealed class LauncherSession : ILauncherActions, IDisposable
{
    readonly Options _o;
    readonly InstallLayout _layout;
    readonly LauncherLog _log;
    readonly InstallLock? _lock;
    readonly ShowSignal? _show;
    readonly Uri? _origin;
    readonly bool _testOrigin;
    readonly string _version;
    MainWindow? _w;
    IClassicDesktopStyleApplicationLifetime? _desktop;
    TrayIcon? _tray;
    GameRun? _game;
    PadInput? _pad;
    bool _firstFrame;
    readonly UpdateController _upd;
    readonly PacksController _packs;
    readonly object _settingsGate = new();
    bool _packsStarted, _quitting;
    // round AV3: the sign-in, a device flow running, the game's channel, a Quit waiting for the game's end
    readonly HubSession? _hub;
    readonly HttpClient? _hubHttp;
    CancellationTokenSource? _signInCts;
    GameChannel? _channel;
    bool _quitAfterGame;
    DispatcherTimer? _statusRetry;                  // round LC1: while SSX 3 Online can't be used
    bool _renewed;                                  // the stored sign-in was checked with the hub once (or is now)
    int _shotN;
    StartReport? _start;

    /// <summary>A second start that handed over to the first launcher: Main returns at once.</summary>
    public bool ExitNow { get; private set; }
    /// <summary>Main's exit code when <see cref="ExitNow"/> (a new launcher whose proof failed: 1).</summary>
    public int ExitCode { get; private set; }
    public ScreenModel Model { get; } = new();

    LauncherSession(Options o, string version)
    {
        _o = o;
        _version = version;
        var root = o.Install ?? InstallLayout.RootOfExeDir(AppContext.BaseDirectory);
        _layout = InstallLayout.ForRoot(root);
        _log = LauncherLog.Open(_layout.LogsDir, LogScrub.ForThisPlatform(), DateTime.Now);
        _log.Line($"SSX3+ Launcher {version} (pid {Environment.ProcessId}); install {_layout.Root} (id {_layout.Id})");
        _log.Line($"data: {_layout.Roaming}; {_layout.Local}");
        if (o.IsTest)
            _log.Line("test switches: " + string.Join(' ', o.TestSwitches));
        if (o.Ignored.Count > 0)
            _log.Line("ignored on the command line: " + string.Join(' ', o.Ignored));
        if (o.KeySelfTest) {                        // the download key's store (Windows: DPAPI), then the exit
            bool ok = KeyStores.SelfTest(_layout.KeyPath + ".selftest", _log.Line);
            ExitNow = true;
            ExitCode = ok ? 0 : 1;
            _upd = null!;                           // never used: Main returns at once
            _packs = null!;
            return;
        }

        // Round L1f: a test-keys build (never released: release.sh refuses it) in a test run takes SSX3PLUS_ORIGIN
        // over its compiled-in origin, so the release's dry run can link and update against a local website.
        string? envOrigin = Environment.GetEnvironmentVariable("SSX3PLUS_ORIGIN");
        _testOrigin = Program.KeysKind == "test" && Environment.GetEnvironmentVariable("SSX3PLUS_TEST") == "1"
                      && !string.IsNullOrEmpty(envOrigin) && Program.CompiledOrigin.Length > 0;
        _origin = StatusClient.ResolveOrigin(_testOrigin ? null : Program.CompiledOrigin, envOrigin);
        _upd = new UpdateController(_layout, _log, Model, o, version, _origin, Refresh, Quit,
                                    () => Model.GameRunning);
        _upd.LinkFinished += OnLinkFinished;
        _packs = new PacksController(_layout, _log, Model, o, Refresh, () => Model.Settings, SavePackSettings,
                                     () => Model.GameRunning || GameGuard.AnyRunning(_layout));
        _packs.NoticeAsked += n => Dispatcher.UIThread.Post(() => {
            Model.Notice = n;
            Refresh();
            _w?.FocusFirst();
        });
        _packs.Milestone += OnPacksMilestone;
        _packs.WorkEnded += QuitIfIdle;
        Model.PacksDir = _layout.PacksDir;

        // The new launcher of a self-update (DESIGN.md 2.6 step 5): its proof before the event, then the lock the
        // old one frees as it exits, then the commit.
        if (o.Updated is int n) {
            _upd.U.Start(false, readOnly: true);
            var why = _upd.S.Prove(n, _upd.FetchForProof());
            _upd.U.Fault?.Invoke("new-proof");
            _upd.U.Fault?.Invoke("new-hang");
            if (why is not null) {
                _log.Line($"self-update: this launcher's proof failed: {why}; exiting (the old launcher restores itself)");
                ExitNow = true;
                ExitCode = 1;
                return;
            }
            _log.Line($"self-update: proven; the event {ProcessHandover.EventName(_layout.Id, n)} "
                      + (ProcessHandover.Signal(_layout.Id, n) ? "set" : "not found (the old launcher is gone)"));
            _lock = InstallLock.TryAcquire(_layout.LockPath, TimeSpan.FromSeconds(10));
            if (_lock is null) {
                _log.Line("self-update: launcher.lock still held after 10 s: the next start finishes the update");
                ExitNow = true;
                ExitCode = 1;
                return;
            }
            _upd.U.Fault?.Invoke("new-locked");
            if (Journal.Read(_layout.JournalPath) is { } j && j.N == n)
                _upd.S.Commit(j);
        }

        // One launcher per install (DESIGN.md 5.2): a second start shows the first one's window and exits.
        _lock ??= InstallLock.TryAcquire(_layout.LockPath, TimeSpan.Zero);
        if (_lock is null && ShowSignal.TrySignal(_layout.Id)) {
            _log.Line("already open: the launcher holding this install was asked to show its window; exiting");
            ExitNow = true;
            return;
        }
        _lock ??= InstallLock.TryAcquire(_layout.LockPath, TimeSpan.FromSeconds(2));
        if (_lock is null && ShowSignal.TrySignal(_layout.Id)) {
            _log.Line("already open (after 2 s): the first launcher was asked to show its window; exiting");
            ExitNow = true;
            return;
        }
        if (_lock is null) {
            _log.Line("already open elsewhere: launcher.lock is held and no launcher of this session answers");
            Model.AlreadyOpen = true;
        } else {
            _show = ShowSignal.Create(_layout.Id, () => Dispatcher.UIThread.Post(BringForward));
            bool unclean = RunningMarker.Begin(_layout.RunningPath, DateTime.Now);
            if (unclean)
                _log.Line("running.txt was left behind: the last launcher ended uncleanly (every file is checked)");
            // a self-update cut short (DESIGN.md 2.6 step 8): finished, or the files moved back
            if (File.Exists(_layout.JournalPath)) {
                _upd.U.Start(false, readOnly: true);
                var rec = _upd.S.Recover(_upd.FetchForProof());
                _log.Line($"self-update: recovery at the start: {rec}");
                // run as README.txt says as launcher\bin\SSX3Plus.exe (the root exe gone; round LT): the files are
                // back, and the root exe starts the restored launcher (this process runs from moved files)
                if (rec == RecoverResult.RevertedRestart
                    || (rec is RecoverResult.Reverted or RecoverResult.Finished && !_upd.S.RunsFromRoot)) {
                    RestartRootExe();
                    ExitNow = true;
                    return;
                }
            }
            _start = _upd.U.Start(unclean);
        }

        Model.LauncherVersion = version;
        Model.InstallDir = _layout.Root;
        Model.RoamingDir = _layout.Roaming;
        Model.LogsDir = _layout.LogsDir;
        Model.CrashDir = _layout.CrashDir;
        try {
            Model.Settings = LauncherSettings.Read(_layout.SettingsPath);
        } catch (MalformedFileException e) {
            _log.Line($"launcher.ini: {e.Message}; the defaults are used until Settings writes it again");
        }
        Model.Installed = Installed.Read(_layout);
        Model.UpdateSource = "";
        if (_origin is not null) {                  // round AV3: the online sign-in is the launcher's
            _hubHttp = StatusClient.NewClient(version);
            _hub = new HubSession(new HttpHubAuthApi(_hubHttp, _origin, () => Model.Installed.State?.Game ?? ""),
                                  SessionStores.ForThisPlatform(SignInNames.SaveRoot()), SignInNames.Service(_origin),
                                  _log.Line);
            _hub.Changed += v => Dispatcher.UIThread.Post(() => OnSignIn(v));
            Model.SignIn = _hub.FromStore();
            _log.Line($"sign-in: {(Model.SignIn.State == SignInState.SignedIn ? "one stored" : "none")} "
                      + $"({_hub.Store.Describe})");
        }
        _log.Line(Model.Installed.Status == InstallStatus.Ready
            ? $"installed: {Model.Installed.State!.Game} ({Model.Installed.Label}), channel "
              + $"{Model.Installed.State.Channel}, seq {Model.Installed.State.Seq}"
            : $"not ready: {Model.Installed.Status}: {Model.Installed.Problem}");
        _log.Line(_origin is null ? "online status: no origin (development builds: SSX3PLUS_ORIGIN)"
                  : _testOrigin ? "online status: SSX3PLUS_ORIGIN over the compiled-in origin (a test-keys build in "
                                  + "a test run)"
                  : Program.CompiledOrigin.Length > 0 ? "online status: the compiled-in origin"
                                                      : "online status: SSX3PLUS_ORIGIN");

        // Round L1f (DESIGN.md 3.2): a tester coming from 0.7.x. Its files unzipped over this folder are offered for
        // deletion; on the first start of an install elsewhere, the welcome notice says the old folder can go.
        if (_lock is not null) {
            var old = OldGame.Find(_layout);
            if (old.Count > 0) {
                _log.Line($"old game: 0.7.x files at the root ({string.Join(", ", old)}): offered for deletion");
                Model.Notice = Notice.OldGameFiles(old);
            } else if (_upd.U.Seeded && OldGame.HasEarlierData(_layout)) {
                _log.Line("old game: the first start on a PC where an earlier version was played: the welcome notice");
                Model.Notice = Notice.EarlierKept();
            }
        }
    }

    /// <summary>The 0.7.x files at the root deleted (the notice's Delete old files).</summary>
    public void DeleteOldGame()
    {
        _log.Line("old game: the player chose Delete old files");
        var left = OldGame.Delete(_layout, _log.Line);
        _log.Line(left.Count == 0 ? "old game: its files are deleted" : $"old game: {left.Count} not deleted");
        if (left.Count > 0)
            Model.Notice = Notice.OldGameLeft(left);
        Refresh();
        _w?.FocusFirst();
    }

    // --notice-first: the start's notice's first button, as a player would press it
    void NoticeFirstTest()
    {
        if (!_o.NoticeFirst || Model.Notice is not { } n)
            return;
        _log.Line($"test: --notice-first: \"{n.Title}\": {n.Buttons[0].Text}");
        Model.Notice = null;
        Refresh();
        if (n.Buttons[0].Action == NoticeAction.DeleteOldGame)
            DeleteOldGame();
    }

    public static LauncherSession Start(Options o, string version) => new(o, version);

    /// <summary>The main window, with the session's model and actions (App's framework init).</summary>
    public MainWindow CreateWindow(IClassicDesktopStyleApplicationLifetime desktop)
    {
        _desktop = desktop;
        var w = _w = new MainWindow(Model, this);
        if (_o.Size is { } size)
            (w.MinWidth, w.MinHeight, w.Width, w.Height) = (0, 0, size.Width, size.Height);
        else
            w.FitToScreen();
        if (_o.Background) {
            w.WindowStartupLocation = WindowStartupLocation.Manual;
            w.Position = new PixelPoint(-4000, -4000);
            w.ShowActivated = false;
            w.ShowInTaskbar = false;
        }
        w.Opened += (_, _) => {
            w.FocusFirst();
            w.RequestAnimationFrame(_ => FirstFrame());
        };
        w.Closed += (_, _) => _log.Line("the window closed");
        w.Closing += (_, e) => {                    // a conversion stops cleanly first (the rest next time)
            if ((_packs.Busy || _channel is not null && Model.GameRunning) && !_quitting) {
                e.Cancel = true;
                Quit();
            }
        };
        _ = RefreshStatusAsync();
        _ = CheckSignInAsync();
        return w;
    }

    // Round AV3: the stored sign-in checked (and its name) at the start; round LC1: and, when the hub wasn't reached
    // then, once it is (a sign-in that ended meanwhile shows as "Not signed in" before Play, not in the game)
    async Task CheckSignInAsync()
    {
        if (_renewed || _hub?.View.State != SignInState.SignedIn)
            return;
        _renewed = true;
        _renewed = (await _hub.RenewAsync(false)).Status != 0;
    }

    void FirstFrame()
    {
        if (_firstFrame || _w is null)
            return;
        _firstFrame = true;
        _log.Line($"first frame: {Program.SinceProcessStart():F0} ms after the process started; focus "
                  + $"{_w.FocusedName}; working set {Environment.WorkingSet / 1048576} MB");
        _log.Line(FormattableString.Invariant(
            $"window: {_w.ClientSize.Width:F0} x {_w.ClientSize.Height:F0} at {_w.RenderScaling * 100:F0} %"));
        _w.PromptsSetting = PadPrompts.OfSetting(GameSettings.Read(SignInNames.SaveRoot(), "button_prompts"));
        _pad = new PadInput(() => _w.IsActive, _w.DoPad, _log.Line, _w.PadGone,
                            virtualOnly: _o.PadSelfTest || _o.Background);
        if (_o.Screen is { } screen)
            _w.ShowScreen(screen < 0 ? Screen.Home : Screen.Settings, Math.Max(screen, 0));
        if (_start is not null && !_o.PadSelfTest && !_o.AutoPlay) {
            _upd.Idle = OnUpdatesIdle;
            _upd.BeforeGameChange = () => _packs.BeforePlayAsync("an update");
            foreach (var (key, path) in _o.ChooseDiscs)          // --choose-disc: as the file dialog would
                _ = _packs.ChooseAsync(key, path);
            _upd.AfterStart(_start);
        }
        if (_o.Link)
            LinkTest();
        else if (_o.SignIn)                         // round AV3
            StartSignIn(_o.ThenPlay);
        else if (_o.SignOut)
            _ = SignOutTest();
        else if (_o.Unlink)
            _ = UnlinkTest();
        else if (_o.PadSelfTest)
            _ = PadSelfTest();
        else if (_o.AutoPlay)
            Play();
        else if (_o.ShotPath is not null && !_o.ExitAfterGame)
            DispatcherTimer.RunOnce(() => { ShotNow(); NoticeFirstTest(); if (_o.Exit) Quit(); },
                                    TimeSpan.FromMilliseconds(_o.ShotAfterMs));
        else
            NoticeFirstTest();
        if (_o.HoldMs > 0)
            DispatcherTimer.RunOnce(() => { _log.Line("test: --hold ended"); Quit(); },
                                    TimeSpan.FromMilliseconds(_o.HoldMs));
    }

    void ShotNow()
    {
        if (_o.ShotPath is { } p && _w is not null) {
            _w.Shot(p);
            _log.Line($"test: shot {Path.GetFileName(p)}");
        }
    }

    // A second start of this install set the Show event (DESIGN.md 5.2).
    void BringForward()
    {
        _log.Line("show: a second start asked for the window");
        if (_w is null)
            return;
        _w.Show();
        if (_w.WindowState == WindowState.Minimized)
            _w.WindowState = WindowState.Normal;
        if (!_o.Background)
            _w.Activate();
    }

    /// <summary>Home's Try again: the online status asked for again.</summary>
    public void RetryStatus()
    {
        _log.Line("online status: the player chose Try again");
        _ = RefreshStatusAsync();
    }

    // quiet: a retry by itself, every minute while SSX 3 Online isn't reached or is in maintenance (round LC1): the
    // screen keeps what it says meanwhile
    async Task RefreshStatusAsync(bool quiet = false)
    {
        var inst = Model.Installed;
        if (_origin is null || inst.State is null) {
            Model.Online = new OnlineStatus(OnlineState.NotConfigured);
            _w?.Refresh();
            return;
        }
        if (!quiet) {
            Model.Online = new OnlineStatus(OnlineState.Checking);
            _w?.Refresh();
        }
        using var http = StatusClient.NewClient(_version);
        var st = await StatusClient.FetchAsync(http, _origin, inst.State.Game, CancellationToken.None);
        var counts = st.State == OnlineState.Open ? $", {st.Riders} riders, {st.Races} races" : "";
        if (!quiet || st.State != Model.Online.State)
            _log.Line($"online status: {st.State}{counts}"
                      + (st.State == OnlineState.Unreachable ? $" ({st.Message})" : ""));
        Dispatcher.UIThread.Post(() => {
            Model.Online = st;
            _w?.Refresh();
            if (st.State != OnlineState.Unreachable)
                _ = CheckSignInAsync();
            _statusRetry ??= new DispatcherTimer(TimeSpan.FromSeconds(60), DispatcherPriority.Background, (_, _) => {
                if (!Model.GameRunning)
                    _ = RefreshStatusAsync(quiet: true);
            });
            _statusRetry.IsEnabled = st.State is OnlineState.Unreachable or OnlineState.Maintenance;
        });
    }

    /// <summary>Play (DESIGN.md 5.1): game\&lt;id&gt;\ssx3.exe from state.txt, not suspended, the launcher's
    /// environment plus SSX3_LAUNCHER and SSX3_CRASH_DIR, its process held until it ends.</summary>
    public void Play() => Play(false);

    void Play(bool afterPacks)
    {
        if (Model.GameRunning || Model.AlreadyOpen)
            return;
        if (Model.Update.Busy)
            return;
        if (_packs.Busy && !afterPacks) {           // Play now: the conversion or the pictures stop first
            _ = PlayAfterPacksAsync();
            return;
        }
        var inst = Model.Installed = Installed.Read(_layout);
        if (inst.Status != InstallStatus.Ready) {
            _log.Line($"play: not ready: {inst.Problem}");
            Model.Notice = Notice.NotReady(inst);
            Refresh();
            return;
        }
        // DESIGN.md 6.1: ssx3.exe and its SDL3.dll against the stored, verified manifest at each Play
        var sw = Stopwatch.StartNew();
        var changed = _upd.U.PlayCheck();
        _log.Line($"play: checked ssx3.exe and SDL3.dll in {sw.ElapsedMilliseconds} ms: "
                  + (changed.Count == 0 ? "OK" : string.Join(", ", changed)));
        if (changed.Count > 0) {
            Model.Notice = Notice.FilesChanged(changed, !_upd.U.RepairedAlready);
            Refresh();
            return;
        }
        var channel = _hub is null ? null : new GameChannel();
        try {
            _game = GameRun.Start(inst.Exe!, _version, _layout.CrashDir, channel);
        } catch (Exception e) when (e is Win32Exception or IOException or InvalidOperationException) {
            channel?.Dispose();
            _log.Line($"play: the game did not start: {e.Message}");
            Model.Notice = Notice.StartFailed(e.Message);
            Refresh();
            return;
        }
        if (channel is not null) {                  // round AV3: the game's sign-in, answered until it closes
            _channel = channel;
            var hub = _hub!;
            _ = Task.Run(() => channel.ServeAsync(l => ChannelProtocol.AnswerAsync(l, hub, _log.Line), _log.Line));
            _log.Line("play: the game's sign-in channel is open");
        }
        _log.Line($"play: started game\\{inst.State!.Game}\\ssx3.exe, pid {_game.ProcessId} (SSX3_LAUNCHER={_version}, "
                  + $"SSX3_CRASH_DIR={_layout.CrashDir})");
        Model.GameRunning = true;
        Model.Notice = null;
        Refresh();
        _log.Line($"play: PLAY is {(_w?.PlayButton.IsEnabled == false ? "greyed" : "enabled")} while the game runs");
        _ = WaitForGame(_game);
        if (_o.QuitAfterStart) {
            _log.Line("test: --quit-after-start: the launcher closes, the game keeps running");
            Quit();
            return;
        }
        WhileGameRuns(true);
    }

    async Task PlayAfterPacksAsync()
    {
        _log.Line("play: the Track Packs work stops first (the rest next time)");
        await _packs.BeforePlayAsync("Play");
        Dispatcher.UIThread.Post(() => Play(true));
    }

    async Task WaitForGame(GameRun run)
    {
        var outcome = await run.WaitAsync();
        Dispatcher.UIThread.Post(() => {
            _log.Line($"play: the game ended: {outcome.Kind}, code {outcome.CodeText}"
                      + (outcome.CrashName is null ? "" : $" ({outcome.CrashName})"));
            run.Dispose();
            _game = null;
            _channel?.Dispose();
            _channel = null;
            Model.GameRunning = false;
            if (_hub is not null)
                Model.SignIn = _hub.FromStore();    // the game may have signed out, or its sign-in ended
            if (_quitAfterGame) {
                _log.Line("play: the game closed: the launcher quits as asked");
                Quit();
                return;
            }
            Model.Notice = Notice.ForOutcome(outcome);
            if (_w is not null)                     // (the player may have changed the game's Button prompts)
                _w.PromptsSetting = PadPrompts.OfSetting(GameSettings.Read(SignInNames.SaveRoot(), "button_prompts"));
            WhileGameRuns(false);
            if (outcome.Kind == GameEnd.UpdateRequested)
                _upd.Act(UpdateAction.CheckNow);
            _packs.Load();
            Refresh();
            _w?.FocusFirst();
            _ = RefreshStatusAsync();
            if (_o.ExitAfterGame)
                DispatcherTimer.RunOnce(() => { ShotNow(); Quit(); }, TimeSpan.FromMilliseconds(500));
        });
    }

    // While the game runs the window hides to the notification area (or minimizes: Settings > General), and comes
    // back when it ends (DESIGN.md 5.3).
    void WhileGameRuns(bool running)
    {
        if (_w is null)
            return;
        if (running) {
            if (Model.Settings.WhilePlaying == WhilePlaying.Minimize) {
                _w.WindowState = WindowState.Minimized;
                _log.Line("while playing: minimized");
                return;
            }
            ShowTray();
            _w.Hide();
            _log.Line("while playing: hidden to the notification area"
                      + (_o.Background ? " (a test run: no icon)" : ""));
            return;
        }
        if (_tray is not null)
            _tray.IsVisible = false;
        _w.Show();
        if (_w.WindowState == WindowState.Minimized)
            _w.WindowState = WindowState.Normal;
        if (!_o.Background)
            _w.Activate();
    }

    /// <summary>The icon in the notification area while the window hides; none in a test run (--background: the window
    /// is off screen and nothing of a test may show on the desktop).</summary>
    void ShowTray()
    {
        if (!_o.Background)
            Tray().IsVisible = true;
    }

    TrayIcon Tray()
    {
        if (_tray is not null)
            return _tray;
        _tray = new TrayIcon {
            Icon = new WindowIcon(AssetLoader.Open(new Uri("avares://SSX3Plus/Assets/Brand/ssx3plus.ico"))),
            ToolTipText = "SSX3+ Launcher: SSX 3 is running",
        };
        _tray.Clicked += (_, _) => { _w?.Show(); _w?.Activate(); };
        if (Application.Current is { } app)
            TrayIcon.SetIcons(app, [_tray]);
        return _tray;
    }

    void Refresh() => _w?.Refresh();

    public void Quit()
    {
        if (_packs?.Busy == true && !_quitting) {   // a conversion stops cleanly (the rest next time)
            _quitting = true;
            _log.Line("quit: the Track Packs work stops first");
            _ = Task.Run(async () => {
                await _packs.BeforePlayAsync("Quit");
                Dispatcher.UIThread.Post(Quit);
            });
            return;
        }
        if (Model.GameRunning && _channel is not null && !_quitAfterGame) {
            // round AV3: the game's sign-in renews through this launcher: it stays, hidden, until the game closes
            _quitAfterGame = true;
            _log.Line("quit (the game keeps running): the launcher stays in the notification area until SSX 3 closes "
                      + "(it renews the game's online sign-in)");
            ShowTray();
            _w?.Hide();
            return;
        }
        _quitting = true;
        _log.Line(Model.GameRunning ? "quit (the game keeps running)" : "quit");
        if (_desktop is not null)
            _desktop.Shutdown();
        else
            _w?.Close();
    }

    public void OpenFolder(string path)
    {
        try {
            Directory.CreateDirectory(path);
        } catch (IOException) {
        } catch (UnauthorizedAccessException) {
        }
        if (_o.IsTest) {
            _log.Line($"open folder: {path} (a test run: not opened)");
            return;
        }
        _log.Line($"open folder: {path}");
        try {
            var psi = OperatingSystem.IsWindows() ? new ProcessStartInfo(path) { UseShellExecute = true }
                                                  : new ProcessStartInfo("xdg-open") { ArgumentList = { path } };
            Process.Start(psi)?.Dispose();
        } catch (Exception e) when (e is Win32Exception or InvalidOperationException) {
            _log.Line($"open folder: {e.Message}");
        }
    }

    public void Update(UpdateAction action)
    {
        _log.Line($"updates: the player chose {action}");
        _upd.Act(action);
    }

    public void VerifyFiles()
    {
        _log.Line("updates: the player chose Verify files");
        _upd.Verify();
    }

    public async void InstallFromFile()
    {
        if (_w?.StorageProvider is not { } sp)
            return;
        var files = await sp.OpenFilePickerAsync(new Avalonia.Platform.Storage.FilePickerOpenOptions {
            Title = "Install from a file: the release zip from the website",
            AllowMultiple = false,
            FileTypeFilter = [new("Release zip") { Patterns = ["ssx3-*.zip"] }],
        });
        if (files.Count == 1 && files[0].TryGetLocalPath() is { } path) {
            _log.Line($"updates: install from a file: {Path.GetFileName(path)}");
            await _upd.FromFileAsync(path);
        }
    }

    // After a failed self-update's restore by the new launcher itself: the old launcher, back at the root, starts.
    void RestartRootExe()
    {
        try {
            var psi = new ProcessStartInfo(_layout.ExePath) { UseShellExecute = false, WorkingDirectory = _layout.Root };
            if (_o.Install is { } dir) {
                psi.ArgumentList.Add("--install");
                psi.ArgumentList.Add(dir);
            }
            foreach (var (on, arg) in new[] { (_o.Background, "--background"), (_o.ExitWhenIdle, "--exit-when-idle"),
                                              (_o.NoAuto, "--no-auto") })
                if (on)
                    psi.ArgumentList.Add(arg);                // test switches (ignored without SSX3PLUS_TEST)
            Process.Start(psi)?.Dispose();
            _log.Line("self-update: the restored launcher started");
        } catch (Exception e) when (e is Win32Exception or InvalidOperationException) {
            _log.Line($"self-update: the restored launcher didn't start: {e.Message}");
        }
    }

    // ---- the link (round L1d) -------------------------------------------------------------------------------------

    public void StartLink()
    {
        _log.Line("link: a new link asked for");
        _upd.StartLink();
    }

    public void OpenLinkPage() => _upd.OpenLinkPage();

    public void LeaveLink() => _upd.LeaveLink();

    // ---- the online sign-in (round AV3) ----------------------------------------------------------------------------

    void OnSignIn(SignInView v)
    {
        var was = Model.SignIn;
        Model.SignIn = v;
        if (v.State == SignInState.SignedIn && was.State != SignInState.SignedIn && !Model.Settings.AskSignIn)
            SaveSettings(Model.Settings with { AskSignIn = true });     // round LC1: signed out again later: asks again
        if (v.State == SignInState.Code && was.State != SignInState.Code)
            OpenSignInPage();                       // the browser opens the page once per code
        Refresh();
        if (was.Running && v.State == SignInState.SignedIn && Model.SignInThenPlay) {
            Model.SignInThenPlay = false;           // round LC1: signed in for Play: the game starts, or its notice why
            _log.Line("sign-in: signed in for Play: the game starts");
            if (Model.Update.Busy) {
                Model.Notice = Notice.PlayWaits();
                Refresh();
            } else {
                Play();
            }
        }
        if (_o.SignIn && was.Running && !v.Running && !(_o.ThenPlay && v.State == SignInState.SignedIn)) {
            _log.Line($"test: --sign-in ended: {v.State}{(v.Name.Length > 0 ? " (a rider name)" : "")}"
                      + (v.Detail.Length > 0 ? $": {v.Detail}" : ""));
            DispatcherTimer.RunOnce(() => { ShotNow(); Quit(); }, TimeSpan.FromMilliseconds(300));
        }
    }

    async Task SignOutTest()
    {
        if (_hub is null) {
            _log.Line("test: --sign-out: no origin");
            Quit();
            return;
        }
        var r = await _hub.SignOutAsync();
        _log.Line($"test: --sign-out ended (the hub said {r.Status})");
        Dispatcher.UIThread.Post(Quit);
    }

    public void StartSignIn(bool thenPlay)
    {
        if (_hub is null || _hub.View.Running)
            return;
        Model.SignInThenPlay = thenPlay;
        _log.Line("sign-in: the player chose Sign in" + (thenPlay ? " (at Play)" : ""));
        _signInCts?.Dispose();
        var cts = _signInCts = new CancellationTokenSource();
        _ = _hub.SignInAsync(cts.Token);
    }

    /// <summary>The hub's sign-in page with the code: on the launcher's origin only; a test run opens it only through
    /// SSX3PLUS_TEST_BROWSER, never the player's browser. The log never names the code.</summary>
    public void OpenSignInPage()
    {
        if (_hub?.Page is not { } page || _origin is null
            || page.GetLeftPart(UriPartial.Authority) != _origin.GetLeftPart(UriPartial.Authority))
            return;
        try {
            if (_o.IsTest) {
                var browser = Environment.GetEnvironmentVariable("SSX3PLUS_TEST_BROWSER");
                if (!string.IsNullOrEmpty(browser) && File.Exists(browser)) {
                    var psi = new ProcessStartInfo(browser) { UseShellExecute = false };
                    psi.ArgumentList.Add(page.AbsoluteUri);
                    Process.Start(psi)?.Dispose();
                }
                _log.Line("sign-in: the page " + (string.IsNullOrEmpty(browser) ? "(a test run: no browser opened)"
                                                                                : "opened in the test's browser"));
            } else {
                Process.Start(new ProcessStartInfo(page.AbsoluteUri) { UseShellExecute = true })?.Dispose();
                _log.Line("sign-in: the page opened in the default browser");
            }
            _hub.MarkOpened();
        } catch (Exception x) when (x is Win32Exception or InvalidOperationException) {
            _log.Line($"sign-in: the browser didn't open ({x.Message})");
        }
    }

    public void CancelSignIn()
    {
        _log.Line("sign-in: the player chose Cancel");
        _signInCts?.Cancel();
    }

    public void SignOut()
    {
        if (_hub is null)
            return;
        _log.Line("sign-in: the player chose Sign out");
        _ = _hub.SignOutAsync();
    }

    public async void Unlink()
    {
        _log.Line("unlink: the player chose Unlink this PC");
        var n = await _upd.UnlinkAsync();
        Model.Notice = n;
        Refresh();
        _w?.FocusFirst();
    }

    // --link: the link screen; the website opened once the code shows; a shot at each state (PATH -> PATH_<state>.png)
    void LinkTest()
    {
        if (_w is null)
            return;
        LinkState last = LinkState.Idle;
        _w.ShowLink();
        DispatcherTimer.Run(() => {
            var v = Model.Link;
            if (v.State != last) {
                last = v.State;
                if (_o.ShotPath is { } p)
                    LinkShot(p, v.State.ToString().ToLowerInvariant());
                if (v.State == LinkState.Code && !v.Opened) {
                    OpenLinkPage();
                    DispatcherTimer.RunOnce(() => LinkShot(_o.ShotPath, "waiting"), TimeSpan.FromMilliseconds(300));
                }
            }
            return v.Running || v.State == LinkState.Idle;
        }, TimeSpan.FromMilliseconds(100));
    }

    void LinkShot(string? path, string state)
    {
        if (path is null || _w is null)
            return;
        var p = Path.Combine(Path.GetDirectoryName(Path.GetFullPath(path))!,
                             Path.GetFileNameWithoutExtension(path) + "_" + state + ".png");
        _w.Shot(p);
        _log.Line($"test: shot {Path.GetFileName(p)}");
    }

    void OnLinkFinished(LinkView v)
    {
        _log.Line($"link: ended: {v.State}");
        if (_o.Link && _o.ExitWhenIdle)
            DispatcherTimer.RunOnce(Quit, TimeSpan.FromMilliseconds(600));
    }

    // --unlink: Settings > Updates' Unlink without its notice; then the outcome's notice, a shot, the end
    async Task UnlinkTest()
    {
        if (_w is null)
            return;
        _w.ShowScreen(Screen.Settings, SettingsTab.Updates);
        var n = await _upd.UnlinkAsync();
        Model.Notice = n;
        Refresh();
        _log.Line($"test: unlink: {n.Title}");
        await Task.Delay(300);
        ShotNow();
        if (_o.ExitWhenIdle)
            Quit();
    }

    // ---- the Track Packs (round L1b) ------------------------------------------------------------------------------

    // the update work is idle: the pack work starts (again after an update changed the game), else the idle quit
    void OnUpdatesIdle()
    {
        if (_quitting || _lock is null)
            return;
        var game = Installed.Read(_layout).State?.Game ?? "";
        if (!_packsStarted || (game != _packs.GameId && !_packs.Busy)) {
            _packsStarted = true;
            Model.Installed = Installed.Read(_layout);
            _ = _packs.AfterStartAsync();
            return;
        }
        QuitIfIdle();
    }

    // --exit-when-idle: the launcher quits once the update and the pack work are both idle
    void QuitIfIdle()
    {
        if (_o.ExitWhenIdle && !_o.LinkTest && !_packs.Busy && !Model.Update.Busy && _packsStarted && !_quitting)
            DispatcherTimer.RunOnce(() => {
                if (!_packs.Busy && !Model.Update.Busy)
                    Quit();
            }, TimeSpan.FromMilliseconds(_o.ShotsDir is null ? 400 : 2500));
    }

    // --shots DIR: a shot at each milestone of the pack work; at its end Settings > Games too;
    // --play-now-at N: Play pressed as course N starts converting
    void OnPacksMilestone(string name)
    {
        _log.Line($"packs: milestone {name}");
        if (name == "play-now") {
            Play();
            return;
        }
        if (_o.ShotsDir is not { } dir || _w is null)
            return;
        DispatcherTimer.RunOnce(() => PacksShot(dir, name), TimeSpan.FromMilliseconds(350));
        if (name == "done" && !Model.GameRunning) {
            DispatcherTimer.RunOnce(() => _w.ShowScreen(Screen.Settings, SettingsTab.Games),
                                    TimeSpan.FromMilliseconds(700));
            DispatcherTimer.RunOnce(() => PacksShot(dir, "settings_games"), TimeSpan.FromMilliseconds(1100));
            DispatcherTimer.RunOnce(() => _w.ShowScreen(Screen.Home), TimeSpan.FromMilliseconds(1400));
        }
    }

    void PacksShot(string dir, string name)
    {
        if (_w is null)
            return;
        Directory.CreateDirectory(dir);
        var p = Path.Combine(dir, $"{++_shotN:00}_{name}.png");
        _w.Shot(p);
        _log.Line($"test: shot {Path.GetFileName(p)}");
    }

    void SavePackSettings(LauncherSettings s)
    {
        lock (_settingsGate) {
            Model.Settings = s;
            try {
                s.Write(_layout.SettingsPath);
            } catch (Exception e) when (e is IOException or UnauthorizedAccessException) {
                _log.Line($"settings: not saved: {e.Message}");
            }
        }
    }

    public void PackAction(PackDef pack, PackDo what)
    {
        _log.Line($"packs: the player chose {what} for {pack.Name}");
        if (what == PackDo.Remove)
            _ = _packs.RemoveAsync(pack);
        else
            _packs.Convert([pack], thenPictures: !_o.NoPictures);
    }

    public void FinishNextTime()
    {
        _log.Line("packs: the player chose Finish next time");
        _ = _packs.FinishNextTimeAsync();
    }

    public async void ChooseDisc(string key)
    {
        if (_w?.StorageProvider is not { } sp)
            return;
        string what = key == "iso" ? "SSX 3 (USA)" : PackDef.ById(key)?.Name + " (USA)";
        var files = await sp.OpenFilePickerAsync(new FilePickerOpenOptions {
            Title = $"Your {what} disc image",
            AllowMultiple = false,
            FileTypeFilter = [new("Disc images") { Patterns = ["*.iso", "*.bin", "*.cue", "*.img"] },
                              new("All files") { Patterns = ["*"] }],
        });
        if (files.Count == 1 && files[0].TryGetLocalPath() is { } path)
            await _packs.ChooseAsync(key, path);
    }

    public void DropDisc(string path)
    {
        _log.Line("discs: a file dropped on the window");
        _ = _packs.ChooseAsync(null, path);
    }

    public void SearchDiscs()
    {
        _log.Line("discs: the player chose Find my discs");
        _ = _packs.FindAsync();
    }

    public void FirstRunAnswer(bool now) => _packs.Offer(now);

    public void MakePictures()
    {
        _log.Line("packs: the player chose Make now (the course pictures)");
        _packs.MakePictures();
    }

    public void SaveSettings(LauncherSettings settings)
    {
        Model.Settings = settings;
        try {
            settings.Write(_layout.SettingsPath);
            _log.Line($"settings: check_updates={(settings.CheckUpdates ? 1 : 0)}, "
                      + $"while_playing={settings.WhilePlaying}, ask_sign_in={(settings.AskSignIn ? 1 : 0)}");
        } catch (Exception e) when (e is IOException or UnauthorizedAccessException) {
            _log.Line($"settings: not saved: {e.Message}");
        }
    }

    // The self-test (DESIGN.md 8.2 test 4; round LC1): SDL3 virtual gamepads, no real controller opened. An Xbox one:
    // a press while the window is not active (the test window never is) leaves the focus and the bottom bar alone; then,
    // the focus rule lifted, D-pad down and right move the focus and the bar shows its buttons. Then a PlayStation 5, a
    // PlayStation 4 and a Switch one, each plugged in beside the others: nothing changes until it is used, then the bar
    // shows its own. The one in use goes away: the bar goes; the Xbox one, still there, brings it back when used; the
    // mouse's turn (InputMode) hides it.
    async Task PadSelfTest()
    {
        if (_pad is not { Available: true } pad || _w is null) {
            _log.Line("selftest: FAIL no SDL3");
            Quit();
            return;
        }
        int failed = 0;
        void Check(bool ok, string what)
        {
            failed += ok ? 0 : 1;
            _log.Line($"selftest: {(ok ? "ok" : "FAILED")}: {what}");
        }
        async Task Press(uint id, int button)
        {
            pad.Press(id, button, true); await Task.Delay(100);
            pad.Press(id, button, false); await Task.Delay(150);
        }
        void PadShot(string name)
        {
            if (_o.ShotPath is { } p)
                _w!.Shot(Path.Combine(Path.GetDirectoryName(Path.GetFullPath(p))!,
                                      $"{Path.GetFileNameWithoutExtension(p)}_{name}.png"));
        }
        uint xbox = pad.AttachVirtual(0x045E, 0x0B12);
        await Task.Delay(300);
        var start = _w.FocusedName;
        _log.Line($"selftest: window active {_w.IsActive}; focus {start}");
        await Press(xbox, Sdl.ButtonDpadDown);
        Check(!_w.IsActive && _w.FocusedName == start && _w.PromptsText == "",
              $"a press while not active: focus {_w.FocusedName}, no prompts");
        pad.IgnoreFocusRule = true;
        var path = new List<string> { _w.FocusedName };
        foreach (int button in new[] { Sdl.ButtonDpadDown, Sdl.ButtonDpadRight }) {
            await Press(xbox, button);
            path.Add(_w.FocusedName);
        }
        Check(string.Join(">", path) == "PlayButton>LogsButton>QuitButton", $"focus {string.Join(" > ", path)}");
        Check(_w.PromptsText == "A Select, Y Settings", $"Xbox: {_w.PromptsText}");
        PadShot("xbox");
        uint used = xbox;
        foreach (var (name, vendor, product, want) in new[] {
                     ("ps5", 0x054C, 0x0CE6, "Cross Select, Triangle Settings"),
                     ("ps4", 0x054C, 0x09CC, "Cross Select, Triangle Settings"),
                     ("switch", 0x057E, 0x2009, "B Select, X Settings") }) {
            string before = _w.PromptsText;
            uint id = used = pad.AttachVirtual((ushort)vendor, (ushort)product);
            await Task.Delay(300);
            Check(id != 0 && _w.PromptsText == before, $"{name} plugged in, not used: still {_w.PromptsText}");
            await Press(id, Sdl.ButtonDpadLeft);
            Check(_w.PromptsText == want, $"{name}: {_w.PromptsText}");
            PadShot(name);
        }
        Check(pad.DetachVirtual(used), "the Switch pad unplugged");
        await Task.Delay(300);
        Check(_w.PromptsText == "" && _w.Mode == InputMode.Mouse, $"no prompts: \"{_w.PromptsText}\"");
        await Press(xbox, Sdl.ButtonNorth);
        Check(_w.CurrentScreen == Screen.Settings && _w.PromptsText == "A Select, LB RB Tabs, B Back",
              $"the Xbox pad again: {_w.CurrentScreen}: {_w.PromptsText}");
        _log.Line($"selftest: {(failed == 0 ? "PASS" : $"FAIL ({failed})")}");
        ShotNow();
        Quit();
    }

    public void Dispose()
    {
        _pad?.Dispose();
        _statusRetry?.Stop();
        _tray?.Dispose();
        _show?.Dispose();
        _signInCts?.Dispose();
        _channel?.Dispose();
        _hubHttp?.Dispose();
        if (_lock is not null) {
            RunningMarker.End(_layout.RunningPath);
            _lock.Dispose();
        }
        if (!ExitNow)
            _log.Line(_game is null ? "exit" : "exit (the game keeps running)");
        _log.Dispose();
    }
}
