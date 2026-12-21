// The game's start and its end (DESIGN.md 5.1, 5.4). CreateProcessW through Process.Start: game\<id>\ssx3.exe, its
// folder as the working directory, not suspended (Process.Start never passes CREATE_SUSPENDED), no console window
// (CREATE_NO_WINDOW, round L1f), the launcher's environment plus SSX3_LAUNCHER and SSX3_CRASH_DIR, no arguments. The
// launcher keeps the process's handle (Play is greyed while it runs) and never ends it: closing the launcher leaves the
// game running (no job object). Round AV3: with a sign-in channel (GameChannel), SSX3_LAUNCHER_PIPE names its two pipe
// ends in the game (handle numbers, never a token).
using System.Diagnostics;
using System.Globalization;
using System.IO.Pipes;
using System.Text;

namespace SSX3Plus.Core;

/// <summary>How a game run ended.</summary>
public enum GameEnd
{
    /// <summary>Exit code 0.</summary>
    Normal,
    /// <summary>Exit code 3: the disc check failed (host/clean/discdata.c EXIT_DISC); L1b opens Discs.</summary>
    DiscCheckFailed,
    /// <summary>Exit code 20: the game asked for an update (L1b's "Close and update").</summary>
    UpdateRequested,
    /// <summary>An NTSTATUS error code: the game's crash handler (wincrash.c) ends the process with it.</summary>
    Crashed,
    /// <summary>Any other code (ended from Task Manager, a fatal message box, ...).</summary>
    Other,
}

/// <summary>A game run's outcome: its kind, the exit code, and for a crash the code's name.</summary>
public sealed record GameOutcome(GameEnd Kind, int Code, string? CrashName)
{
    /// <summary>The exit code's meaning.</summary>
    public static GameOutcome FromExitCode(int code)
    {
        uint u = unchecked((uint)code);
        return code switch {
            0 => new(GameEnd.Normal, code, null),
            3 => new(GameEnd.DiscCheckFailed, code, null),
            20 => new(GameEnd.UpdateRequested, code, null),
            _ when u is >= 0xC0000000u and < 0xFFFFFFFFu || u == 0x80000003u
                => new(GameEnd.Crashed, code, CrashNameOf(u)),
            _ => new(GameEnd.Other, code, null),
        };
    }

    /// <summary>The code as Windows writes it: hex for an NTSTATUS, decimal otherwise.</summary>
    public string CodeText => Kind == GameEnd.Crashed
        ? "0x" + unchecked((uint)Code).ToString("X8", CultureInfo.InvariantCulture)
        : Code.ToString(CultureInfo.InvariantCulture);

    static string? CrashNameOf(uint u) => u switch {
        0xC0000005 => "access violation",
        0xC00000FD => "stack overflow",
        0xC0000409 => "a security check failed",
        0xC000001D => "illegal instruction",
        0xC0000096 => "privileged instruction",
        0xC0000094 => "integer division by zero",
        0xC0000374 => "heap corruption",
        0xC000008E or 0xC000008F or 0xC0000090 or 0xC0000091 or 0xC0000092 or 0xC0000093 => "floating-point error",
        0xC0000135 => "a DLL it needs was not found",
        0xC0000142 => "a DLL failed to start",
        0x80000003 => "breakpoint",
        _ => null,
    };
}

/// <summary>A game the launcher started: its process, held until it ends.</summary>
public sealed class GameRun : IDisposable
{
    readonly Process _p;

    GameRun(Process p) => _p = p;

    public int ProcessId => _p.Id;

    /// <summary>The environment the launcher adds (DESIGN.md 5.1); nothing is removed: a developer's variables
    /// still reach the game. Round AV3: SSX3_LAUNCHER_PIPE with a sign-in channel.</summary>
    public static IReadOnlyDictionary<string, string> AddedEnvironment(string launcherVersion, string crashDir,
                                                                       string? pipe = null)
    {
        var env = new Dictionary<string, string> { ["SSX3_LAUNCHER"] = launcherVersion, ["SSX3_CRASH_DIR"] = crashDir };
        if (pipe is not null)
            env["SSX3_LAUNCHER_PIPE"] = pipe;
        return env;
    }

