// Round L1B (DESIGN.md 1.2-1.4, 2.7, 4.5): the launcher's Track Packs work behind the screens. After the update work
// at the start: the discs (disc.ini's paths, else the images beside SSX 3's, each named by the installed converter's
// --identify), the first start's offer, the packs a new converter left outdated converted in place before Play, the
// ones put off with "finish next time" resumed, then the thumbnails' run (round AV2: also at a start with nothing to
// convert, whenever a picture may be stale or missing: PackPictures; the game no longer starts it). A conversion holds
// its pack's writer lock from its first file to its last manifest write and never starts while a game of this install
// runs; "Play now" cancels it (the converter exits 3, the courses done stay) and the next start resumes it. disc.ini
// is written only while no game runs. The work runs off the UI thread; the screens read PacksView and DiscsView.
using Avalonia.Threading;
using SSX3Plus.Core;

namespace SSX3Plus.Launcher;

/// <summary>The Track Packs work of one launcher session.</summary>
public sealed class PacksController
{
    /// <summary>How long a cancelled converter has to exit before it is ended (the game's kCancelGraceNs).</summary>
    static readonly TimeSpan CancelGrace = TimeSpan.FromSeconds(5);

    readonly InstallLayout _l;
    readonly LauncherLog _log;
    readonly ScreenModel _m;
    readonly Options _o;
    readonly Action _refresh;
    readonly Func<LauncherSettings> _settings;
    readonly Action<LauncherSettings> _save;
    readonly Func<bool> _gameOpen;
    readonly object _gate = new();
    readonly Dictionary<string, DiscFound> _discs = [];
    readonly List<PackDef> _queue = [];
    ConverterTool? _tool;
    string _converter = "", _gameId = "";
    ConversionRun? _run;
    PackDef? _runPack;
    bool _deferRun, _searching, _busy, _thumbsAfter;
    ThumbsRun? _thumbs;
    int _jobDone, _jobTotal;
    string _jobCourse = "", _message = "", _pictures = "";
    bool _messageBad;
    readonly HashSet<string> _held = [];

    /// <summary>The pack work ended (nothing runs or waits): the session's --exit-when-idle.</summary>
    public event Action? WorkEnded;
    /// <summary>A milestone for the tests' shots ("offer", "converting", "pictures", "done").</summary>
    public event Action<string>? Milestone;
    /// <summary>A notice for the player (a refused disc, a conversion's outcome).</summary>
    public event Action<Notice>? NoticeAsked;

    public PacksController(InstallLayout l, LauncherLog log, ScreenModel m, Options o, Action refresh,
                           Func<LauncherSettings> settings, Action<LauncherSettings> save, Func<bool> gameOpen)
    {
        _l = l;
        _log = log;
        _m = m;
        _o = o;
        _refresh = refresh;
        _settings = settings;
        _save = save;
        _gameOpen = gameOpen;
    }

    /// <summary>Something runs or waits (a search, a conversion, the thumbnails' run).</summary>
    public bool Busy
    {
        get {
            lock (_gate)
                return _busy || _searching || _run is not null || _thumbs is not null || _queue.Count > 0;
        }
    }

    /// <summary>A conversion runs.</summary>
    public bool Converting
    {
        get {
            lock (_gate)
                return _run is not null;
        }
    }

    /// <summary>The thumbnails' run is going (Play ends it).</summary>
    public bool PicturesRunning
    {
        get {
            lock (_gate)
                return _thumbs is not null;
        }
    }

    /// <summary>The installed game the work was last set up for.</summary>
    public string GameId => _gameId;

    // ---- the state ----------------------------------------------------------------------------------------------

    /// <summary>Reads the installed version's converter, disc.ini and the manifests again; shows them.</summary>
    public void Load()
    {
        LoadDiscs();
        var inst = Installed.Read(_l);
        _gameId = inst.State?.Game ?? "";
        _converter = inst.Release?.Converter ?? "";
        lock (_gate)
            _held.Clear();                          // (a game that held a pack's lock may be gone: the next try says)
        _tool = inst.Status == InstallStatus.Ready ? ConverterTool.ForGame(_l, inst.State!.Game, _o.IsTest) : null;
        if (_tool is not null && !_tool.Present) {
            _log.Line($"packs: no converter in game\\{_gameId}\\converter (a development folder): Track Packs off");
            _tool = null;
        }
        Show();
    }

