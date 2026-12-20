// Round L1c2: the launcher's update work behind the screens (DESIGN.md 2.2-2.6, 4.5): the compiled-in keys, the
// check at start (Settings > General's choice), the game's install and switch (waiting while SSX 3 runs), the
// self-update and its handover, Verify files, Repair (only when the player asks, once per release), Install from a
// file. The file work runs off the UI thread; the update area shows each stage.
// Round L1d (DESIGN.md 2.4): the download key. Downloads need it (KeyHolder, DPAPI); with none the update area offers
// the link screen, and an update found while unlinked goes on once the link is made. A 401 drops the key ("Link this
// PC again"), 429 is the daily cap, 404 no_zip fetches the envelope again.
using System.Diagnostics;
using System.Reflection;
using Avalonia.Threading;
using SSX3Plus.Core;

namespace SSX3Plus.Launcher;

/// <summary>The public keys built into this exe (launcher/keys/*.pub.pem; a test build's from SSX3PlusKeys).</summary>
public static class CompiledKeys
{
    public static IReadOnlyList<TrustedKey> All { get; } = Load();

    /// <summary>"release", or "test" for a test build's throwaway keys (the log and About say so).</summary>
    public static string Kind { get; } =
        typeof(CompiledKeys).Assembly.GetCustomAttributes<AssemblyMetadataAttribute>()
            .FirstOrDefault(a => a.Key == "SSX3PlusKeys")?.Value ?? "release";

    static IReadOnlyList<TrustedKey> Load()
    {
        var asm = typeof(CompiledKeys).Assembly;
        var keys = new List<TrustedKey>();
        foreach (var name in asm.GetManifestResourceNames().Where(n => n.StartsWith("keys/", StringComparison.Ordinal))
                                .Order(StringComparer.Ordinal)) {
            var file = name[5..];
            KeyRole? role = file.StartsWith("release", StringComparison.Ordinal) ? KeyRole.Release
                : file.StartsWith("backup", StringComparison.Ordinal) ? KeyRole.Backup : null;
            if (role is null)
                continue;
            using var s = asm.GetManifestResourceStream(name)!;
            keys.Add(TrustedKey.FromPem(role.Value, new StreamReader(s).ReadToEnd()));
        }
        return keys;
    }
}

/// <summary>The test hooks (only with SSX3PLUS_TEST=1): SSX3PLUS_TEST_FAULT=STEP ends the process at a step (as a
/// crash or a power cut would), SSX3PLUS_TEST_PAUSE=STEP:MS waits there (the held-handle test),
/// SSX3PLUS_TEST_HANDOVER_S shortens the handover's 60 s.</summary>
public static class TestFaults
{
    static readonly bool On = Environment.GetEnvironmentVariable("SSX3PLUS_TEST") == "1";
    static readonly string? Fault = On ? Environment.GetEnvironmentVariable("SSX3PLUS_TEST_FAULT") : null;
    static readonly string? Pause = On ? Environment.GetEnvironmentVariable("SSX3PLUS_TEST_PAUSE") : null;

    public static TimeSpan Handover =>
        On && int.TryParse(Environment.GetEnvironmentVariable("SSX3PLUS_TEST_HANDOVER_S"), out int s) && s > 0
            ? TimeSpan.FromSeconds(s) : TimeSpan.FromSeconds(60);

    public static Action<string>? Hook(Action<string> log)
    {
        if (Fault is null && Pause is null)
            return null;
        return step => {
            if (Pause is { } p && p.Split(':') is [var ps, var ms] && ps == step && int.TryParse(ms, out int wait)) {
                log($"test: pause at {step} for {wait} ms");
                Thread.Sleep(wait);
            }
            if (Fault == step) {
                log($"test: fault at {step}: the process ends here");
                if (step.EndsWith("hang", StringComparison.Ordinal))
                    Thread.Sleep(Timeout.Infinite);
                Process.GetCurrentProcess().Kill();
            }
        };
    }
}

