// Round L1c2: the update chain's state machine, the launcher side (DESIGN.md 2.2, 2.3, 2.5, 6.1; R-3, R-4, R-14).
//
// The install's truth, in launcher\:
//   state.txt     the channel, the highest seq accepted, the current game, the launcher's version (the commit point
//                 of a game switch: the game it names is the installed one)
//   manifest.txt  the newest accepted envelope: the seq floor (an equal seq only with its bytes) and the launcher
//                 part's truth; the first-install zip carries it and its first start seeds state.txt from it (R-3)
//   game.txt      only while a newer game waits (after a self-update that came first): the envelope whose game part
//                 is installed
//   check.txt     a full check is due (written before a switch, deleted once every file checked)
//   attempts.txt  the repairs done (once per release, R-14) and the self-update's failures (DESIGN.md 2.6 step 7)
//
// Every step either leaves the installed version as it was or ends with the new one switched: before state.txt's
// rewrite the old version is current and whole; a crash between manifest.txt's and state.txt's rewrites rolls forward
// at the next start (the new folder was complete and renamed before them). Leftovers (game\*.tmp, a game\<id> that
// isn't current, downloads, the self-update's folders) are deleted at each start.
namespace SSX3Plus.Core;

/// <summary>What a verified newer manifest asks for.</summary>
public enum PlanKind { UpToDate, Launcher, Game, SeqOnly, Held }

/// <summary>An update to make (or none), with the manifest and its envelope's bytes.</summary>
public sealed record UpdatePlan(PlanKind Kind, VerifiedManifest? Manifest, byte[]? Envelope, string Why)
{
    public static UpdatePlan None(string why) => new(PlanKind.UpToDate, null, null, why);
}

/// <summary>A verified envelope as stored: its bytes and what they say.</summary>
public sealed record StoredEnvelope(byte[] Bytes, VerifiedManifest Verified)
{
    public ReleaseManifest M => Verified.Manifest;
}

/// <summary>What the start found (DESIGN.md 2.5's leftovers and checks).</summary>
public sealed record StartReport(List<string> Notes, List<FileProblem> Problems, bool FullChecked, string? Problem);

public sealed class Updater
{
    readonly InstallLayout _l;
    readonly IReadOnlyList<TrustedKey> _keys;
    readonly Action<string> _log;

    public Updater(InstallLayout layout, IReadOnlyList<TrustedKey> keys, string runningVersion, Action<string> log)
    {
        _l = layout;
        _keys = keys;
        _log = log;
        RunningVersion = runningVersion;
    }

    public InstallLayout Layout => _l;
    public IReadOnlyList<TrustedKey> Keys => _keys;
    public string RunningVersion { get; }
    /// <summary>launcher\state.txt as read (null: not installed or malformed).</summary>
    public InstallState? State { get; private set; }
    /// <summary>launcher\manifest.txt, verified.</summary>
    public StoredEnvelope? Newest { get; private set; }
    /// <summary>The envelope whose game part is installed (game.txt, else manifest.txt when it names the game).</summary>
    public StoredEnvelope? GameTruth { get; private set; }

    /// <summary>Free bytes on the install's disk (a test replaces it: the disk-full stand-in).</summary>
    public Func<string, long> FreeBytes { get; set; } = DefaultFreeBytes;
    /// <summary>A game of this install runs (the launcher's own, or one started by hand): updates wait.</summary>
    public Func<bool> GameRunning { get; set; } = () => false;
    /// <summary>Test hook: called at each named step (SSX3PLUS_TEST_FAULT ends the process there).</summary>
    public Action<string>? Fault { get; set; }

    void Step(string name) => Fault?.Invoke(name);

    public static long DefaultFreeBytes(string path)
    {
        try {
            return new DriveInfo(Path.GetPathRoot(Path.GetFullPath(path))!).AvailableFreeSpace;
        } catch (Exception x) when (x is IOException or ArgumentException or UnauthorizedAccessException) {
            return long.MaxValue;
        }
    }