    string? Ini(string key) => DiscIni.Get(DiscIni.Read(_l.DiscIniPath), key);

    // disc.ini's paths as they are, not identified (the search and the converter check them): a pack's disc found
    // by a search stays until disc.ini names another
    void LoadDiscs()
    {
        lock (_gate)
            foreach (var def in PackDef.All) {
                var path = Ini(def.IniKey);
                if (path is { Length: > 0 })
                    _discs[def.Id] = File.Exists(path) ? new DiscFound(path, DiscFrom.Remembered, false)
                                                       : new DiscFound(null, DiscFrom.None, true);
                else if (_discs.GetValueOrDefault(def.Id) is not { From: DiscFrom.FoundBeside or DiscFrom.Picked })
                    _discs[def.Id] = new DiscFound(null, DiscFrom.None, false);
            }
    }

    /// <summary>The model from the files and the work's state (any thread).</summary>
    void Show()
    {
        var packs = PackDef.All.Select(d => PackInfo.Read(_l.PacksDir, d, _converter)).ToList();
        PacksView v;
        DiscsView dv;
        lock (_gate) {
            var rows = packs.Select(p => {
                var disc = _discs.GetValueOrDefault(p.Pack.Id);
                var job = _runPack == p.Pack ? PackJob.Converting : _queue.Contains(p.Pack) ? PackJob.Waiting
                                                                                            : PackJob.None;
                return new PackRow(p.Pack, p.State, p.Have, p.Megabytes, disc?.Path is { } d ? Path.GetFileName(d) : "",
                                   disc?.Gone == true, job, _held.Contains(p.Pack.Id));
            }).ToList();
            var (kind, head, body, progress) = Job(p => packs.First(i => i.Pack == p).State == PackState.NeedsUpdate);
            v = new PacksView(_tool is not null, rows, kind, head, body, progress, _pictures, _message, _messageBad,
                              _searching, kind == PackJobKind.Converting ? _jobCourse : "",
                              kind == PackJobKind.Converting && _run is not null
                                  ? Math.Min(_jobDone + 1, Math.Max(_jobTotal, 1)) : 0, _jobTotal);
            var iso = Ini(DiscIni.IsoKey);
            dv = new DiscsView(iso ?? "", _discs.GetValueOrDefault(PackDef.Tricky.Id),
                               _discs.GetValueOrDefault(PackDef.Og.Id), _searching,
                               iso is { Length: > 0 } && !File.Exists(iso));
        }
        Dispatcher.UIThread.Post(() => {
            _m.Packs = v;
            _m.Discs = dv;
            _refresh();
        });
    }

    // the job line's texts (under _gate); a pack an earlier converter made is updated, else added
    (PackJobKind, string, string, double?) Job(Func<PackDef, bool> outdated)
    {
        string Doing(PackDef d) => $"{(outdated(d) ? "Updating" : "Adding")} {d.Name}";
        if (_run is not null && _runPack is { } p) {
            var after = _queue.Where(q => q != p).Select(q => q.Name).ToList();   // (the running one stays first)
            string next = after.Count > 0 ? $" {string.Join(" and ", after)} next." : "";
            string at = _jobCourse.Length > 0 ? $"{_jobCourse}: " : "";
            return (PackJobKind.Converting, Doing(p),
                    $"{at}{Math.Min(_jobDone + 1, Math.Max(_jobTotal, 1))} of {(_jobTotal > 0 ? _jobTotal : p.Courses)}"
                    + $" courses.{next}", _jobTotal > 0 ? (double)_jobDone / _jobTotal : 0);
        }
        if (_queue.Count > 0)
            return (PackJobKind.Converting, Doing(_queue[0]), "Starting...", 0);
        if (_thumbs is not null)
            return (PackJobKind.Pictures, "Making the course pictures",
                    _jobTotal > 0 ? $"{Math.Min(_jobDone + 1, _jobTotal)} of {_jobTotal} courses." : "Starting...",
                    _jobTotal > 0 ? (double)_jobDone / _jobTotal : null);
        if (_searching)
            return (PackJobKind.Searching, "Looking for your discs", "Beside your SSX 3 disc image.", null);
        return (PackJobKind.None, "", "", null);
    }

