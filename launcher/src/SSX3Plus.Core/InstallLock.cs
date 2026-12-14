// One launcher per install (DESIGN.md 5.2, R-17): launcher\launcher.lock held alone (FileShare.None) for the
// launcher's life. A file, so it covers every Windows session and user of a shared install folder; never deleted
// (R-18). On Linux .NET takes FileShare.None as flock(LOCK_EX | LOCK_NB). The handle is not inheritable (.NET's
// FileStream default), so a game the launcher starts never holds it.
namespace SSX3Plus.Core;

/// <summary>The per-install lock.</summary>
public sealed class InstallLock : IDisposable
{
    readonly FileStream _fs;

    InstallLock(FileStream fs) => _fs = fs;

    /// <summary>Takes the lock at <paramref name="path"/>, trying again every 100 ms for <paramref name="retryFor"/>
    /// (a scanner may hold the file a moment); null when another process holds it.</summary>
    public static InstallLock? TryAcquire(string path, TimeSpan retryFor)
    {
        Directory.CreateDirectory(Path.GetDirectoryName(Path.GetFullPath(path))!);
        var until = DateTime.UtcNow + retryFor;
        while (true) {
            try {
                var fs = new FileStream(path, FileMode.OpenOrCreate, FileAccess.ReadWrite, FileShare.None);
                return new InstallLock(fs);
            } catch (IOException) when (DateTime.UtcNow < until) {
                Thread.Sleep(100);
            } catch (IOException) {
                return null;
            } catch (UnauthorizedAccessException) when (DateTime.UtcNow < until) {
                Thread.Sleep(100);
            }
        }
    }

    public void Dispose() => _fs.Dispose();
}

/// <summary>The Show event (DESIGN.md 5.2): <c>Local\SSX3Plus.Show.&lt;install id&gt;</c>. The first launcher waits on
/// it and brings its window forward; a second start of the same install sets it and exits. Windows only (named events
/// are per Windows session, so a launcher in another session finds none).</summary>
public sealed class ShowSignal : IDisposable
{
    readonly EventWaitHandle _ev;
    readonly RegisteredWaitHandle _wait;

    ShowSignal(EventWaitHandle ev, Action onShow)
    {
        _ev = ev;
        _wait = ThreadPool.RegisterWaitForSingleObject(ev, (_, _) => onShow(), null, Timeout.Infinite, false);
    }

    public static string NameOf(string installId) => $@"Local\SSX3Plus.Show.{installId}";

    /// <summary>Creates the event and calls <paramref name="onShow"/> (on a pool thread) each time it is set; null off
    /// Windows.</summary>
    public static ShowSignal? Create(string installId, Action onShow)
    {
        if (!OperatingSystem.IsWindows())
            return null;
        return new ShowSignal(new EventWaitHandle(false, EventResetMode.AutoReset, NameOf(installId)), onShow);
    }

    /// <summary>Sets the Show event of this install's launcher: false when none runs in this session.</summary>
    public static bool TrySignal(string installId)
    {
        if (!OperatingSystem.IsWindows() || !EventWaitHandle.TryOpenExisting(NameOf(installId), out var ev))
            return false;
        using (ev)
            return ev.Set();
    }

    public void Dispose()
    {
        _wait.Unregister(null);
        _ev.Dispose();
    }
}

/// <summary>launcher\running.txt (DESIGN.md 2.5, R-4): written at the start, deleted at a clean exit. Found at the
/// next start, it means the launcher ended uncleanly (L1c then checks every file of the installed version).</summary>
public static class RunningMarker
{
    /// <summary>Writes the marker; true when the last run left it behind.</summary>
    public static bool Begin(string path, DateTime now)
    {
        bool unclean = File.Exists(path);
        AtomicFile.Write(path, KeyValueText.Format("SSX3+ Launcher: running (deleted at a clean exit)", [
            new("pid", Environment.ProcessId.ToString(System.Globalization.CultureInfo.InvariantCulture)),
            new("started", now.ToUniversalTime().ToString("yyyy-MM-ddTHH:mm:ssZ",
                                                          System.Globalization.CultureInfo.InvariantCulture))]));
        return unclean;
    }

    /// <summary>Deletes the marker (a clean exit).</summary>
    public static void End(string path)
    {
        try {
            AtomicFile.Retry(() => File.Delete(path));
        } catch (IOException) {
        } catch (UnauthorizedAccessException) {
        }
    }
}