/// <summary>The update work of one launcher session.</summary>
public sealed class UpdateController
{
    readonly InstallLayout _l;
    readonly LauncherLog _log;
    readonly ScreenModel _m;
    readonly Options _o;
    readonly Action _refresh;
    readonly Action _quit;
    readonly Uri? _origin;
    readonly HttpClient? _http;
    readonly CancellationTokenSource _cts = new();
    readonly HttpLinkApi? _linkApi;
    CancellationTokenSource? _linkCts;
    LinkFlow? _flow;
    bool _busy, _waitsForLink;

    public Updater U { get; }
    public SelfUpdater S { get; }
    /// <summary>This PC's download key (round L1d).</summary>
    public KeyHolder Keys { get; }
    /// <summary>A link ended (linked, declined, expired, offline, ...): the session's test switches.</summary>
    public event Action<LinkView>? LinkFinished;

    public UpdateController(InstallLayout layout, LauncherLog log, ScreenModel model, Options o, string version,
                            Uri? origin, Action refresh, Action quit, Func<bool> ownGameRunning)
    {
        _l = layout;
        _log = log;
        _m = model;
        _o = o;
        _refresh = refresh;
        _quit = quit;
        _origin = origin;
        var keys = CompiledKeys.All;
        U = new Updater(layout, keys, version, log.Line) {
            GameRunning = () => ownGameRunning() || GameGuard.AnyRunning(layout),
            Fault = TestFaults.Hook(log.Line),
        };
        S = new SelfUpdater(U, log.Line) { Fault = U.Fault };
        AtomicFile.OnRetry = m => log.Line("file: " + m);
        log.Line($"updates: {keys.Count(k => k.Role == KeyRole.Release)} release and "
                 + $"{keys.Count(k => k.Role == KeyRole.Backup)} backup keys built in ({CompiledKeys.Kind} keys)");
        Keys = new KeyHolder(KeyStores.ForThisPlatform(layout.KeyPath), log.Line);
        if (origin is not null) {
            _http = HttpUpdateSource.NewClient(version);
            _linkApi = new HttpLinkApi(_http, origin);
        }
        SyncLink();
    }

    // The key goes only to the compiled-in origin (R-10): this source is the only one that carries it.
    IUpdateSource? Source => _origin is null || _http is null || U.State is null ? null
        : new HttpUpdateSource(_http, _origin, U.State.Channel, () => Keys.Key, OnKeyRejected);

    void OnKeyRejected()
    {
        Keys.Rejected();
        Dispatcher.UIThread.Post(() => {
            SyncLink();
            _refresh();
        });
    }

    void SyncLink()
    {
        _m.LinkedPc = Keys.Pc;
        _m.LinkEnded = Keys.Ended;
        _m.CanLink = _linkApi is not null;
    }

    UpdateView NeedsLink(string head, string what) => new(UpdateStage.Available, head,
        (Keys.Ended ? "The website ended this PC's link: link it again to download " : "Link this PC to your account "
         + "on the website to download ") + what + ". Play works as before.",
        Action: _linkApi is null ? UpdateAction.None : UpdateAction.Link, ActionText: "Link this PC");

    /// <summary>The current envelope, for a new launcher's proof (unreachable: null, noted).</summary>
    public byte[]? FetchForProof()
    {
        if (_origin is null || _http is null || U.State is null)
            return null;
        try {
            using var cts = new CancellationTokenSource(TimeSpan.FromSeconds(10));
            return Task.Run(() => new HttpUpdateSource(_http, _origin, U.State.Channel).EnvelopeAsync(cts.Token))
                       .GetAwaiter().GetResult();
        } catch (UpdateException x) {
            _log.Line($"self-update: the source didn't answer ({x.Message}); the stored envelope is enough");
            return null;
        }
    }

    void Show(UpdateView v)
    {
        Dispatcher.UIThread.Post(() => {
            _m.Update = v;
            _m.Installed = Installed.Read(_l);
            _m.UpdateSource = Describe();
            SyncLink();
            _refresh();
        });
    }