    /// <summary>The highest accepted manifest (R-3): state.txt's seq with the stored envelope's bytes when they are
    /// that seq's.</summary>
    public SeqFloor? Floor => State is null ? Newest is null ? null : SeqFloor.Of(Newest.Verified)
        : new SeqFloor(State.Seq, Newest is { } n && n.M.Seq == State.Seq ? n.Verified.Bytes : []);

    /// <summary>Opens an envelope with this launcher's keys: <paramref name="channel"/>, or (no state yet: the first
    /// start) the manifest's own.</summary>
    public StoredEnvelope Open(byte[] envelope, string? channel)
    {
        if (_keys.Count == 0)
            throw new UpdateException(UpdateError.NoKeys, "this launcher has no release keys built in");
        if (channel is null) {
            var (man, _) = Envelope.Parse(envelope);
            try {
                channel = ReleaseManifest.Parse(man).Channel;
            } catch (ManifestRefusedException) {
                channel = "";                       // the full check below names the fault
            }
        }
        return new StoredEnvelope(envelope, ManifestVerifier.Open(envelope, _keys, channel));
    }

    StoredEnvelope? ReadStored(string path, string? channel, List<string> notes)
    {
        byte[]? b;
        try {
            b = File.Exists(path) ? File.ReadAllBytes(path) : null;
        } catch (IOException x) {
            notes.Add($"{Path.GetFileName(path)}: {x.Message}");
            return null;
        }
        if (b is null)
            return null;
        try {
            return Open(b, channel);
        } catch (Exception x) when (x is ManifestRefusedException or UpdateException) {
            notes.Add($"launcher\\{Path.GetFileName(path)} refused: {x.Message}");
            return null;
        }
    }

    // ---- the start ---------------------------------------------------------------------------------------------

    /// <summary>This start seeded state.txt from the first-install envelope: the install's first start (or a lost
    /// state.txt). Round L1f: the welcome notice of a tester coming from 0.7.x (DESIGN.md 3.2).</summary>
    public bool Seeded { get; private set; }