    /// <summary>Starts <paramref name="exe"/> in its own folder with the added environment (and
    /// <paramref name="channel"/>'s pipe ends, inherited: then closed on this side).</summary>
    public static GameRun Start(string exe, string launcherVersion, string crashDir, GameChannel? channel = null)
    {
        Directory.CreateDirectory(crashDir);
        var psi = new ProcessStartInfo(exe) {
            WorkingDirectory = Path.GetDirectoryName(exe)!,
            UseShellExecute = false,
            // Round L1f: ssx3.exe was a console program; started by a GUI launcher it would open a console window of
            // its own, and CREATE_NO_WINDOW gave it a console with no window. Round AV2: a release is a GUI program
            // (no console; the flag is ignored), which logs when it has no stderr (host/plat/logfile.c).
            CreateNoWindow = true,
        };
        foreach (var (k, v) in AddedEnvironment(launcherVersion, crashDir, channel?.GameEnds))
            psi.Environment[k] = v;
        try {
            return new GameRun(Process.Start(psi) ?? throw new InvalidOperationException("the game did not start"));
        } finally {
            channel?.Started();
        }
    }

    /// <summary>Waits for the game to end.</summary>
    public async Task<GameOutcome> WaitAsync(CancellationToken ct = default)
    {
        await _p.WaitForExitAsync(ct).ConfigureAwait(false);
        return GameOutcome.FromExitCode(_p.ExitCode);
    }

    public void Dispose() => _p.Dispose();
}

/// <summary>Round AV3: the game's sign-in channel (pc/launcher.h): two anonymous pipes, their game ends inheritable and
/// named in SSX3_LAUNCHER_PIPE=READ,WRITE (the game reads what the launcher writes, and the other way). Only the game
/// holds them (anonymous: no name another process could open); a token travels in them only, one line per request,
/// and the channel ends when the game does.</summary>
public sealed class GameChannel : IDisposable
{
    /// <summary>The longest request line the launcher reads (the game's are a few words).</summary>
    const int RequestMax = 256;
    readonly AnonymousPipeServerStream _toGame = new(PipeDirection.Out, HandleInheritability.Inheritable);
    readonly AnonymousPipeServerStream _fromGame = new(PipeDirection.In, HandleInheritability.Inheritable);
    bool _started;

    /// <summary>SSX3_LAUNCHER_PIPE's value: the game's read end, then its write end (handle numbers).</summary>
    public string GameEnds => _toGame.GetClientHandleAsString() + "," + _fromGame.GetClientHandleAsString();

    /// <summary>The game started (or failed to): this side's copies of the game's ends are closed, so the channel
    /// ends when the game's process does.</summary>
    public void Started()
    {
        if (_started)
            return;
        _started = true;
        _toGame.DisposeLocalCopyOfClientHandle();
        _fromGame.DisposeLocalCopyOfClientHandle();
    }

    /// <summary>Answers the game's lines until it closes its end (or a line is not the protocol's), on a thread of
    /// its own: anonymous pipes have no overlapped I/O (Windows) and no async path (.NET on Linux), so the reads and
    /// writes block that thread only.</summary>
    public Task ServeAsync(Func<string, Task<string?>> answer, Action<string> log) => Task.Factory.StartNew(() => {
        int n = 0;
        try {
            for (;;) {
                var line = ReadLine();
                if (line is null)
                    break;
                var reply = answer(line).GetAwaiter().GetResult();
                if (reply is null)
                    break;
                var bytes = Encoding.UTF8.GetBytes(reply + "\n");
                _toGame.Write(bytes);
                _toGame.Flush();
                System.Security.Cryptography.CryptographicOperations.ZeroMemory(bytes);
                n++;
            }
        } catch (Exception x) when (x is IOException or ObjectDisposedException) {
            log($"channel: {x.GetType().Name}");
        }
        log($"channel: ended after {n} requests");
    }, CancellationToken.None, TaskCreationOptions.LongRunning, TaskScheduler.Default);

    string? ReadLine()
    {
        var buf = new List<byte>();
        var one = new byte[1];
        for (;;) {
            int k = _fromGame.Read(one);
            if (k == 0)
                return null;
            if (one[0] == (byte)'\n')
                return Encoding.UTF8.GetString(buf.ToArray()).TrimEnd('\r');
            if (buf.Count >= RequestMax)
                return null;
            buf.Add(one[0]);
        }
    }

    public void Dispose()
    {
        Started();
        _toGame.Dispose();
        _fromGame.Dispose();
    }
}
