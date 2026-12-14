// The launcher's log (DESIGN.md 5.4): %LOCALAPPDATA%\SSX3\logs\launcher-YYYYMMDD-HHMMSS.log beside the game's
// ssx3-*.log, 5 kept (the new one included; logfile.c's kLogKeep), every line scrubbed (LogScrub). Never a key or a
// link code (L1d's rule).
using System.Globalization;
using System.Text;

namespace SSX3Plus.Core;

/// <summary>The launcher's log file.</summary>
public sealed class LauncherLog : IDisposable
{
    /// <summary>Log files kept, the new one included.</summary>
    public const int Keep = 5;

    readonly StreamWriter? _w;
    readonly Lock _lock = new();

    LauncherLog(StreamWriter? w, string? path, LogScrub scrub)
    {
        _w = w;
        Path = path;
        Scrub = scrub;
    }

    /// <summary>The file's path; null when no file could be made (the lines then go nowhere).</summary>
    public string? Path { get; }
    public LogScrub Scrub { get; }
    /// <summary>Also called with each scrubbed line (the tests, a console).</summary>
    public event Action<string>? Written;

    /// <summary>Opens a new log in <paramref name="dir"/>, deleting the oldest launcher logs until
    /// <see cref="Keep"/> - 1 are left.</summary>
    public static LauncherLog Open(string dir, LogScrub scrub, DateTime now)
    {
        try {
            Directory.CreateDirectory(dir);
            Prune(dir);
            var stem = "launcher-" + now.ToString("yyyyMMdd-HHmmss", CultureInfo.InvariantCulture);
            for (int n = 0; n < 100; n++) {
                var path = System.IO.Path.Combine(dir, n == 0 ? stem + ".log" : $"{stem}-{n}.log");
                try {
                    var fs = new FileStream(path, FileMode.CreateNew, FileAccess.Write,
                                            FileShare.Read | FileShare.Delete);
                    var writer = new StreamWriter(fs, new UTF8Encoding(false)) { AutoFlush = true };
                    return new LauncherLog(writer, path, scrub);
                } catch (IOException) when (File.Exists(path)) {
                    // two launchers in one second (a second start): the next name
                }
            }
        } catch (IOException) {
        } catch (UnauthorizedAccessException) {
        }
        return new LauncherLog(null, null, scrub);
    }

    /// <summary>A log that writes no file (the UI tests).</summary>
    public static LauncherLog None(LogScrub scrub) => new(null, null, scrub);

    /// <summary>Deletes the oldest launcher-*.log files until Keep - 1 are left (names sort by time).</summary>
    public static void Prune(string dir)
    {
        var old = Directory.GetFiles(dir, "launcher-*.log").OrderBy(f => f, StringComparer.Ordinal).ToList();
        for (int i = 0; i < old.Count - (Keep - 1); i++) {
            try {
                File.Delete(old[i]);
            } catch (IOException) {
            } catch (UnauthorizedAccessException) {
            }
        }
    }

    /// <summary>One line: the time, then the text, scrubbed.</summary>
    public void Line(string text)
    {
        var clean = Scrub.Apply(text.ReplaceLineEndings(" | "));
        lock (_lock) {
            _w?.Write(DateTime.Now.ToString("HH:mm:ss.fff ", CultureInfo.InvariantCulture) + clean + "\n");
        }
        Written?.Invoke(clean);
    }

    public void Dispose()
    {
        lock (_lock)
            _w?.Dispose();
    }
}
