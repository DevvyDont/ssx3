// Round L1c2: the launcher's self-update, its handover and journal (DESIGN.md 2.6, R-2, R-17).
//
// 1. The launcher's zip is downloaded and its files unpacked into launcher\next\ (exact, flushed, hashed); the
//    envelope naming it is kept as launcher\update-manifest.txt.
// 2. The journal, launcher\update.txt (the attempt n, the versions, every file that changes with its old and new
//    SHA-256, the exe last), is written and flushed before the first move. Where each file is and its hash say how far
//    the moves got: no step marks.
// 3. The moves, back-to-back pairs: the running file into launcher\old-<n>\, the new one in (renaming a running
//    exe and its loaded DLLs is allowed on Windows; overwriting or deleting them is not: LR's measure). Since round
//    LT the launcher is a folder publish (the root's SSX3Plus.exe, launcher\bin\): the same moves, file by file and
//    the root exe last; between two builds only the files whose bytes differ move. A whole-folder swap of
//    launcher\bin\ can't be: Windows refuses to rename a folder while any file in it is open (the running launcher's
//    own), so the journal makes the file moves recoverable at any point instead.
// 4. The old launcher starts the new one with --updated <n> and waits for the event
//    Local\SSX3Plus.Updated.<install id>.<n>, which the new one sets only after its proof: state.txt read, the
//    update-manifest verified with its own compiled-in keys and the seq rule, its version the manifest's, every root
//    file the manifest's, and (when the source answers) the current envelope verified too.
// 5. Success: the old one exits; the new one takes the lock, commits (manifest.txt, state.txt; game.txt keeps the
//    installed game's envelope while the newer game waits) and deletes old-<n>\. Failure (no event in 60 s, or the
//    new process exits first): the new process ended first, then the files moved back and the new ones to
//    failed-<n>\; not ended: nothing restored, the journal kept.
// 6. At any start with a journal: the new version with every root file its manifest's finishes (proof, commit);
//    otherwise the files go back. A launcher started as launcher\bin\SSX3Plus.exe (README.txt's way, when the root exe
//    is missing: round LT) moves the files back and starts the root exe.
using System.Diagnostics;
using System.Reflection;
using System.Text;

namespace SSX3Plus.Core;

/// <summary>One file of a self-update: its path under the install, its SHA-256 before (null: new) and after (null:
/// removed).</summary>
public sealed record JournalFile(string Path, string? Old, string? New);

/// <summary>launcher\update.txt.</summary>
public sealed record Journal(int N, string From, string To, IReadOnlyList<JournalFile> Files)
{
    const string Magic = "ssx3plus-journal 1";

    public byte[] Format()
    {
        var sb = new StringBuilder();
        sb.Append(Magic).Append('\n').Append($"attempt {N}\nfrom {From}\nto {To}\n");
        foreach (var f in Files)
            sb.Append($"file {f.Path} {f.Old ?? "-"} {f.New ?? "-"}\n");
        return Encoding.ASCII.GetBytes(sb.ToString());
    }

    public static Journal Parse(byte[] b)
    {
        var lines = Encoding.ASCII.GetString(b).Split('\n', StringSplitOptions.RemoveEmptyEntries);
        if (lines.Length < 4 || lines[0] != Magic || !lines[1].StartsWith("attempt ", StringComparison.Ordinal)
            || !int.TryParse(lines[1][8..], out int n) || !lines[2].StartsWith("from ", StringComparison.Ordinal)
            || !lines[3].StartsWith("to ", StringComparison.Ordinal))
            throw new MalformedFileException("not a self-update journal");
        string from = lines[2][5..], to = lines[3][3..];
        if (!Names.IsLauncherVersion(from) || !Names.IsLauncherVersion(to))
            throw new MalformedFileException("the journal's versions are not versions");
        var files = new List<JournalFile>();
        foreach (var l in lines.Skip(4)) {
            var p = l.Split(' ');
            if (p.Length != 4 || p[0] != "file")
                throw new MalformedFileException($"a journal line '{l}'");
            try {
                ManifestPaths.Check(p[1]);
            } catch (ManifestRefusedException x) {
                throw new MalformedFileException(x.Message);
            }
            files.Add(new(p[1], p[2] == "-" ? null : p[2], p[3] == "-" ? null : p[3]));
        }
        return new Journal(n, from, to, files);
    }