    void Say(string message, bool bad)
    {
        lock (_gate) {
            _message = message;
            _messageBad = bad;
        }
        Show();
    }

    // ---- the start: the discs, the offer, the outdated packs ----------------------------------------------------

    /// <summary>After the update work at the start (and after a game update): the discs, then the offer or the
    /// conversions the packs need.</summary>
    public async Task AfterStartAsync()
    {
        Load();
        if (_tool is null) {
            Ended();
            return;
        }
        var s = _settings();
        var packs = PackDef.All.Select(d => PackInfo.Read(_l.PacksDir, d, _converter)).ToList();
        bool offer = _o.FirstStart || (!s.PacksOffered && packs.All(p => p.State == PackState.NotAdded));
        bool work = packs.Any(p => (s.Next.Contains(p.Pack.Id) && p.State != PackState.Ready)
                                   || (p.State == PackState.NeedsUpdate && s.Tried(p.Pack) != _converter));
        bool missing;
        lock (_gate)
            missing = PackDef.All.Any(d => _discs.GetValueOrDefault(d.Id)?.Path is null);
        if ((offer || work || _o.ConvertNow) && missing)
            await SearchAsync();                    // a few Python starts: only when a disc is wanted
        if (!s.PacksOffered && !offer)
            _save(_settings() with { PacksOffered = true });    // a 0.7.x player's packs: no offer
        if (offer && !(_o.ExitWhenIdle && !_o.FirstStart)) {     // (the update tests' runs: no offer)
            _log.Line("packs: the first start's offer (the discs, then convert now or later)");
            Dispatcher.UIThread.Post(() => {
                _m.FirstRun = true;
                _refresh();
                Milestone?.Invoke("offer");
            });
            if (_o.ConvertNow)                      // (the offer's shot first)
                Dispatcher.UIThread.Post(() => DispatcherTimer.RunOnce(() => Offer(true),
                                                                       TimeSpan.FromMilliseconds(1200)));
            return;
        }
        var auto = new List<PackDef>();
        foreach (var p in packs) {
            var disc = _discs.GetValueOrDefault(p.Pack.Id);
            bool next = s.Next.Contains(p.Pack.Id) && p.State != PackState.Ready;
            bool outdated = p.State == PackState.NeedsUpdate && s.Tried(p.Pack) != _converter;
            if ((next || outdated) && disc?.Path is not null)
                auto.Add(p.Pack);
            else if (next || outdated)
                _log.Line($"packs: {p.Pack.Name} {(outdated ? "needs updating" : "was put off")}, but its disc image "
                          + "is not there: Settings > Games asks for it");
            else if (p.State == PackState.NeedsUpdate)
                _log.Line($"packs: {p.Pack.Name} still needs updating after its last conversion with this converter: "
                          + "not tried again by itself (Settings > Games, Update)");
        }
        if (_o.ConvertNow)
            auto = PackDef.All.Where(p => _discs.GetValueOrDefault(p.Id)?.Path is not null
                                          && packs.First(i => i.Pack == p).State != PackState.Ready).ToList();
        if (auto.Count > 0) {
            _log.Line($"packs: converting before Play: {string.Join(", ", auto.Select(p => p.Name))} (converter "
                      + $"{_converter[..16]})");
            Convert(auto, thenPictures: !_o.NoPictures);
        } else if (!_o.NoPictures && PicturesDue()) {
            _log.Line("packs: some course pictures may be stale or missing: the thumbnails' run");
            MakePictures();
        } else {
            Ended();
        }
    }

