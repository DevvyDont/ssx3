// Round L1B (DESIGN.md 1.2; docs/tracks/PACKAGING.md 3, 5): the installed version's converter, run as the game runs
// it: game\<id>\converter\python\python.exe -I game\<id>\converter\tools\tracks\convert_pack.py ..., a hidden child
// (no console window) in a job object that ends it with the launcher (KILL_ON_JOB_CLOSE), its progress lines read
// from stdout, cancelled by closing its stdin (--cancel-on-eof) and ended 5 s later if it is still there. The same
// progress lines and exit codes as the game's: 0 every course in place, 1 some failed, 2 nothing (the image is wrong
// or unreadable), 3 cancelled. --identify IMG names a disc image ({"pack", "sector", "serial"}, or "error SENTENCE"
// with exit 2): the launcher never reads a disc itself (1.1 rule 4).
using System.Diagnostics;
using System.Runtime.InteropServices;
using System.Text.Json;

namespace SSX3Plus.Core;

/// <summary>What --identify said of an image: its boot serial and pack ("tricky", "ssx", "ssx3" or ""), its sector
/// size; or the converter's sentence why it is no disc image it reads.</summary>
public sealed record DiscId(string Serial, string Pack, int Sector, string? Error)
{
    public bool Ok => Error is null;
}

/// <summary>One progress line of the converter (convert_pack.py's file comment).</summary>
public sealed record ConverterLine(string Kind, int I, int N, string Engine, string Text)
{
    /// <summary>Parses a line: pack, course, done, skip, failed, error, finished; null for anything else.</summary>
    public static ConverterLine? Parse(string line)
    {
        var p = line.Split(' ', 5);
        static int Num(string[] p, int i) => i < p.Length && int.TryParse(p[i], out int n) ? n : -1;
        switch (p[0]) {
        case "pack" when p.Length >= 3: return new("pack", 0, Num(p, 2), "", p[1]);
        case "course" when p.Length >= 4: return new("course", Num(p, 1), Num(p, 2), p[3], p.Length > 4 ? p[4] : p[3]);
        case "done" or "skip" when p.Length >= 4: return new(p[0], Num(p, 1), Num(p, 2), p[3], "");
        case "failed" when p.Length >= 4: return new("failed", Num(p, 1), Num(p, 2), p[3], p.Length > 4 ? p[4] : "");
        case "error": return new("error", 0, 0, "", line.Length > 6 ? line[6..] : "");
        case "finished" when p.Length >= 4: return new("finished", Num(p, 1), Num(p, 3), "", p[2]);
        default: return null;
        }
    }
}

/// <summary>The converter of one installed version.</summary>
public sealed class ConverterTool
{
    public ConverterTool(string python, string script)
    {
        Python = python;
        Script = script;
    }

    public string Python { get; }
    public string Script { get; }

    /// <summary>The installed version's converter (game\&lt;id&gt;\converter\); a test run may name another
    /// (SSX3PLUS_TEST_PYTHON, SSX3PLUS_TEST_CONVERTER: the Linux tests' python3 and a stand-in).</summary>
    public static ConverterTool ForGame(InstallLayout l, string gameId, bool testRun)
    {
        var dir = Path.Combine(l.GameDir(gameId), "converter");
        string python = Path.Combine(dir, "python", OperatingSystem.IsWindows() ? "python.exe" : "python3");
        string script = Path.Combine(dir, "tools", "tracks", "convert_pack.py");
        if (testRun) {
            python = Environment.GetEnvironmentVariable("SSX3PLUS_TEST_PYTHON") is { Length: > 0 } tp ? tp : python;
            script = Environment.GetEnvironmentVariable("SSX3PLUS_TEST_CONVERTER") is { Length: > 0 } ts ? ts : script;
        }
        return new ConverterTool(python, script);
    }

    /// <summary>The converter is there (the game's zip ships it; a development folder may not).</summary>
    public bool Present => File.Exists(Script) && (File.Exists(Python) || !Path.IsPathRooted(Python));