    public static Journal? Read(string path) => File.Exists(path) ? Parse(File.ReadAllBytes(path)) : null;
}

/// <summary>How the handover ended (DESIGN.md 2.6 steps 6-7).</summary>
public enum HandoverResult { Signalled, ExitedFirst, TimedOutEnded, TimedOutNotEnded, StartFailed }

/// <summary>Starts the new launcher and waits for its proof (the process part: Windows; the tests fake it).</summary>
public interface IHandover
{
    HandoverResult Run(string exe, int n, TimeSpan timeout);
}

/// <summary>What a start with a journal did.</summary>
public enum RecoverResult { None, Finished, Reverted, RevertedRestart, Unreadable }

public sealed class SelfUpdater(Updater u, Action<string> log)
{
    public const string ExeName = "SSX3Plus.exe";
    InstallLayout L => u.Layout;

    /// <summary>Test hook: as <see cref="Updater.Fault"/>.</summary>
    public Action<string>? Fault { get; set; }
    /// <summary>This process's exe (a test sets it).</summary>
    public Func<string?> ProcessPath { get; set; } = () => Environment.ProcessPath;

    void Step(string name) => Fault?.Invoke(name);

    string RootPath(string rel) => Path.Combine(L.Root, rel.Replace('/', Path.DirectorySeparatorChar));
    static string Under(string dir, string rel) => Path.Combine(dir, rel.Replace('/', Path.DirectorySeparatorChar));

    /// <summary>Whether this launcher runs from the install's root (a development run elsewhere never replaces
    /// itself).</summary>
    public bool RunsFromRoot => ProcessPath() is { } p
        && string.Equals(Path.GetFullPath(p), L.ExePath, OperatingSystem.IsWindows()
                         ? StringComparison.OrdinalIgnoreCase : StringComparison.Ordinal);

    /// <summary>Loads every assembly the loaded ones reference (-> how many were loaded now). .NET loads an assembly
    /// from its path at its first use: once the files have moved (the moves, a revert, a recovery), a first use finds
    /// another version's file or none (measured with the single-file exe, round L1c2: FileNotFoundException for
    /// System.Diagnostics.Process after a recovery; the folder publish of round LT loads launcher\bin\'s files the
    /// same way). So all of them before the first move.</summary>
    [System.Diagnostics.CodeAnalysis.UnconditionalSuppressMessage("Trimming", "IL2026",
        Justification = "a reference the trimmer removed is never used, and its failed load is skipped")]
    public static int Preload()
    {
        var seen = new HashSet<string>(StringComparer.Ordinal);
        var todo = new Stack<Assembly>();
        foreach (var a in AppDomain.CurrentDomain.GetAssemblies())
            if (seen.Add(a.GetName().Name ?? ""))
                todo.Push(a);
        int n = 0;
        while (todo.Count > 0)
            foreach (var r in todo.Pop().GetReferencedAssemblies())
                if (seen.Add(r.Name ?? "")) {
                    try {
                        todo.Push(Assembly.Load(r));
                        n++;
                    } catch (Exception e) when (e is FileNotFoundException or FileLoadException
                                                     or BadImageFormatException) {
                        // trimmed away: never used
                    }
                }
        return n;
    }

    /// <summary>Downloads the launcher's zip into downloads\.</summary>
    public async Task<ZipInput> DownloadAsync(IUpdateSource src, ReleaseManifest m, Action<long, long>? progress,
                                              CancellationToken ct)
    {
        var zip = await Downloader.FetchAsync(src, m.Launcher.Zip, L.DownloadsDir, progress, log, ct)
                                  .ConfigureAwait(false);
        return new ZipInput(zip, $"ssx3-launcher-{m.Launcher.Version}/", Downloaded: true);
    }