    string Describe() => (_origin is null ? "No update source in this build (SSX3PLUS_ORIGIN)"
                            : $"{_origin.Host} ({U.State?.Channel ?? "-"} channel)")
                         + (CompiledKeys.Kind == "test" ? "; TEST KEYS" : "")
                         + (CompiledKeys.All.Count == 0 ? "; no release keys built in: updates off" : "");

    Action<long, long> Progress(string what, string zip)
    {
        long last = 0;
        return (done, total) => {
            long now = Environment.TickCount64;
            if (now - last < 120 && done < total)
                return;
            last = now;
            Show(new UpdateView(UpdateStage.Downloading, $"Downloading {what}",
                                $"{zip}: {Mb(done)} of {Mb(total)} MB", total > 0 ? (double)done / total : 0));
        };
    }

    static string Mb(long b) => (b / 1048576.0).ToString("F1", System.Globalization.CultureInfo.InvariantCulture);

    string Label(ReleaseManifest m) => m.Game.Label;

    /// <summary>After the first frame: problems from the start's check, a game waiting after a self-update, else
    /// the check (Settings > General: when the launcher opens).</summary>
    public void AfterStart(StartReport r)
    {
        _m.UpdateSource = Describe();
        _m.FilesState = r.FullChecked ? r.Problems.Count == 0 ? "files OK" : $"{r.Problems.Count} files changed" : "";
        if (r.Problems.Count > 0 && _o.InstallFile is null && !_o.Verify) {
            ShowProblems(r.Problems);
            IdleQuit();
            return;
        }
        if (r.Problem is not null && U.State is null && _o.InstallFile is null) {
            Show(new UpdateView(UpdateStage.Failed, "SSX 3 isn't installed here", r.Problem,
                                Action: UpdateAction.None));
            IdleQuit();
            return;
        }
        if (_o.InstallFile is { } f) {
            _ = FromFileAsync(f);
            return;
        }
        if (_o.Verify) {
            _ = VerifyAsync(_o.Repair);
            return;
        }
        if (U.Newest is { } n && U.GameTruth != n && U.State is not null && !_o.NoAuto) {
            _log.Line($"updates: the game {n.M.Game.Id} waits (the launcher came first): installing it");
            _ = RunAsync(() => ApplyAsync(U.Decide(n), auto: true));
            return;
        }
        if (_m.Settings.CheckUpdates && !_o.NoAuto && Source is not null)
            _ = RunAsync(() => CheckAndApplyAsync(auto: true));
        else {
            Show(new UpdateView(UpdateStage.UpToDate, "Updates", U.State is null ? "" : Source is null
                ? Describe() + "." : "Automatic checks are off (Settings > General).", Action: UpdateAction.CheckNow,
                ActionText: "Check now"));
            IdleQuit();
        }
    }

    /// <summary>Round L1b: the update work is idle (the start's work done, or an update's end): the session starts
    /// the Track Packs work, and quits for --exit-when-idle only once that is idle too. Unset: the quit
    /// itself.</summary>
    public Action? Idle { get; set; }

    /// <summary>Round L1b: before an update or a repair changes the game's files (the converter runs from them; the
    /// thumbnails' run is a game): the pack work stops, the rest put off to the next start.</summary>
    public Func<Task>? BeforeGameChange { get; set; }

    // --exit-when-idle (tests): nothing more to do at the start
    void IdleQuit()
    {
        if (Idle is { } idle)
            Dispatcher.UIThread.Post(idle);
        else if (_o.ExitWhenIdle && !_o.LinkTest)
            Dispatcher.UIThread.Post(() => DispatcherTimer.RunOnce(_quit, TimeSpan.FromMilliseconds(400)));
    }

    /// <summary>The update area's button and Settings > Updates' rows.</summary>
    public void Act(UpdateAction a)
    {
        switch (a) {
        case UpdateAction.CheckNow:
        case UpdateAction.Retry:
        case UpdateAction.Install:
            _ = RunAsync(() => CheckAndApplyAsync(auto: false, install: true));
            break;
        case UpdateAction.Repair:
            _ = RunAsync(() => RepairAsync(null));
            break;
        }
    }