    /// <summary>Each start (DESIGN.md 2.5): the leftovers deleted; state.txt read, seeded from the first-install
    /// envelope or rolled forward after a cut switch; the game's truth found; the full check when due
    /// (<paramref name="uncleanExit"/>: running.txt was left behind).</summary>
    public StartReport Start(bool uncleanExit, bool readOnly = false)
    {
        var notes = new List<string>();
        string? problem = null;
        bool journal = File.Exists(_l.JournalPath);
        if (!readOnly)
            Leftovers(notes, journal);

        InstallState? st = null;
        try {
            st = InstallState.Read(_l.StatePath);
        } catch (MalformedFileException x) {
            notes.Add($"state.txt is malformed ({x.Message}): rebuilt from manifest.txt if it can be");
        }
        var newest = ReadStored(_l.ManifestPath, st?.Channel, notes);
        var gameEnv = ReadStored(_l.GameEnvelopePath, st?.Channel, notes);
        bool full = uncleanExit || File.Exists(_l.CheckMarkPath);
        if (uncleanExit)
            notes.Add("the last launcher ended uncleanly: every file is checked");

        if (st is null && newest is not null) {
            // the first start of a first-install zip (R-3), or a lost state.txt (R-4): the one game\<id>\ whose
            // files match the verified envelope
            var src = gameEnv ?? newest;
            var id = src.M.Game.Id;
            if (Directory.Exists(_l.GameDir(id)) && UpdateFiles.Compare("game", _l.GameDir(id), src.M.Game.Files)
                                                    .Count == 0) {
                st = new InstallState(newest.M.Channel, newest.M.Seq, id, newest.M.Launcher.Version);
                if (!readOnly) {
                    st.Write(_l.StatePath);
                    Seeded = true;
                }
                notes.Add($"state.txt seeded from launcher\\manifest.txt: channel {st.Channel}, seq {st.Seq}, game {id}");
                full = true;
            } else {
                problem = $"game\\{id}\\ is missing or doesn't match the signed manifest: Install from a file";
            }
        }
        if (st is not null && newest is not null) {
            // a switch cut between manifest.txt and state.txt rolls forward: the new folder was whole before
            var nid = newest.M.Game.Id;
            if (nid != st.Game && gameEnv?.M.Game.Id != st.Game && Directory.Exists(_l.GameDir(nid))
                && UpdateFiles.Compare("game", _l.GameDir(nid), newest.M.Game.Files).Count == 0) {
                notes.Add($"a switch to {nid} was cut before state.txt: finished");
                st = st with { Game = nid };
                full = true;
            }
            st = st with { Seq = Math.Max(st.Seq, newest.M.Seq) };
            if (!readOnly && !st.Equals(InstallState.Read(_l.StatePath)))
                st.Write(_l.StatePath);
        }
        State = st;
        Newest = newest;
        GameTruth = st is null ? null : newest?.M.Game.Id == st.Game ? newest : gameEnv?.M.Game.Id == st.Game ? gameEnv
            : null;
        if (readOnly)
            return new StartReport(notes, [], false, problem);
        if (GameTruth == newest && gameEnv is not null && !journal) {
            UpdateFiles.TryDelete(_l.GameEnvelopePath);
            notes.Add("game.txt dropped: manifest.txt names the installed game");
        }
        if (st is not null && GameTruth is null && newest is not null)
            problem ??= $"no signed manifest names the installed game {st.Game}: Verify files can't check it";

        // game\<id>\ folders that aren't current (an update cut after its rename, an old version in use)
        if (st is not null && Directory.Exists(_l.GamesDir))
            foreach (var d in Directory.GetDirectories(_l.GamesDir)) {
                var name = Path.GetFileName(d);
                if (name != st.Game)
                    notes.Add(UpdateFiles.TryDeleteDir(d) ? $"deleted game\\{name}\\ (not current)"
                                                          : $"game\\{name}\\ is in use: deleted at a later start");
            }

        var problems = new List<FileProblem>();
        if (full && st is not null && GameTruth is not null) {
            var sw = System.Diagnostics.Stopwatch.StartNew();
            problems = Verify();
            if (problems.Count == 0)
                UpdateFiles.TryDelete(_l.CheckMarkPath);
            notes.Add($"full check: {(problems.Count == 0 ? "every file matches" : $"{problems.Count} problems")} "
                      + $"({sw.ElapsedMilliseconds} ms)");
        }
        foreach (var n in notes)
            _log("start: " + n);
        return new StartReport(notes, problems, full && GameTruth is not null, problem);
    }

    void Leftovers(List<string> notes, bool journal)
    {
        if (Directory.Exists(_l.GamesDir))
            foreach (var d in Directory.GetDirectories(_l.GamesDir, "*.tmp"))
                if (UpdateFiles.TryDeleteDir(d))
                    notes.Add($"deleted game\\{Path.GetFileName(d)}\\ (an unpack cut short)");
        if (Directory.Exists(_l.LauncherDir)) {
            foreach (var f in Directory.GetFiles(_l.LauncherDir, "*.tmp"))
                if (UpdateFiles.TryDelete(f))
                    notes.Add($"deleted launcher\\{Path.GetFileName(f)} (a write cut short)");
            foreach (var d in Directory.GetDirectories(_l.LauncherDir)) {
                var name = Path.GetFileName(d);
                bool selfUpdate = name == "next" || name.StartsWith("old-", StringComparison.Ordinal)
                                  || name.StartsWith("failed-", StringComparison.Ordinal);
                if (selfUpdate && !journal)
                    notes.Add(UpdateFiles.TryDeleteDir(d) ? $"deleted launcher\\{name}\\"
                                                          : $"launcher\\{name}\\ is in use: deleted at a later start");
            }
            if (!journal && File.Exists(_l.UpdateEnvelopePath) && UpdateFiles.TryDelete(_l.UpdateEnvelopePath))
                notes.Add("deleted launcher\\update-manifest.txt (a self-update cut before its journal)");
        }
        if (Directory.Exists(_l.DownloadsDir))
            foreach (var e in Directory.EnumerateFileSystemEntries(_l.DownloadsDir)) {
                if (e.EndsWith(".part", StringComparison.Ordinal))
                    continue;                       // resumed by the next download
                bool gone = Directory.Exists(e) ? UpdateFiles.TryDeleteDir(e) : UpdateFiles.TryDelete(e);
                if (gone)
                    notes.Add($"deleted downloads\\{Path.GetFileName(e)}");
            }
    }