    /// <summary>Round AV2: a picture may be stale or missing (PackPictures' key is not the one launcher.ini keeps from
    /// the last run that made them all).</summary>
    bool PicturesDue()
    {
        var key = PackPictures.Key(_l.PacksDir, _gameId);
        return key.Length > 0 && key != _settings().PicturesFor;
    }

    /// <summary>The first start's answer: convert the found discs now, or later (Settings > Games).</summary>
    public void Offer(bool now)
    {
        _m.FirstRun = false;
        _save(_settings() with { PacksOffered = true });
        _refresh();
        var found = PackDef.All.Where(p => _discs.GetValueOrDefault(p.Id)?.Path is not null).ToList();
        _log.Line($"packs: the offer's answer: {(now ? "convert now" : "later")} ({found.Count} discs found)");
        if (now && found.Count > 0)
            Convert(found, thenPictures: !_o.NoPictures);
        else
            Ended();
    }

    /// <summary>The discs: disc.ini's, else beside SSX 3's (a pool thread; a few Python starts).</summary>
    public async Task SearchAsync()
    {
        if (_tool is null)
            return;
        lock (_gate)
            _searching = true;
        Show();
        var tool = _tool;
        var remembered = PackDef.All.ToDictionary(d => d.Id, d => Ini(d.IniKey));
        var iso = Ini(DiscIni.IsoKey);
        var found = await Task.Run(() => DiscSearch.Run(remembered, iso, path => SafeIdentify(tool, path), _log.Line));
        lock (_gate) {
            foreach (var (k, v) in found)
                _discs[k] = v;
            _searching = false;
        }
        Show();
    }

    /// <summary>Find my discs (round LC1): the search, then what it found said.</summary>
    public async Task FindAsync()
    {
        await SearchAsync();
        List<string> none;
        lock (_gate)
            none = [.. PackDef.All.Where(d => _discs.GetValueOrDefault(d.Id)?.Path is null).Select(d => d.Name)];
        Say(none.Count == 0 ? "Every disc is there."
                            : $"{string.Join(" and ", none)}: no disc image beside SSX 3's.", none.Count > 0);
    }

    DiscId SafeIdentify(ConverterTool tool, string path)
    {
        try {
            return tool.Identify(path);
        } catch (Exception e) when (e is System.ComponentModel.Win32Exception or InvalidOperationException
                                    or IOException) {
            _log.Line($"packs: the converter did not start for --identify: {e.Message}");
            return new DiscId("", "", 0, "The converter did not start: verify the game's files (Settings > Updates).");
        }
    }

    // ---- the discs the player chooses ---------------------------------------------------------------------------

    /// <summary>A file the player chose for <paramref name="key"/> ("iso", "tricky", "ssx"), or dropped on the window
    /// (<paramref name="key"/> null: by what it is): identified, refused in the menu's words, or remembered in
    /// disc.ini (never while a game runs).</summary>
    public async Task ChooseAsync(string? key, string path)
    {
        if (_tool is null)
            Load();
        if (_tool is null) {
            NoticeAsked?.Invoke(new Notice("Track Packs need the game's converter",
                "This install has no converter folder: verify the game's files in Settings > Updates.", [Ok]));
            return;
        }
        var tool = _tool;
        var id = await Task.Run(() => SafeIdentify(tool, path));
        _log.Line($"discs: a file {(key is null ? "dropped" : "chosen for " + key)}: "
                  + (id.Ok ? $"{id.Serial} ({id.Sector}-byte sectors)" : "not a disc image the converter reads"));
        key ??= id.Pack switch { "ssx3" => "iso", "tricky" => "tricky", "ssx" => "ssx", _ => null };
        string? why = key switch {
            "iso" => DiscSearch.RefusalSsx3(id),
            "tricky" => DiscSearch.Refusal(PackDef.Tricky, id),
            "ssx" => DiscSearch.Refusal(PackDef.Og, id),
            _ => id.Ok ? $"That disc ({id.Serial}) is none of SSX 3, SSX Tricky or SSX (2000) for North America."
                       : id.Error,
        };
        if (why is not null) {
            NoticeAsked?.Invoke(new Notice("That disc image can't be used", why!, [Ok]));
            return;
        }
        if (PicturesRunning) {                      // the thumbnails' run reads disc.ini: it stops first
            StopPictures("a disc chosen");
            for (int i = 0; i < 100 && PicturesRunning; i++)
                await Task.Delay(50);
        }
        if (_gameOpen()) {
            NoticeAsked?.Invoke(new Notice("SSX 3 is running", "Close SSX 3 first: the launcher changes the discs "
                                           + "only while the game is closed.", [Ok]));
            return;
        }
        string iniKey = key == "iso" ? DiscIni.IsoKey : PackDef.ById(key!)!.IniKey;
        try {
            DiscIni.Write(_l.DiscIniPath, iniKey, path);
        } catch (Exception e) when (e is IOException or UnauthorizedAccessException) {
            _log.Line($"discs: disc.ini not written: {e.Message}");
            NoticeAsked?.Invoke(new Notice("disc.ini couldn't be written", e.Message, [Ok]));
            return;
        }
        _log.Line($"discs: disc.ini's {iniKey} set");
        if (PackDef.ById(key!) is { } def)
            lock (_gate)
                _discs[def.Id] = new DiscFound(path, DiscFrom.Picked, false);
        Say(key == "iso" ? "SSX 3's disc image is set: the game checks it at its next start."
                         : $"{PackDef.ById(key!)!.Name}'s disc image is set.", false);
    }