    public void Verify() => _ = VerifyAsync(false);

    async Task RunAsync(Func<Task> work)
    {
        if (_busy)
            return;
        _busy = true;
        try {
            await work();
        } catch (UpdateException x) when (x.Code is UpdateError.NeedsLink or UpdateError.LinkEnded) {
            _log.Line($"updates: {x.Code}: {x.Message}");
            _waitsForLink = true;
            Show(NeedsLink(x.Code == UpdateError.LinkEnded ? "Link this PC again" : "Link this PC for updates",
                           "updates"));
        } catch (UpdateException x) when (x.Code == UpdateError.DailyCap) {
            var hours = x.RetryAfter is { } w ? Math.Max(1, (int)Math.Ceiling(w.TotalHours)) : 24;
            _log.Line($"updates: {x.Code}: {x.Message}; Retry-After {x.RetryAfter?.TotalSeconds:0} s");
            Show(new UpdateView(UpdateStage.Failed, "Today's download limit is reached",
                                $"The website lets each linked PC download 20 updates a day; this one may download "
                                + $"again in about {hours} {(hours == 1 ? "hour" : "hours")} (at midnight UTC). The "
                                + "installed version is unchanged."));
        } catch (UpdateException x) when (x.Code == UpdateError.NewLauncher) {
            // round LT (DESIGN.md 2.2): a manifest format this launcher doesn't read: a new launcher's release
            _log.Line($"updates: {x.Code}: {x.Message}");
            Show(new UpdateView(UpdateStage.Failed, "A new launcher is needed",
                                "Download it from the website's Get page. The installed version is unchanged."));
        } catch (UpdateException x) {
            _log.Line($"updates: failed: {x.Code}: {x.Message}");
            Show(new UpdateView(UpdateStage.Failed, x.Code switch {
                    UpdateError.Network or UpdateError.NotFound => "Can't reach the update source",
                    UpdateError.GameRunning => "Waiting for SSX 3 to close",
                    UpdateError.DiskFull => "Not enough disk space",
                    UpdateError.Repaired => "Already repaired once",
                    _ => "The update failed" },
                x.Message + (x.Code is UpdateError.Repaired or UpdateError.NoKeys ? ""
                                                                                 : ". The installed version is unchanged."),
                Action: x.Code is UpdateError.Repaired or UpdateError.NoKeys ? UpdateAction.None : UpdateAction.Retry,
                ActionText: "Try again"));
        } catch (Exception x) when (x is IOException or UnauthorizedAccessException) {
            _log.Line($"updates: failed: {x.GetType().Name}: {x.Message}");
            Show(new UpdateView(UpdateStage.Failed, "The update failed",
                                $"{x.Message}. The installed version is unchanged; a file may be held by another "
                                + "program (a scanner, an indexer): try again in a moment.", Action: UpdateAction.Retry,
                                ActionText: "Try again"));
        } finally {
            _busy = false;
            IdleQuit();
        }
    }

    async Task CheckAndApplyAsync(bool auto, bool install = false)
    {
        var src = Source ?? throw new UpdateException(UpdateError.Network, Describe());
        for (int round = 1; ; round++) {
            Show(new UpdateView(UpdateStage.Checking, "Checking for updates", src.Describe));
            var plan = await U.CheckAsync(src, _cts.Token);
            try {
                await ApplyAsync(plan, auto || install);
                return;
            } catch (UpdateException x) when (x.Code == UpdateError.NoZip && round == 1) {
                // DESIGN.md 2.4's "As built": a release switched mid-download; the new envelope names the new zips
                _log.Line($"updates: {x.Message}: fetching the envelope again");
            }
        }
    }