    /// <summary>Steps 1-2: launcher\next\ unpacked and checked, update-manifest.txt, the journal flushed.</summary>
    public Journal Prepare(StoredEnvelope v, ZipInput zip)
    {
        var m = v.M;
        UpdateFiles.DeleteDir(L.NextDir);
        UpdateFiles.Unpack(zip, m.Launcher.Files, L.NextDir);
        AtomicFile.Write(L.UpdateEnvelopePath, v.Bytes);
        log($"self-update: launcher\\next\\ holds {m.Launcher.Version}'s {m.Launcher.Files.Count} files (checked)");
        Step("next-ready");
        var a = Attempts.Read(L.AttemptsPath);
        int n = a.LastAttempt + 1;
        (a with { LastAttempt = n }).Write(L.AttemptsPath);
        var old = u.Newest?.M.Launcher.Files.Keys ?? [];
        var files = new List<JournalFile>();
        foreach (var p in m.Launcher.Files.Keys.Union(old).Distinct(StringComparer.Ordinal)
                           .OrderBy(p => p == ExeName ? 1 : 0).ThenBy(p => p, StringComparer.Ordinal)) {
            var now = UpdateFiles.Sha256Of(RootPath(p));
            var next = m.Launcher.Files.TryGetValue(p, out var e) ? e.Sha256 : null;
            if (now != next)
                files.Add(new(p, now, next));
        }
        var j = new Journal(n, u.RunningVersion, m.Launcher.Version, files);
        AtomicFile.Write(L.JournalPath, j.Format());
        log($"self-update: journal {n}: {u.RunningVersion} -> {m.Launcher.Version}, {files.Count} files move");
        Step("journal");
        return j;
    }

    /// <summary>Step 3: each file out to old-&lt;n&gt;\ and the new one in, the exe last (its gap: two renames).</summary>
    public void MoveIn(Journal j)
    {
        log($"self-update: {Preload()} assemblies loaded before the moves (the exe moves)");
        var old = L.OldDir(j.N);
        foreach (var f in j.Files) {
            var root = RootPath(f.Path);
            if (f.Old is not null && File.Exists(root)) {
                UpdateFiles.MoveFile(root, Under(old, f.Path));
                if (f.Path == ExeName)
                    Step("exe-out");
            }
            if (f.New is not null)
                UpdateFiles.MoveFile(Under(L.NextDir, f.Path), root);
        }
        log($"self-update: {j.Files.Count} files moved in (the old ones in launcher\\old-{j.N}\\)");
        Step("moved");
    }

    /// <summary>Steps 4-7 on the old launcher's side: true when the new one proved itself (the old one exits at
    /// once); otherwise the files are back (or, the new process not ended, the journal kept) and
    /// <paramref name="why"/> says so.</summary>
    public bool Handover(IHandover h, Journal j, TimeSpan timeout, out string why)
    {
        var r = h.Run(L.ExePath, j.N, timeout);
        log($"self-update: the handover: {r}");
        switch (r) {
        case HandoverResult.Signalled:
            why = "";
            return true;
        case HandoverResult.TimedOutNotEnded:
            why = $"the new launcher {j.To} didn't answer and couldn't be ended: nothing restored; the next start "
                  + "finishes or undoes it";
            return false;
        default:
            Revert(j);
            why = $"the new launcher {j.To} " + (r switch {
                HandoverResult.ExitedFirst => "closed before proving it can update",
                HandoverResult.StartFailed => "didn't start",
                _ => "didn't answer in time and was ended",
            }) + $": launcher {j.From} is back";
            return false;
        }
    }

    /// <summary>Step 7's restore: the new files to failed-&lt;n&gt;\, the old ones back from old-&lt;n&gt;\, the
    /// journal deleted, the failure counted.</summary>
    public void Revert(Journal j)
    {
        var old = L.OldDir(j.N);
        var failed = L.FailedDir(j.N);
        foreach (var f in j.Files.Reverse()) {
            var root = RootPath(f.Path);
            if (f.New is not null && File.Exists(root) && UpdateFiles.Sha256Of(root) == f.New)
                UpdateFiles.MoveFile(root, Under(failed, f.Path));
            var saved = Under(old, f.Path);
            if (f.Old is not null && File.Exists(saved)) {
                if (File.Exists(root))
                    AtomicFile.Retry(() => File.Delete(root));
                UpdateFiles.MoveFile(saved, root);
            }
        }
        UpdateFiles.TryDeleteDir(L.NextDir);
        UpdateFiles.TryDelete(L.UpdateEnvelopePath);
        AtomicFile.Retry(() => File.Delete(L.JournalPath));
        var a = Attempts.Read(L.AttemptsPath);
        int fails = a.LauncherFailed == j.To ? a.LauncherFailures + 1 : 1;
        (a with { LauncherFailed = j.To, LauncherFailures = fails }).Write(L.AttemptsPath);
        log($"self-update: reverted to {j.From} (the new files in launcher\\failed-{j.N}\\; {j.To} failed {fails} "
            + (fails == 1 ? "time)" : "times)"));
    }