    static readonly NoticeButton Ok = new("OK", NoticeAction.Dismiss);

    // ---- conversions --------------------------------------------------------------------------------------------

    /// <summary>Queues <paramref name="packs"/> (Add, Update, Add the rest: the converter skips what is current),
    /// then the thumbnails' run.</summary>
    public void Convert(IReadOnlyList<PackDef> packs, bool thenPictures)
    {
        lock (_gate) {
            foreach (var p in packs)
                if (!_queue.Contains(p) && _runPack != p)
                    _queue.Add(p);
            _thumbsAfter |= thenPictures;
            if (_busy)
                return;
            _busy = true;
        }
        Show();
        _ = Task.Run(RunQueueAsync);
    }

    async Task RunQueueAsync()
    {
        bool any = false;
        try {
            while (true) {
                PackDef p;
                lock (_gate) {
                    if (_queue.Count == 0)
                        break;
                    p = _queue[0];
                }
                var outcome = await ConvertOneAsync(p);
                any |= outcome == 0 || outcome == 1;
                lock (_gate) {
                    _queue.Remove(p);
                    if (outcome == 3 && _deferRun) {
                        foreach (var q in _queue)
                            _save(_settings().WithNext(q, true));
                        _queue.Clear();
                    }
                }
            }
            bool due = !any && PicturesDue();       // (round AV2: nothing converted, a picture missing all the same)
            bool pictures;
            lock (_gate) {
                pictures = _thumbsAfter && !_deferRun && (any || due);
                _thumbsAfter = false;
                _deferRun = false;
            }
            if (pictures)
                await PicturesAsync();
        } finally {
            lock (_gate)
                _busy = false;
            Show();
            Ended();
        }
    }