    async Task ApplyAsync(UpdatePlan plan, bool auto)
    {
        _log.Line($"updates: {plan.Kind}: {plan.Why}");
        var v = plan.Envelope is null ? null : U.Open(plan.Envelope, U.State?.Channel);
        switch (plan.Kind) {
        case PlanKind.UpToDate:
            bool linked = Keys.Key is not null || _linkApi is null;
            Show(new UpdateView(UpdateStage.UpToDate, "Up to date",
                                $"{_m.Installed.Label}, release {U.State?.Seq}. Checked at {DateTime.Now:HH:mm}."
                                + (linked ? "" : Keys.Ended ? " The website ended this PC's link: link it again to "
                                                              + "download the next update."
                                                            : " Link this PC to download the next update."),
                                Action: linked ? UpdateAction.CheckNow : UpdateAction.Link,
                                ActionText: linked ? "Check now" : "Link this PC"));
            return;
        case PlanKind.Held:
            Show(new UpdateView(UpdateStage.Failed, "The launcher's update is held", plan.Why));
            return;
        case PlanKind.SeqOnly:
            await Task.Run(() => U.AcceptSeq(v!));
            await ApplyAsync(UpdatePlan.None("re-issued"), auto);
            return;
        case PlanKind.Launcher:
            if (Keys.Key is null) {
                _waitsForLink = true;
                Show(NeedsLink($"Launcher {v!.M.Launcher.Version} is available", "it"));
                return;
            }
            await SelfUpdateAsync(v!, null);
            return;
        case PlanKind.Game:
            if (Keys.Key is null) {
                _waitsForLink = true;
                Show(NeedsLink($"{Label(v!.M)} is available", "it"));
                return;
            }
            if (!auto) {
                Show(new UpdateView(UpdateStage.Available, $"{Label(v!.M)} is available",
                                    v.M.Game.Notes.Length > 0 ? v.M.Game.Notes : "A new version of SSX 3.",
                                    Action: UpdateAction.Install, ActionText: "Install update"));
                return;
            }
            await GameAsync(v!, null);
            return;
        }
    }

    async Task WaitForGame()
    {
        if (BeforeGameChange is { } stop)
            await stop();
        if (!U.GameRunning())
            return;
        _log.Line("updates: SSX 3 is running: the update waits until it closes");
        Show(new UpdateView(UpdateStage.Waiting, "Waiting for SSX 3 to close",
                            "The update installs when the game closes: updates never change a running game."));
        while (U.GameRunning())
            await Task.Delay(1000);
        _log.Line("updates: SSX 3 closed: the update goes on");
    }

    async Task GameAsync(StoredEnvelope v, ZipInput? zip)
    {
        var m = v.M;
        if (zip is null) {
            var src = Source ?? throw new UpdateException(UpdateError.Network, Describe());
            zip = await U.DownloadGameAsync(src, m, Progress(Label(m), m.Game.Zip.Name), _cts.Token);
        }
        await WaitForGame();
        Show(new UpdateView(UpdateStage.Installing, $"Installing {Label(m)}",
                            $"Unpacking and checking {m.Game.Files.Count} files.", 0));
        long total = m.Game.Files.Values.Sum(f => f.Size);
        long last = 0;
        var sw = Stopwatch.StartNew();
        var bad = await Task.Run(() => U.InstallGame(v, zip, (d, t) => {
            if (Environment.TickCount64 - last < 120)
                return;
            last = Environment.TickCount64;
            Show(new UpdateView(UpdateStage.Installing, $"Installing {Label(m)}",
                                $"Unpacking and checking {m.Game.Files.Count} files.", (double)d / t));
        }, _cts.Token));
        _log.Line($"updates: installed {m.Game.Id} in {sw.ElapsedMilliseconds} ms (unpack, switch, full check)");
        if (bad.Count > 0) {
            ShowProblems(bad);
            return;
        }
        _m.FilesState = "files OK";
        Show(new UpdateView(UpdateStage.UpToDate, $"Updated to {Label(m)}",
                            "Every file checks. Your settings, saves and sign-in stay as they are.",
                            Action: UpdateAction.CheckNow, ActionText: "Check now"));
    }