    /// <summary>Step 5's proof, on the new launcher's side: null when proven, else why not. The fetched envelope
    /// (when the source answered) must open with this launcher's keys too.</summary>
    public string? Prove(int n, byte[]? fetched)
    {
        try {
            var j = Journal.Read(L.JournalPath);
            if (j is null || j.N != n)
                return $"no journal {n}";
            if (j.To != u.RunningVersion)
                return $"the journal names {j.To}, this launcher is {u.RunningVersion}";
            if (u.State is null)
                return "state.txt is missing";
            var v = u.Open(File.ReadAllBytes(L.UpdateEnvelopePath), u.State.Channel);
            SeqRule.Check(u.Floor, v.Verified);
            if (v.M.Launcher.Version != u.RunningVersion)
                return $"the manifest names launcher {v.M.Launcher.Version}";
            var bad = UpdateFiles.Compare("launcher", L.Root, v.M.Launcher.Files);
            if (bad.Count > 0)
                return $"the root files aren't the manifest's: {string.Join(", ", bad.Take(4))}";
            if (fetched is not null) {
                try {
                    u.Open(fetched, u.State.Channel);
                } catch (ManifestRefusedException x) when (x.Code is not (RefusalCode.Channel or RefusalCode.Seq)) {
                    return $"the source's envelope doesn't open with this launcher's keys: {x.Message}";
                }
            }
            return null;
        } catch (Exception x) when (x is ManifestRefusedException or UpdateException or MalformedFileException
                                    or IOException) {
            return x.Message;
        }
    }

    /// <summary>Step 6, the new launcher holding the lock: manifest.txt and state.txt name it; game.txt keeps the
    /// installed game's envelope when the manifest's game part isn't installed yet; old-&lt;n&gt;\, next\, the
    /// journal deleted.</summary>
    public void Commit(Journal j)
    {
        var env = File.ReadAllBytes(L.UpdateEnvelopePath);
        var v = u.Open(env, u.State!.Channel);
        var installed = u.GameTruth;
        bool gamePending = v.Verified.SignedBy == KeyRole.Backup || installed is null
                           || v.M.Game.Id != u.State.Game
                           || !UpdateFiles.SameFiles(v.M.Game.Files, installed.M.Game.Files);
        if (gamePending && installed is not null && !File.Exists(L.GameEnvelopePath))
            AtomicFile.Write(L.GameEnvelopePath, installed.Bytes);
        AtomicFile.Write(L.ManifestPath, env);
        Step("new-commit");
        (u.State with { Seq = Math.Max(u.State.Seq, v.M.Seq), Launcher = v.M.Launcher.Version }).Write(L.StatePath);
        try {
            UpdateFiles.DeleteDir(L.OldDir(j.N));
        } catch (Exception x) when (x is IOException or UnauthorizedAccessException) {
            log($"self-update: launcher\\old-{j.N}\\ still in use ({x.Message}): deleted at a later start");
        }
        UpdateFiles.TryDeleteDir(L.NextDir);
        UpdateFiles.TryDelete(L.UpdateEnvelopePath);
        AtomicFile.Retry(() => File.Delete(L.JournalPath));
        var a = Attempts.Read(L.AttemptsPath);
        (a with { LauncherFailed = "", LauncherFailures = 0 }).Write(L.AttemptsPath);
        log($"self-update: launcher {j.To} committed (seq {v.M.Seq}){(gamePending ? "; its game part waits" : "")}");
    }

    /// <summary>Step 8, at a start with a journal (not this process's own handover): finish when this is the new
    /// version and every root file is its manifest's, else move the files back.</summary>
    public RecoverResult Recover(byte[]? fetched)
    {
        log($"self-update: {Preload()} assemblies loaded before the recovery (the exe may move)");
        Journal? j;
        try {
            j = Journal.Read(L.JournalPath);
        } catch (MalformedFileException x) {
            log($"self-update: the journal is unreadable ({x.Message}): left as it is");
            return RecoverResult.Unreadable;
        }
        if (j is null)
            return RecoverResult.None;
        bool allNew = j.Files.All(f => f.New is null ? !File.Exists(RootPath(f.Path))
                                                     : UpdateFiles.Sha256Of(RootPath(f.Path)) == f.New);
        log($"self-update: journal {j.N} found ({j.From} -> {j.To}); this is {u.RunningVersion}; the root files are "
            + (allNew ? "all new" : "not all new"));
        if (allNew && u.RunningVersion == j.To && RunsFromRoot) {
            var why = Prove(j.N, fetched);
            if (why is null) {
                Commit(j);
                return RecoverResult.Finished;
            }
            log($"self-update: the proof failed: {why}");
        }
        Revert(j);
        return u.RunningVersion == j.From ? RecoverResult.Reverted : RecoverResult.RevertedRestart;
    }
}