    ProcessStartInfo Start(IEnumerable<string> args, bool stdin)
    {
        var psi = new ProcessStartInfo(Python) {
            UseShellExecute = false, CreateNoWindow = true,     // both are console programs: no window (round L1f)
            RedirectStandardOutput = true, RedirectStandardError = true, RedirectStandardInput = stdin,
            WorkingDirectory = Path.GetDirectoryName(Path.GetFullPath(Script))!,
        };
        psi.ArgumentList.Add("-I");
        psi.ArgumentList.Add(Script);
        foreach (var a in args)
            psi.ArgumentList.Add(a);
        return psi;
    }

    /// <summary>--identify <paramref name="image"/> (a Python start, a fraction of a second; ended after
    /// 60 s).</summary>
    public DiscId Identify(string image)
    {
        using var p = Process.Start(Start(["--identify", image], false))
                      ?? throw new InvalidOperationException("the converter did not start");
        var errTask = p.StandardError.ReadToEndAsync();
        var outText = p.StandardOutput.ReadToEndAsync();
        if (!p.WaitForExit(60000)) {
            try { p.Kill(true); } catch (InvalidOperationException) { }
            return new("", "", 0, "The converter took too long to read this file.");
        }
        p.WaitForExit();
        var text = outText.Result.Trim();
        _ = errTask.Result;
        if (text.StartsWith("error ", StringComparison.Ordinal))
            return new("", "", 0, text[6..].Trim());
        try {
            using var doc = JsonDocument.Parse(text);
            var r = doc.RootElement;
            return new(r.GetProperty("serial").GetString() ?? "", r.GetProperty("pack").GetString() ?? "",
                       r.GetProperty("sector").GetInt32(), null);
        } catch (Exception e) when (e is JsonException or KeyNotFoundException or InvalidOperationException) {
            return new("", "", 0, $"The converter could not read this file (exit {p.ExitCode}).");
        }
    }

    /// <summary>Starts converting <paramref name="pack"/> from <paramref name="image"/> into
    /// <paramref name="outDir"/> (its log beside it: <paramref name="outDir"/>.log).</summary>
    public ConversionRun Convert(PackDef pack, string image, string outDir, Action<ConverterLine> onLine)
    {
        var p = Process.Start(Start(["--pack", pack.Id, "--image", image, "--out", outDir, "--log", outDir + ".log",
                                     "--progress", "--cancel-on-eof"], true))
                ?? throw new InvalidOperationException("the converter did not start");
        return new ConversionRun(p, onLine);
    }
}

/// <summary>A running conversion: its lines, its cancel, its exit code.</summary>
public sealed class ConversionRun : IDisposable
{
    readonly Process _p;
    readonly JobObject? _job;
    readonly Task<int> _done;
    readonly List<string> _errTail = [];
    int _cancelled;

    internal ConversionRun(Process p, Action<ConverterLine> onLine)
    {
        _p = p;
        _job = JobObject.TryAssign(p);
        var err = Task.Run(async () => {
            while (await p.StandardError.ReadLineAsync() is { } l)
                lock (_errTail) {
                    _errTail.Add(l);
                    if (_errTail.Count > 20)
                        _errTail.RemoveAt(0);
                }
        });
        _done = Task.Run(async () => {
            while (await p.StandardOutput.ReadLineAsync() is { } l)
                if (ConverterLine.Parse(l.TrimEnd('\r')) is { } cl)
                    onLine(cl);
            await p.WaitForExitAsync();
            await err;
            return p.ExitCode;
        });
    }

    /// <summary>The job object holds it (the launcher's end ends it); false where Windows refused, or off
    /// Windows.</summary>
    public bool InJob => _job is not null;

    /// <summary>The converter's exit code when it ends.</summary>
    public Task<int> Exited => _done;