    async Task SelfUpdateAsync(StoredEnvelope v, ZipInput? zip)
    {
        var m = v.M;
        if (!S.RunsFromRoot) {
            _log.Line("self-update: this launcher doesn't run from the install's SSX3Plus.exe (a development run): "
                      + "skipped");
            throw new UpdateException(UpdateError.LauncherFailed, $"launcher {m.Launcher.Version} is available, but "
                                      + "this launcher isn't the install's SSX3Plus.exe: it can't replace itself");
        }
        if (zip is null) {
            var src = Source ?? throw new UpdateException(UpdateError.Network, Describe());
            zip = await S.DownloadAsync(src, m, Progress($"the launcher {m.Launcher.Version}", m.Launcher.Zip.Name),
                                        _cts.Token);
        }
        Show(new UpdateView(UpdateStage.Installing, $"Updating the launcher to {m.Launcher.Version}",
                            "The launcher restarts by itself; SSX 3 updates next."));
        var passArgs = new List<string>();
        if (_o.Install is { } dir)
            passArgs.AddRange(["--install", dir]);
        if (_o.Background)
            passArgs.Add("--background");
        if (_o.ExitWhenIdle)
            passArgs.Add("--exit-when-idle");
        if (!zip.Downloaded && _o.InstallFile is null)
            passArgs.AddRange(["--install-file", zip.Path]);        // from a file: the new one installs the game
        else if (_o.InstallFile is { } file)
            passArgs.AddRange(["--install-file", file]);
        string why = "";
        bool ok = await Task.Run(() => {
            var j = S.Prepare(v, zip);
            S.MoveIn(j);
            U.Fault?.Invoke("handover");
            return S.Handover(new ProcessHandover(_l.Id, passArgs, _log.Line), j, TestFaults.Handover, out why);
        });
        if (zip.Downloaded)
            UpdateFiles.TryDelete(zip.Path);
        if (ok) {
            _log.Line("self-update: the new launcher proved itself: this one exits");
            Dispatcher.UIThread.Post(_quit);
            return;
        }
        throw new UpdateException(UpdateError.LauncherFailed, why);
    }

    void ShowProblems(IReadOnlyList<FileProblem> bad)
    {
        _m.FilesState = $"{bad.Count} files changed";
        var names = string.Join(", ", bad.Take(3).Select(b => b.Part == "game" ? b.Path : "launcher: " + b.Path))
                    + (bad.Count > 3 ? $" and {bad.Count - 3} more" : "");
        bool canRepair = !U.RepairedAlready && (Source is not null || _o.InstallFile is not null);
        Show(new UpdateView(UpdateStage.Problems, $"{bad.Count} {(bad.Count == 1 ? "file needs" : "files need")} "
                            + "repair", $"Windows Security may have removed or changed {names}. Its Protection "
                            + "history names the file and the detection. "
                            + (canRepair ? "Repair downloads this release's files once."
                                         : "Install from a file repairs from the website's zip."),
                            Action: canRepair ? UpdateAction.Repair : UpdateAction.None, ActionText: "Repair"));
    }

    async Task VerifyAsync(bool thenRepair)
    {
        Show(new UpdateView(UpdateStage.Installing, "Verifying files", "Every file of this version, by its SHA-256."));
        var sw = Stopwatch.StartNew();
        List<FileProblem> bad;
        try {
            bad = await Task.Run(() => U.Verify());
        } catch (UpdateException x) {
            Show(new UpdateView(UpdateStage.Failed, "Can't verify the files", x.Message));
            return;
        }
        _log.Line($"verify: {(bad.Count == 0 ? "every file matches" : string.Join(", ", bad))} "
                  + $"({sw.ElapsedMilliseconds} ms)");
        if (bad.Count == 0) {
            _m.FilesState = "files OK";
            Show(new UpdateView(UpdateStage.UpToDate, "Every file checks",
                                $"{_m.Installed.Label}: every file matches the signed manifest.",
                                Action: UpdateAction.CheckNow, ActionText: "Check now"));
        } else {
            ShowProblems(bad);
            if (thenRepair)
                await RunAsync(() => RepairAsync(bad));
        }
        if (!thenRepair)
            IdleQuit();
    }