/// <summary>DESIGN.md 2.6 steps 4-7 on Windows: the named event, the new process held, ended at the timeout.</summary>
public sealed class ProcessHandover(string installId, IReadOnlyList<string> passArgs, Action<string> log) : IHandover
{
    public static string EventName(string installId, int n) => $@"Local\SSX3Plus.Updated.{installId}.{n}";

    public HandoverResult Run(string exe, int n, TimeSpan timeout)
    {
        if (!OperatingSystem.IsWindows())
            return HandoverResult.StartFailed;
        using var ev = new EventWaitHandle(false, EventResetMode.ManualReset, EventName(installId, n));
        var psi = new ProcessStartInfo(exe) { UseShellExecute = false,
                                              WorkingDirectory = Path.GetDirectoryName(exe)! };
        psi.ArgumentList.Add("--updated");
        psi.ArgumentList.Add(n.ToString(System.Globalization.CultureInfo.InvariantCulture));
        foreach (var a in passArgs)
            psi.ArgumentList.Add(a);
        Process? p;
        try {
            p = Process.Start(psi);
        } catch (Exception x) when (x is System.ComponentModel.Win32Exception or InvalidOperationException) {
            log($"self-update: the new launcher didn't start: {x.Message}");
            return HandoverResult.StartFailed;
        }
        if (p is null)
            return HandoverResult.StartFailed;
        using (p) {
            log($"self-update: started the new launcher (pid {p.Id}); waiting up to {timeout.TotalSeconds:F0} s");
            using var exited = new ManualResetEvent(false) {
                SafeWaitHandle = new Microsoft.Win32.SafeHandles.SafeWaitHandle(p.Handle, false) };
            int w = WaitHandle.WaitAny([ev, exited], timeout);
            if (w == 0)
                return HandoverResult.Signalled;
            if (w == 1)
                return ev.WaitOne(0) ? HandoverResult.Signalled : HandoverResult.ExitedFirst;
            try {
                p.Kill();
            } catch (Exception x) when (x is InvalidOperationException or System.ComponentModel.Win32Exception) {
                log($"self-update: ending the new launcher: {x.Message}");
            }
            return p.WaitForExit(5000) ? HandoverResult.TimedOutEnded : HandoverResult.TimedOutNotEnded;
        }
    }

    /// <summary>The new launcher's side: sets the event the old one waits on.</summary>
    public static bool Signal(string installId, int n)
    {
        if (!OperatingSystem.IsWindows())
            return false;
        try {
            using var ev = EventWaitHandle.OpenExisting(EventName(installId, n));
            return ev.Set();
        } catch (Exception x) when (x is WaitHandleCannotBeOpenedException or UnauthorizedAccessException
                                    or IOException) {
            return false;
        }
    }
}

/// <summary>Whether a game of this install runs (DESIGN.md 5.2): the game's mutex (L1b's change: Local\SSX3.Game),
/// else an ssx3.exe whose path is under the install's game\.</summary>
public static class GameGuard
{
    public static bool AnyRunning(InstallLayout l)
    {
        if (!OperatingSystem.IsWindows())
            return false;
        if (Mutex.TryOpenExisting(@"Local\SSX3.Game", out var m)) {
            m.Dispose();
            return true;
        }
        var prefix = l.GamesDir + Path.DirectorySeparatorChar;
        foreach (var p in Process.GetProcessesByName("ssx3")) {
            using (p) {
                try {
                    if (p.MainModule?.FileName is { } f && f.StartsWith(prefix, StringComparison.OrdinalIgnoreCase))
                        return true;
                } catch (Exception x) when (x is System.ComponentModel.Win32Exception or InvalidOperationException) {
                    // another user's or an ended process: not this install's
                }
            }
        }
        return false;
    }
}
