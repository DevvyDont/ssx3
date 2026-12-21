// Round L1B (DESIGN.md 1.2; docs/tracks/THUMBNAILS.md 4): the thumbnails' run after the launcher's conversions (round
// AV2: and at a start whenever a picture may be stale or missing, PackPictures; the game no longer starts it):
// game\<id>\ssx3.exe --thumbs-run, hidden (no window, no console window), not suspended, its folder as the working
// directory. The game sets the run's variables itself (pc/tracks/packlock.cpp: its own save folder beside the packs,
// hidden, no sound or movies), renders each course's missing or stale thumbnail from the player's disc, writes
// "thumb I N ENGINE", "done I N ENGINE", "failed I N ENGINE WHY" and "finished OK FAILED N" on stdout, and exits (0:
// all made). It is a reader like any game (it takes the packs' reader locks) and makes no game mutex. Play ends it: a
// thumbnail is written whole or made again later (the launcher's next start runs it again for the ones left).
using System.Diagnostics;

namespace SSX3Plus.Core;

/// <summary>A thumbnails' run.</summary>
public sealed class ThumbsRun : IDisposable
{
    /// <summary>The run's longest time before it is ended (the game's kThumbRunNs).</summary>
    public static readonly TimeSpan Limit = TimeSpan.FromMinutes(15);

    readonly Process _p;
    readonly Task<int> _done;

    ThumbsRun(Process p, Action<ConverterLine> onLine)
    {
        _p = p;
        var err = Task.Run(async () => {           // the game's log lines (its stderr is no console here): dropped
            while (await p.StandardError.ReadLineAsync() is not null) { }
        });
        _done = Task.Run(async () => {
            while (await p.StandardOutput.ReadLineAsync() is { } l)
                if (ParseLine(l.TrimEnd('\r')) is { } cl)
                    onLine(cl);
            using var cts = new CancellationTokenSource(Limit);
            try {
                await p.WaitForExitAsync(cts.Token);
            } catch (OperationCanceledException) {
                Stop();
                await p.WaitForExitAsync();
            }
            await err;
            return p.ExitCode;
        });
    }

    /// <summary>A line of the run: thumb, done, failed (as ConverterLine: I, N, Engine, Text), finished (I = made,
    /// N = courses, Text = failed); null for anything else.</summary>
    public static ConverterLine? ParseLine(string line)
    {
        var p = line.Split(' ', 5);
        static int Num(string[] p, int i) => i < p.Length && int.TryParse(p[i], out int n) ? n : -1;
        return p[0] switch {
            "thumb" or "done" when p.Length >= 4 => new(p[0], Num(p, 1), Num(p, 2), p[3], ""),
            "failed" when p.Length >= 4 => new("failed", Num(p, 1), Num(p, 2), p[3], p.Length > 4 ? p[4] : ""),
            "finished" when p.Length >= 4 => new("finished", Num(p, 1), Num(p, 3), "", p[2]),
            _ => null,
        };
    }

    /// <summary>Starts the run of <paramref name="exe"/> with the launcher's environment.</summary>
    public static ThumbsRun Start(string exe, Action<ConverterLine> onLine)
    {
        var psi = new ProcessStartInfo(exe) {
            WorkingDirectory = Path.GetDirectoryName(exe)!, UseShellExecute = false, CreateNoWindow = true,
            RedirectStandardOutput = true, RedirectStandardError = true,
        };
        psi.ArgumentList.Add("--thumbs-run");
        return new ThumbsRun(Process.Start(psi) ?? throw new InvalidOperationException("the run did not start"),
                             onLine);
    }

    public int ProcessId => _p.Id;

    /// <summary>The run's exit code when it ends.</summary>
    public Task<int> Exited => _done;

    /// <summary>Ends the run (Play, the launcher's Quit).</summary>
    public void Stop()
    {
        try {
            if (!_p.HasExited)
                _p.Kill(true);
        } catch (Exception e) when (e is InvalidOperationException or System.ComponentModel.Win32Exception) {
        }
    }

    public void Dispose() => _p.Dispose();
}