    // one pack: the lock, the converter, the outcome; @return its exit code (-1: not started)
    async Task<int> ConvertOneAsync(PackDef p)
    {
        var disc = _discs.GetValueOrDefault(p.Id)?.Path;
        if (_tool is null || disc is null) {
            Say($"{p.Name}: choose its disc image first (Settings > Games).", true);
            return -1;
        }
        if (_gameOpen()) {
            Say($"SSX 3 is running: close it, then add {p.Name}'s courses.", true);
            _log.Line($"packs: {p.Name}: a game runs: not converted");
            return -1;
        }
        using var lk = await Task.Run(() => PackLock.TryWrite(_l.PacksDir, p, TimeSpan.FromSeconds(2)));
        if (lk is null) {
            lock (_gate)
                _held.Add(p.Id);
            Say($"{p.Name} is in use by SSX 3 (another window or user): close it, then try again.", true);
            _log.Line($"packs: {p.Name}: its lock is held (a game reads it): not converted");
            return -1;
        }
        if (Ini(p.IniKey) != disc) {
            try {                                   // a disc found beside SSX 3's: remembered (no game runs)
                DiscIni.Write(_l.DiscIniPath, p.IniKey, disc);
                _log.Line($"discs: disc.ini's {p.IniKey} set (the disc converted)");
            } catch (Exception e) when (e is IOException or UnauthorizedAccessException) {
                _log.Line($"discs: disc.ini not written: {e.Message}");
            }
        }
        lock (_gate) {
            _held.Remove(p.Id);
            _runPack = p;
            _jobDone = 0;
            _jobTotal = p.Courses;
            _jobCourse = "";
            _message = "";
        }
        var outDir = Path.Combine(_l.PacksDir, p.Id);
        var sw = System.Diagnostics.Stopwatch.StartNew();
        int failed = 0, done = 0, skipped = 0;
        string error = "";
        ConversionRun run;
        try {
            run = _tool.Convert(p, disc, outDir, line => {
                lock (_gate) {
                    switch (line.Kind) {
                    case "pack": _jobTotal = line.N; break;
                    case "course": _jobCourse = line.Text; _jobTotal = line.N; break;
                    case "done": _jobDone = line.I; _jobCourse = ""; done++; break;
                    case "skip": _jobDone = line.I; skipped++; break;
                    case "failed": _jobDone = line.I; _jobCourse = ""; failed++; break;
                    case "error": error = line.Text; break;
                    }
                }
                if (line.Kind is "course" or "done" or "failed" or "error")
                    _log.Line($"packs: converter: {line.Kind} {line.I} {line.N} {line.Engine} {line.Text}".TrimEnd());
                Show();
                if (line.Kind == "done" && done == 1)
                    Dispatcher.UIThread.Post(() => Milestone?.Invoke("converting"));
                if (line.Kind == "course" && _o.PlayNowAt > 0 && line.I == _o.PlayNowAt)
                    Dispatcher.UIThread.Post(() => Milestone?.Invoke("play-now"));
            });
        } catch (Exception e) when (e is System.ComponentModel.Win32Exception or InvalidOperationException) {
            lock (_gate)
                _runPack = null;
            Say($"The converter did not start ({e.Message}): verify the game's files in Settings > Updates.", true);
            return -1;
        }
        lock (_gate)
            _run = run;
        _log.Line($"packs: converting {p.Name} in place under its lock (pid in the job: {run.InJob})");
        Show();
        int code = await run.Exited;
        var tail = run.ErrTail;
        run.Dispose();
        lock (_gate) {
            _run = null;
            _runPack = null;
        }
        var after = PackInfo.Read(_l.PacksDir, p, _converter);
        _log.Line($"packs: {p.Name}: converter exit {code} in {sw.Elapsed.TotalSeconds:F0} s ({done} converted, "
                  + $"{skipped} kept, {failed} failed); now {after.State}, {after.Have} courses"
                  + (tail.Length > 0 && code is not 0 and not 3 ? $"; stderr: {tail}" : ""));
        var s = _settings();
        if (code == 3) {
            _save(s.WithNext(p, true));           // a cancel (Play now, finish next time) resumes at the next start
            Say($"{p.Name}: {after.Have} of {p.Courses} courses ready; the rest are added at the next start.", false);
        } else if (code == 0 && after.State == PackState.Ready) {
            _save(s.WithNext(p, false).WithTried(p, ""));
            Say("", false);                         // (its card says so)
        } else if (code == 2) {
            _save(s.WithNext(p, false));
            Say($"{p.Name}: {(error.Length > 0 ? error : "nothing could be added from its disc image.")}", true);
        } else {
            // some failed, or a mismatch left: logged; not tried again by itself with this converter (R-22)
            _save(s.WithNext(p, false).WithTried(p, _converter));
            Say($"{p.Name}: {failed} {(failed == 1 ? "course" : "courses")} failed; {after.Have} of {p.Courses} are "
                + $"ready. The log: TrackPacks\\{p.Id}.log.", true);
        }
        return code;
    }