    // ---- checking ----------------------------------------------------------------------------------------------

    /// <summary>Fetches the channel's envelope and decides (DESIGN.md 2.2's checks, then the seq rule).</summary>
    public async Task<UpdatePlan> CheckAsync(IUpdateSource src, CancellationToken ct)
    {
        if (State is null)
            throw new UpdateException(UpdateError.NotInstalled, "not installed here: Install from a file");
        var env = await src.EnvelopeAsync(ct).ConfigureAwait(false);
        return Consider(env, "the update source");
    }

    /// <summary>An envelope from anywhere (the source, a first-install zip): verified, the seq rule, decided.</summary>
    public UpdatePlan Consider(byte[] env, string from)
    {
        StoredEnvelope v;
        try {
            v = Open(env, State?.Channel);
            var outcome = SeqRule.Check(Floor, v.Verified);
            _log($"check: {from}: seq {v.M.Seq} ({outcome}), game {v.M.Game.Id}, launcher {v.M.Launcher.Version}, "
                 + $"signed by the {v.Verified.SignedBy.ToString().ToLowerInvariant()} key");
        } catch (ManifestRefusedException x) {
            _log($"check: {from}: refused: {x.Message}");
            if (x.NewerFormat)
                throw new UpdateException(UpdateError.NewLauncher, $"refused ({x.Message}): a newer launcher's release",
                                          x);
            throw new UpdateException(UpdateError.Refused, $"refused ({x.Message})", x);
        }
        return Decide(v);
    }

    /// <summary>What a verified manifest at or above the floor asks for: the launcher first when its files differ (a
    /// newer seq naming a lower version replaces it too: the seq orders releases, never the version strings), then
    /// the game; a manifest signed only by the backup key is used for its launcher part alone (DESIGN.md 2.2).</summary>
    public UpdatePlan Decide(StoredEnvelope v)
    {
        var m = v.M;
        bool launcherDiffers = LauncherDiffers(m);
        if (launcherDiffers) {
            var held = LauncherHeld(m.Launcher.Version);
            if (held is not null)
                return new UpdatePlan(PlanKind.Held, v.Verified, v.Bytes, held);
            return new UpdatePlan(PlanKind.Launcher, v.Verified, v.Bytes,
                                  $"launcher {RunningVersion} -> {m.Launcher.Version}");
        }
        if (v.Verified.SignedBy == KeyRole.Backup)
            return UpdatePlan.None("a recovery manifest (the backup key) for this launcher: its game part is not used");
        bool gameDiffers = State is null || m.Game.Id != State.Game || GameTruth is null
                           || !UpdateFiles.SameFiles(m.Game.Files, GameTruth.M.Game.Files);
        if (gameDiffers)
            return new UpdatePlan(PlanKind.Game, v.Verified, v.Bytes, $"game {State?.Game ?? "-"} -> {m.Game.Id}");
        if (Newest is null || !Newest.Bytes.AsSpan().SequenceEqual(v.Bytes))
            return new UpdatePlan(PlanKind.SeqOnly, v.Verified, v.Bytes, $"seq {m.Seq}: the same files");
        return UpdatePlan.None($"up to date (seq {m.Seq})");
    }

    /// <summary>The launcher's files differ from <paramref name="m"/>'s: another version, or (the stored manifest's
    /// launcher part not this one) the root files hashed.</summary>
    public bool LauncherDiffers(ReleaseManifest m)
    {
        if (m.Launcher.Version != RunningVersion)
            return true;
        if (Newest is { } n && n.M.Launcher.Version == RunningVersion
            && UpdateFiles.SameFiles(n.M.Launcher.Files, m.Launcher.Files))
            return false;
        return UpdateFiles.Compare("launcher", _l.Root, m.Launcher.Files).Count > 0;
    }