    async Task RepairAsync(IReadOnlyList<FileProblem>? bad)
    {
        if (Keys.Key is null && _o.InstallFile is null)
            throw new UpdateException(Keys.Ended ? UpdateError.LinkEnded : UpdateError.NeedsLink,
                                      "Repair downloads this release's files with the link");
        bad ??= await Task.Run(() => U.Verify());
        var game = bad.Where(b => b.Part == "game").ToList();
        if (game.Count > 0) {
            if (U.RepairedAlready)
                throw new UpdateException(UpdateError.Repaired, "this release was repaired once already: if Windows "
                    + "Security removed the file again, see its Protection history; Install from a file reinstalls it");
            ZipInput zip;
            if (_o.InstallFile is { } f && U.OpenFile(f) is { } offer)
                zip = offer.Game;
            else {
                var src = Source ?? throw new UpdateException(UpdateError.Network, Describe());
                var m = U.GameTruth!.M;
                zip = await U.DownloadForRepairAsync(src, Progress($"{Label(m)} to repair", m.Game.Zip.Name),
                                                     _cts.Token);
            }
            await WaitForGame();
            Show(new UpdateView(UpdateStage.Installing, "Repairing", $"{game.Count} files from the signed release."));
            var left = await Task.Run(() => U.Repair(zip, game));
            if (left.Count > 0) {
                ShowProblems(left);
                return;
            }
        }
        if (bad.Any(b => b.Part == "launcher") && U.Newest is { } n) {
            _log.Line("repair: the launcher's own files: its self-update from the same release");
            await SelfUpdateAsync(n, null);
            return;
        }
        _m.FilesState = "files OK";
        Show(new UpdateView(UpdateStage.Repaired, "Repaired",
                            $"{game.Count} {(game.Count == 1 ? "file" : "files")} restored from the signed release; "
                            + "every file matches.", Action: UpdateAction.CheckNow, ActionText: "Check now"));
    }

    /// <summary>Install from a file (DESIGN.md 2.3): offline.</summary>
    public async Task FromFileAsync(string path)
    {
        await RunAsync(async () => {
            Show(new UpdateView(UpdateStage.Installing, "Checking the zip", Path.GetFileName(path)));
            var offer = await Task.Run(() => U.OpenFile(path));
            var p = offer.Plan;
            _log.Line($"file: {p.Kind}: {p.Why}");
            var v = offer.Envelope!;
            switch (p.Kind) {
            case PlanKind.Launcher:
                await SelfUpdateAsync(v, offer.Launcher);
                return;
            case PlanKind.Game:
                await GameAsync(v, offer.Game);
                return;
            case PlanKind.SeqOnly:
                await Task.Run(() => U.AcceptSeq(v));
                break;
            case PlanKind.Held:
                throw new UpdateException(UpdateError.LauncherFailed, p.Why);
            }
            var bad = await Task.Run(() => U.Verify());
            if (bad.Count > 0 && bad.All(b => b.Part == "game")) {
                await RepairFromAsync(offer.Game, bad);
                return;
            }
            Show(new UpdateView(UpdateStage.UpToDate, "Up to date", $"{Path.GetFileName(path)} holds the installed "
                                + "version; every file matches.", Action: UpdateAction.CheckNow,
                                ActionText: "Check now"));
        });
    }

    // ---- the link (round L1d; DESIGN.md 2.4) -----------------------------------------------------------------------