    /// <summary>"Finish next time" and Play now: the conversion cancelled (the courses done stay), the rest put off to
    /// the next start; the thumbnails' run waits for that start too.</summary>
    public async Task FinishNextTimeAsync()
    {
        ConversionRun? run;
        lock (_gate) {
            run = _run;
            _deferRun = _busy;                      // (read and reset by the queue's task)
            if (run is null) {
                foreach (var q in _queue)
                    _save(_settings().WithNext(q, true));
                _queue.Clear();
            }
        }
        if (run is not null) {
            _log.Line("packs: finish next time: the conversion is cancelled (its stdin closed)");
            await run.CancelAsync(CancelGrace);
            await WaitIdleConversionAsync();
        }
        StopPictures("finish next time");
    }

    async Task WaitIdleConversionAsync()
    {
        for (int i = 0; i < 200 && Converting; i++)
            await Task.Delay(50);
    }

    /// <summary>Removes pack <paramref name="p"/>'s converted folder and log under its lock (never the disc image;
    /// the lock file stays, R-18).</summary>
    public async Task RemoveAsync(PackDef p)
    {
        if (Busy || _gameOpen()) {
            Say(_gameOpen() ? "Close SSX 3 first: the launcher changes the packs only while the game is closed."
                            : "Wait for the current work to end, then remove it.", true);
            return;
        }
        using var lk = await Task.Run(() => PackLock.TryWrite(_l.PacksDir, p, TimeSpan.FromSeconds(2)));
        if (lk is null) {
            Say($"{p.Name} is in use by SSX 3: close it, then try again.", true);
            return;
        }
        string? problem = null;
        await Task.Run(() => {
            foreach (var d in new[] { Path.Combine(_l.PacksDir, p.Id), Path.Combine(_l.PacksDir, p.Id + ".work") })
                try {
                    if (Directory.Exists(d))
                        AtomicFile.Retry(() => Directory.Delete(d, true));
                } catch (Exception e) when (e is IOException or UnauthorizedAccessException) {
                    problem = e.Message;
                }
            try {
                File.Delete(Path.Combine(_l.PacksDir, p.Id + ".log"));
            } catch (Exception e) when (e is IOException or UnauthorizedAccessException) {
            }
        });
        _save(_settings().WithNext(p, false).WithTried(p, ""));
        _log.Line($"packs: {p.Name} removed{(problem is null ? "" : " in part: " + problem)}");
        Say(problem is null ? $"{p.Name}'s courses were removed. Your disc image stays where it is."
                            : $"Not every file could be removed: {problem}", problem is not null);
    }

    // ---- the thumbnails' run ------------------------------------------------------------------------------------

    /// <summary>Settings > Games > Advanced's Make now: the thumbnails' run alone.</summary>
    public void MakePictures()
    {
        lock (_gate) {
            if (_busy)
                return;
            _busy = true;
        }
        _ = Task.Run(async () => {
            try {
                await PicturesAsync();
            } finally {
                lock (_gate)
                    _busy = false;
                Show();
                Ended();
            }
        });
    }