    /// <summary>DESIGN.md 2.6 step 7: a launcher version that failed its handover is tried again at the next 3
    /// starts, then only when a newer one is offered. -> why it is held, or null.</summary>
    public string? LauncherHeld(string version)
    {
        var a = Attempts.Read(_l.AttemptsPath);
        return a.LauncherFailed == version && a.LauncherFailures >= 4
            ? $"launcher {version} failed to take over {a.LauncherFailures} times: held until a newer one; the "
              + "website's release zip installs it by hand"
            : null;
    }

    // ---- the game: install and switch (DESIGN.md 2.5) ------------------------------------------------------------

    /// <summary>Downloads the plan's game zip into downloads\ (free space checked first).</summary>
    public async Task<ZipInput> DownloadGameAsync(IUpdateSource src, ReleaseManifest m, Action<long, long>? progress,
                                                  CancellationToken ct)
    {
        var part = Path.Combine(_l.DownloadsDir, m.Game.Zip.Name + ".part");
        long have = File.Exists(part) ? new FileInfo(part).Length : 0;
        NeedSpace(m.Game.Zip.Size - have + m.Game.Files.Values.Sum(f => f.Size), "the download and its unpacking");
        var zip = await Downloader.FetchAsync(src, m.Game.Zip, _l.DownloadsDir, progress, _log, ct)
                                  .ConfigureAwait(false);
        Step("downloaded");
        return new ZipInput(zip, $"ssx3-game-{m.Game.Id}/", Downloaded: true);
    }

    void NeedSpace(long bytes, string what)
    {
        long free = FreeBytes(_l.Root), need = bytes + (16L << 20);
        if (free < need)
            throw new UpdateException(UpdateError.DiskFull, $"not enough free space for {what}: {need >> 20} MB "
                                                            + $"needed, {free >> 20} MB free");
    }

    /// <summary>Unpacks the game part from <paramref name="zip"/> into game\&lt;id&gt;.tmp\, renames it, switches
    /// state.txt and manifest.txt, deletes the old version, and checks every new file. -> the full check's problems
    /// (none: the switch is done and whole).</summary>
    public List<FileProblem> InstallGame(StoredEnvelope v, ZipInput zip, Action<long, long>? progress = null,
                                         CancellationToken ct = default)
    {
        var m = v.M;
        if (v.Verified.SignedBy != KeyRole.Release)
            throw new UpdateException(UpdateError.Refused, "a game part is installed only from the release key");
        if (GameRunning())
            throw new UpdateException(UpdateError.GameRunning, "SSX 3 is running: the update waits until it closes");
        var id = m.Game.Id;
        var old = State?.Game;
        long total = m.Game.Files.Values.Sum(f => f.Size), done = 0;
        NeedSpace(total, "the unpacked version");
        if (old == id) {                            // the same id with other files: only those replaced
            RepairFiles(v, zip, UpdateFiles.Compare("game", _l.GameDir(id), m.Game.Files));
            Switch(v);
            return FullCheck();
        }
        var tmp = _l.GameDir(id) + ".tmp";
        UpdateFiles.DeleteDir(tmp);
        UpdateFiles.Unpack(zip, m.Game.Files, tmp, null, n => progress?.Invoke(done += n, total), ct);
        _log($"install: game\\{id}.tmp\\ unpacked and flushed ({m.Game.Files.Count} files, {total} bytes)");
        Step("unpacked");
        UpdateFiles.DeleteDir(_l.GameDir(id));
        AtomicFile.Retry(() => Directory.Move(tmp, _l.GameDir(id)));
        _log($"install: game\\{id}\\ in place");
        Step("renamed");
        Switch(v);
        if (old is not null && old != id)
            try {
                UpdateFiles.DeleteDir(_l.GameDir(old));
                _log($"install: game\\{old}\\ deleted");
            } catch (Exception x) when (x is IOException or UnauthorizedAccessException) {
                _log($"install: game\\{old}\\ is in use ({x.Message}): deleted at a later start");
            }
        if (zip.Downloaded)
            UpdateFiles.TryDelete(zip.Path);
        return FullCheck();
    }