    /// <summary>A new link: the old one (if any) stops; the flow's states go to the link screen.</summary>
    public void StartLink()
    {
        _linkCts?.Cancel();
        if (_linkApi is null) {
            _m.Link = new LinkView(LinkState.Unavailable, Detail: "This build has no website address "
                                                                  + "(SSX3PLUS_ORIGIN): it can't be linked.");
            _refresh();
            return;
        }
        var cts = _linkCts = new CancellationTokenSource();
        var flow = _flow = new LinkFlow(_linkApi, Keys, _log.Line);
        flow.Changed += v => Dispatcher.UIThread.Post(() => {
            if (_flow != flow)
                return;
            _m.Link = v;
            SyncLink();
            _refresh();
        });
        _ = Task.Run(async () => {
            var end = await flow.RunAsync(cts.Token);
            Dispatcher.UIThread.Post(() => {
                if (_flow != flow)
                    return;
                LinkFinished?.Invoke(end);
                if (end.State == LinkState.Linked && _waitsForLink && Source is not null) {
                    _waitsForLink = false;
                    _log.Line("updates: linked: the update that waited for the link goes on");
                    _ = RunAsync(() => CheckAndApplyAsync(auto: true));
                }
            });
        });
    }

    /// <summary>Open the website's /link page with the code: https on the compiled-in origin only (R-10; http on the
    /// loopback in development). The log names the page, never the code. A test run opens it only through
    /// SSX3PLUS_TEST_BROWSER (a scratch program), never the player's browser.</summary>
    public void OpenLinkPage()
    {
        if (_flow?.Page is not { } page || _origin is null)
            return;
        if (page.GetLeftPart(UriPartial.Authority) != _origin.GetLeftPart(UriPartial.Authority))
            return;
        string shown = $"{_origin.GetLeftPart(UriPartial.Authority)}/link?code=<the code>";
        try {
            if (_o.IsTest) {
                var browser = Environment.GetEnvironmentVariable("SSX3PLUS_TEST_BROWSER");
                if (string.IsNullOrEmpty(browser) || !File.Exists(browser)) {
                    _log.Line($"link: {shown} (a test run: no browser opened)");
                    _flow.MarkOpened();
                    return;
                }
                var psi = new ProcessStartInfo(browser) { UseShellExecute = false };
                psi.ArgumentList.Add(page.AbsoluteUri);
                Process.Start(psi)?.Dispose();
                _log.Line($"link: opened {shown} in the test's browser ({Path.GetFileName(browser)})");
            } else {
                Process.Start(new ProcessStartInfo(page.AbsoluteUri) { UseShellExecute = true })?.Dispose();
                _log.Line($"link: opened {shown} in the default browser");
            }
            _flow.MarkOpened();
        } catch (Exception x) when (x is System.ComponentModel.Win32Exception or InvalidOperationException) {
            _log.Line($"link: the browser didn't open ({x.Message})");
            _m.Link = _m.Link with {
                Detail = $"The browser didn't open: go to {_origin.Host}/link and type the code." };
            _refresh();
        }
    }

    /// <summary>The link screen is left: a running link stops (its code expires unused on the website).</summary>
    public void LeaveLink()
    {
        if (_m.Link.Running)
            _linkCts?.Cancel();
        _flow = null;
        _m.Link = LinkView.Idle;
    }

    /// <summary>Unlink (Settings > Updates, after the notice): DELETE /get/link, the file deleted. -> the notice
    /// that says how it went.</summary>
    public async Task<Notice> UnlinkAsync()
    {
        var pc = Keys.Pc;
        bool told;
        if (_linkApi is null) {
            Keys.Store.Delete();
            told = false;
            _log.Line("unlink: no website address in this build: the key file is deleted");
        } else {
            using var cts = new CancellationTokenSource(TimeSpan.FromSeconds(20));
            var (a, name) = await Keys.UnlinkAsync(_linkApi, cts.Token);
            pc = name.Length > 0 ? name : pc;
            told = a is UnlinkAnswer.Unlinked or UnlinkAnswer.EndedAlready;
        }
        SyncLink();
        _refresh();
        return Notice.Unlinked(pc.Length > 0 ? pc : "this PC", told);
    }

    async Task RepairFromAsync(ZipInput zip, List<FileProblem> bad)
    {
        await WaitForGame();
        var left = await Task.Run(() => U.Repair(zip, bad));
        if (left.Count > 0) {
            ShowProblems(left);
            return;
        }
        Show(new UpdateView(UpdateStage.Repaired, "Repaired", $"{bad.Count} files restored from the zip; every file "
                            + "matches."));
    }
}