    async Task PicturesAsync()
    {
        var inst = Installed.Read(_l);
        if (inst.Status != InstallStatus.Ready || _gameOpen())
            return;
        if (PackDef.All.All(d => PackInfo.Read(_l.PacksDir, d, _converter).Have == 0))
            return;
        ThumbsRun run;
        int made = 0, failed = 0;
        try {
            run = ThumbsRun.Start(inst.Exe!, line => {
                lock (_gate) {
                    if (line.Kind == "thumb") {
                        _jobTotal = line.N;
                        _jobDone = line.I - 1;
                        _jobCourse = line.Engine;
                    } else if (line.Kind is "done" or "failed") {
                        _jobDone = line.I;
                        if (line.Kind == "done") made++; else failed++;
                    }
                }
                if (line.Kind is "done" or "failed")
                    _log.Line($"packs: the thumbnails' run: {line.Kind} {line.I} {line.N} {line.Engine} {line.Text}"
                              .TrimEnd());
                if (line.Kind == "thumb" && line.I == 1)
                    Dispatcher.UIThread.Post(() => Milestone?.Invoke("pictures"));
                Show();
            });
        } catch (Exception e) when (e is System.ComponentModel.Win32Exception or InvalidOperationException) {
            _log.Line($"packs: the thumbnails' run did not start: {e.Message}");
            return;
        }
        lock (_gate) {
            _thumbs = run;
            _jobDone = _jobTotal = 0;
            _jobCourse = "";
        }
        _log.Line($"packs: the thumbnails' run started (pid {run.ProcessId}, --thumbs-run)");
        Show();
        int code = await run.Exited;
        run.Dispose();
        if (code == 0)                              // round AV2: every picture made (or there already)
            _save(_settings() with { PicturesFor = PackPictures.Key(_l.PacksDir, _gameId) });
        lock (_gate) {
            _thumbs = null;
            _pictures = made + failed == 0 ? $"Checked at {DateTime.Now:HH:mm}: every picture was there."
                : $"{made} made at {DateTime.Now:HH:mm}" + (failed > 0 ? $", {failed} failed (the game tries again)"
                                                                      : "") + ".";
        }
        _log.Line($"packs: the thumbnails' run ended: exit {code}, {made} made, {failed} failed");
        Show();
    }

    /// <summary>Ends the thumbnails' run (Play, Quit): a thumbnail is written whole or made again later.</summary>
    public void StopPictures(string why)
    {
        ThumbsRun? t;
        lock (_gate)
            t = _thumbs;
        if (t is null)
            return;
        _log.Line($"packs: the thumbnails' run ended for {why}");
        t.Stop();
    }

    /// <summary>Play, Quit, an update: a conversion is cancelled and put off, the thumbnails' run ended, a search
    /// waited for (10 s at most).</summary>
    public async Task BeforePlayAsync(string why)
    {
        _log.Line($"packs: stopping for {why}");
        bool queued;
        lock (_gate)
            queued = _queue.Count > 0;
        if (Converting || queued)
            await FinishNextTimeAsync();
        StopPictures(why);
        for (int i = 0; i < 200 && Busy; i++)
            await Task.Delay(50);
    }

    void Ended()
    {
        Show();
        if (!Busy)
            Dispatcher.UIThread.Post(() => {
                Milestone?.Invoke("done");
                WorkEnded?.Invoke();
            });
    }
}

/// <summary>What a pack's row is doing.</summary>
public enum PackJob { None, Waiting, Converting }

/// <summary>The work the Track Packs panel shows.</summary>
public enum PackJobKind { None, Searching, Converting, Pictures }

/// <summary>One pack on the screens.</summary>
public sealed record PackRow(PackDef Pack, PackState State, int Have, long Megabytes, string DiscName, bool DiscGone,
                             PackJob Job, bool Held);

/// <summary>Home's Track Packs panel and Settings > Games (round L1B); while a pack is added or updated: the course, and
/// which of how many (round LC1).</summary>
public sealed record PacksView(bool Available, IReadOnlyList<PackRow> Packs, PackJobKind Job, string JobHead,
                               string JobBody, double? Progress, string Pictures, string Message, bool MessageBad,
                               bool Searching, string JobCourse = "", int JobAt = 0, int JobOf = 0)
{
    public static readonly PacksView None = new(false, [], PackJobKind.None, "", "", null, "", "", false, false);

    public PackRow? Row(PackDef p) => Packs.FirstOrDefault(r => r.Pack == p);

    /// <summary>Some pack work runs (no second job starts).</summary>
    public bool Busy => Job != PackJobKind.None || Packs.Any(r => r.Job != PackJob.None);
}

/// <summary>The discs (round L1B): SSX 3's image (disc.ini's iso_path; <paramref name="IsoGone"/>: no file there) and
/// the packs' discs.</summary>
public sealed record DiscsView(string Iso, DiscFound? Tricky, DiscFound? Og, bool Searching, bool IsoGone = false)
{
    public static readonly DiscsView None = new("", null, null, false);

    public DiscFound? Of(PackDef p) => p == PackDef.Og ? Og : Tricky;
}