    /// <summary>DESIGN.md 2.5 step 5: manifest.txt, then state.txt (the commit point), each through a flushed
    /// temporary file and a replacing rename; game.txt dropped.</summary>
    void Switch(StoredEnvelope v)
    {
        var m = v.M;
        AtomicFile.Write(_l.CheckMarkPath, System.Text.Encoding.ASCII.GetBytes(m.Game.Id + "\n"));
        AtomicFile.Write(_l.ManifestPath, v.Bytes);
        Step("switch-manifest");
        var st = new InstallState(m.Channel, Math.Max(m.Seq, State?.Seq ?? 0), m.Game.Id,
                                  State?.Launcher ?? m.Launcher.Version);
        st.Write(_l.StatePath);
        if (File.Exists(_l.GameEnvelopePath))
            AtomicFile.Retry(() => File.Delete(_l.GameEnvelopePath));
        _log($"switch: state.txt names game {m.Game.Id} (seq {st.Seq}); manifest.txt is seq {m.Seq}");
        State = st;
        Newest = GameTruth = v;
        Step("switched");
    }

    /// <summary>A newer seq with the same files (a re-issue of the installed release): stored, the floor raised.</summary>
    public void AcceptSeq(StoredEnvelope v)
    {
        AtomicFile.Write(_l.ManifestPath, v.Bytes);
        var st = State! with { Seq = Math.Max(State!.Seq, v.M.Seq) };
        st.Write(_l.StatePath);
        if (File.Exists(_l.GameEnvelopePath))
            UpdateFiles.TryDelete(_l.GameEnvelopePath);
        State = st;
        Newest = GameTruth = v;
        _log($"check: seq {v.M.Seq} accepted (the same files)");
    }

    /// <summary>Every file of the version folder (and the launcher's at the root, when the stored manifest is this
    /// launcher's); check.txt deleted when all match.</summary>
    public List<FileProblem> FullCheck()
    {
        var sw = System.Diagnostics.Stopwatch.StartNew();
        var bad = Verify();
        if (bad.Count == 0)
            UpdateFiles.TryDelete(_l.CheckMarkPath);
        _log($"full check: {(bad.Count == 0 ? "every file matches" : string.Join(", ", bad.Take(8)))} "
             + $"({sw.ElapsedMilliseconds} ms)");
        return bad;
    }

    /// <summary>Verify files (DESIGN.md 2.5's checks, 6.1): the game's files against the envelope naming it, the
    /// launcher's root files against manifest.txt when it names this launcher.</summary>
    public List<FileProblem> Verify(Action<long>? hashed = null)
    {
        if (State is null || GameTruth is null)
            throw new UpdateException(UpdateError.NoManifest, "no signed manifest names the installed game");
        var bad = UpdateFiles.Compare("game", _l.GameDir(State.Game), GameTruth.M.Game.Files, hashed);
        if (Newest is { } n && n.M.Launcher.Version == RunningVersion && n.Verified.SignedBy == KeyRole.Release
            || Newest is { Verified.SignedBy: KeyRole.Backup })
            bad.AddRange(UpdateFiles.Compare("launcher", _l.Root, Newest!.M.Launcher.Files, hashed));
        return bad;
    }

    /// <summary>The files Play checks (DESIGN.md 6.1): ssx3.exe and its SDL3.dll. -> the problems.</summary>
    public List<FileProblem> PlayCheck()
    {
        if (State is null || GameTruth is null)
            return [];
        var only = GameTruth.M.Game.Files.Where(f => f.Key is "ssx3.exe" or "SDL3.dll")
                                          .ToDictionary(f => f.Key, f => f.Value, StringComparer.Ordinal);
        return UpdateFiles.Compare("game", _l.GameDir(State.Game), only);
    }