    /// <summary>The last lines it wrote on stderr (a Python error), for the launcher's log.</summary>
    public string ErrTail
    {
        get {
            lock (_errTail)
                return string.Join(" / ", _errTail.TakeLast(3));
        }
    }

    /// <summary>Cancels: stdin closed (the converter drops the course being built and exits 3); ended after
    /// <paramref name="grace"/> if it is still there.</summary>
    public async Task CancelAsync(TimeSpan grace)
    {
        if (Interlocked.Exchange(ref _cancelled, 1) == 1)
            return;
        try {
            _p.StandardInput.Close();
        } catch (IOException) {
        }
        if (await Task.WhenAny(_done, Task.Delay(grace)) != _done)
            Kill();
    }

    public void Kill()
    {
        if (_job is not null)
            _job.Terminate();
        else
            try { _p.Kill(true); } catch (InvalidOperationException) { }
    }

    public void Dispose()
    {
        _job?.Dispose();
        _p.Dispose();
    }
}

/// <summary>A Windows job object with KILL_ON_JOB_CLOSE (as the game's DLSS helper start in development builds): the
/// converter and the steps it starts end when the launcher ends, even in a crash.</summary>
sealed partial class JobObject : IDisposable
{
    readonly IntPtr _h;

    JobObject(IntPtr h) => _h = h;

    /// <summary>A new job holding <paramref name="p"/> (just started: its own children start later and join it);
    /// null off Windows or when Windows refuses.</summary>
    public static JobObject? TryAssign(Process p)
    {
        if (!OperatingSystem.IsWindows())
            return null;
        var h = CreateJobObjectW(IntPtr.Zero, IntPtr.Zero);
        if (h == IntPtr.Zero)
            return null;
        var info = new ExtendedLimit { LimitFlags = 0x2000 };       // JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE
        if (!SetInformationJobObject(h, 9, ref info, (uint)Marshal.SizeOf<ExtendedLimit>())
            || !AssignProcessToJobObject(h, p.Handle)) {
            CloseHandle(h);
            return null;
        }
        return new JobObject(h);
    }

    public void Terminate() => TerminateJobObject(_h, 9);

    public void Dispose() => CloseHandle(_h);

    [StructLayout(LayoutKind.Sequential)]
    struct ExtendedLimit
    {
        public long PerProcessUserTimeLimit, PerJobUserTimeLimit;
        public uint LimitFlags;
        public UIntPtr MinimumWorkingSetSize, MaximumWorkingSetSize;
        public uint ActiveProcessLimit;
        public UIntPtr Affinity;
        public uint PriorityClass, SchedulingClass;
        public ulong ReadOperationCount, WriteOperationCount, OtherOperationCount;
        public ulong ReadTransferCount, WriteTransferCount, OtherTransferCount;
        public UIntPtr ProcessMemoryLimit, JobMemoryLimit, PeakProcessMemoryUsed, PeakJobMemoryUsed;
    }

    [LibraryImport("kernel32.dll", SetLastError = true)]
    private static partial IntPtr CreateJobObjectW(IntPtr attributes, IntPtr name);
    [LibraryImport("kernel32.dll", SetLastError = true)]
    [return: MarshalAs(UnmanagedType.Bool)]
    private static partial bool SetInformationJobObject(IntPtr job, int infoClass, ref ExtendedLimit info, uint size);
    [LibraryImport("kernel32.dll", SetLastError = true)]
    [return: MarshalAs(UnmanagedType.Bool)]
    private static partial bool AssignProcessToJobObject(IntPtr job, IntPtr process);
    [LibraryImport("kernel32.dll", SetLastError = true)]
    [return: MarshalAs(UnmanagedType.Bool)]
    private static partial bool TerminateJobObject(IntPtr job, uint exitCode);
    [LibraryImport("kernel32.dll")]
    [return: MarshalAs(UnmanagedType.Bool)]
    private static partial bool CloseHandle(IntPtr h);
}