    // ---- Repair (R-14: only when the player asks, once per release) ------------------------------------------------

    /// <summary>Whether this release's game was repaired already.</summary>
    public bool RepairedAlready => State is not null && Attempts.Read(_l.AttemptsPath).Repaired == State.Game;

    /// <summary>Downloads the installed game's zip (the stored manifest names it) for a repair.</summary>
    public Task<ZipInput> DownloadForRepairAsync(IUpdateSource src, Action<long, long>? progress, CancellationToken ct)
    {
        if (GameTruth is null)
            throw new UpdateException(UpdateError.NoManifest, "no signed manifest names the installed game");
        return DownloadGameAsync(src, GameTruth.M, progress, ct);
    }

    /// <summary>Repair: the game's missing or changed files from <paramref name="zip"/> (checked, flushed), moved
    /// into place; then the full check. Once per release.</summary>
    public List<FileProblem> Repair(ZipInput zip, IReadOnlyList<FileProblem> problems)
    {
        if (State is null || GameTruth is null)
            throw new UpdateException(UpdateError.NoManifest, "no signed manifest names the installed game");
        if (RepairedAlready)
            throw new UpdateException(UpdateError.Repaired, "this release was repaired once already: if Windows "
                + "Security removed the file again, see its Protection history; the website's zip reinstalls it");
        if (GameRunning())
            throw new UpdateException(UpdateError.GameRunning, "SSX 3 is running: close it to repair");
        RepairFiles(GameTruth, zip, problems.Where(p => p.Part == "game").ToList());
        var a = Attempts.Read(_l.AttemptsPath);
        (a with { Repaired = State.Game }).Write(_l.AttemptsPath);
        if (zip.Downloaded)
            UpdateFiles.TryDelete(zip.Path);
        return FullCheck();
    }

    void RepairFiles(StoredEnvelope v, ZipInput zip, IReadOnlyList<FileProblem> problems)
    {
        var id = v.M.Game.Id;
        var names = problems.Select(p => p.Path).ToHashSet(StringComparer.Ordinal);
        var stage = Path.Combine(_l.DownloadsDir, "repair-" + id);
        UpdateFiles.DeleteDir(stage);
        UpdateFiles.Unpack(zip, v.M.Game.Files, stage, names);
        foreach (var rel in names.Order(StringComparer.Ordinal)) {
            var to = Path.Combine(_l.GameDir(id), rel.Replace('/', Path.DirectorySeparatorChar));
            Directory.CreateDirectory(Path.GetDirectoryName(to)!);
            var from = Path.Combine(stage, rel.Replace('/', Path.DirectorySeparatorChar));
            AtomicFile.Retry(() => File.Move(from, to, true));
            _log($"repair: {rel} restored");
            Step("repaired-file");
        }
        UpdateFiles.TryDeleteDir(stage);
    }

    // ---- Install from a file (DESIGN.md 2.3) -------------------------------------------------------------------

    /// <summary>What a zip given by the player is: the first-install zip (its envelope inside, verified) or a game
    /// update zip a stored manifest names.</summary>
    public sealed record FileOffer(UpdatePlan Plan, ZipInput Game, ZipInput Launcher, StoredEnvelope? Envelope);

    /// <summary>Opens a release zip offline: the first-install zip's launcher\manifest.txt verified and its members
    /// exactly the two parts' files plus the envelope and README.txt; a game update zip only when the stored
    /// manifest (or the installed game's) names its exact bytes.</summary>
    public FileOffer OpenFile(string path)
    {
        string top;
        byte[]? env;
        using (var z = UpdateFiles.OpenZip(path)) {
            top = UpdateFiles.TopOf(z);
            env = UpdateFiles.ReadMember(z, $"{top}/launcher/manifest.txt", Envelope.MaxBytes);
        }
        if (env is not null && top.StartsWith("ssx3-", StringComparison.Ordinal)) {
            var plan = Consider(env, Path.GetFileName(path));
            var v = Open(env, State?.Channel);
            var m = v.M;
            if (top != $"ssx3-{m.Game.Id}")
                throw new UpdateException(UpdateError.Zip, $"the top folder {top} doesn't name the game {m.Game.Id}");
            var g = new ZipInput(path, $"{top}/game/{m.Game.Id}/");
            var l = new ZipInput(path, $"{top}/", rel => rel.StartsWith("game/", StringComparison.Ordinal)
                                                         || rel is "launcher/manifest.txt" or "README.txt");
            using (var z = UpdateFiles.OpenZip(path)) {
                UpdateFiles.Members(z, g, m.Game.Files);
                UpdateFiles.Members(z, l, m.Launcher.Files);
                foreach (var e in z.Entries) {
                    var rel = e.FullName[(top.Length + 1)..];
                    if (!rel.StartsWith("game/", StringComparison.Ordinal) && rel is not ("launcher/manifest.txt"
                        or "README.txt") && !m.Launcher.Files.ContainsKey(rel))
                        throw new UpdateException(UpdateError.Zip, $"'{rel}' is not a file the manifest names");
                    if (rel.StartsWith("game/", StringComparison.Ordinal)
                        && !rel.StartsWith($"game/{m.Game.Id}/", StringComparison.Ordinal))
                        throw new UpdateException(UpdateError.Zip, $"'{rel}' is not under game/{m.Game.Id}/");
                }
            }
            _log($"file: {Path.GetFileName(path)}: a first-install zip of {m.Game.Id}, seq {m.Seq}: {plan.Kind}");
            return new FileOffer(plan, g, l, v);
        }
        foreach (var s in new[] { Newest, GameTruth }) {
            if (s is null || top != $"ssx3-game-{s.M.Game.Id}")
                continue;
            var info = new FileInfo(path);
            if (info.Length != s.M.Game.Zip.Size || UpdateFiles.Sha256Of(path) != s.M.Game.Zip.Sha256)
                continue;
            var g = new ZipInput(path, top + "/");
            var kind = State?.Game == s.M.Game.Id ? PlanKind.UpToDate : PlanKind.Game;
            _log($"file: {Path.GetFileName(path)}: the game zip of {s.M.Game.Id} (seq {s.M.Seq}): {kind}");
            return new FileOffer(new UpdatePlan(kind, s.Verified, s.Bytes, "a game zip the stored manifest names"),
                                 g, g, s);
        }
        throw new UpdateException(UpdateError.Refused, $"{Path.GetFileName(path)} is neither a first-install zip nor "
                                                      + "a game zip the stored manifest names");
    }
}

/// <summary>launcher\attempts.txt: the release repaired (once per release) and the self-update's failures.</summary>
public sealed record Attempts(string Repaired, string LauncherFailed, int LauncherFailures, int LastAttempt)
{
    const string Header = "SSX3+ Launcher: repairs and self-update attempts (DESIGN.md 2.5, 2.6)";

    public static Attempts Read(string path)
    {
        try {
            if (AtomicFile.ReadSmall(path) is not { } b)
                return new("", "", 0, 0);
            var m = KeyValueText.Parse(b);
            return new(m.GetValueOrDefault("repaired", ""), m.GetValueOrDefault("launcher_failed", ""),
                       int.TryParse(m.GetValueOrDefault("launcher_failures", "0"), out int f) ? f : 0,
                       int.TryParse(m.GetValueOrDefault("last_attempt", "0"), out int n) ? n : 0);
        } catch (MalformedFileException) {
            return new("", "", 0, 0);
        }
    }

    public void Write(string path) => AtomicFile.Write(path, KeyValueText.Format(Header, [
        new("repaired", Repaired), new("launcher_failed", LauncherFailed),
        new("launcher_failures", LauncherFailures.ToString(System.Globalization.CultureInfo.InvariantCulture)),
        new("last_attempt", LastAttempt.ToString(System.Globalization.CultureInfo.InvariantCulture))]));
}
