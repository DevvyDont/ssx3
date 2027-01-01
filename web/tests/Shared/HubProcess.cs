using System.Diagnostics;
using System.Security.Cryptography;
using System.Text;

namespace Ssx3Web.TestSupport;

/// <summary>
/// Round WB1 (HUB.md 40.7): the real hub on a fresh copy of its deterministic fixture, its internal API on a Unix
/// socket in a short temporary folder (a socket path has 108 bytes at most), its secret given on standard input.
/// </summary>
internal sealed class HubProcess : IAsyncDisposable
{
    private readonly Process process;
    private readonly StringBuilder output;

    private HubProcess(Process process, StringBuilder output, string dir, string secret)
    {
        this.process = process;
        this.output = output;
        Dir = dir;
        Secret = secret;
    }

    /// <summary>The fixture's folder.</summary>
    internal string Dir { get; }

    /// <summary>The internal API's socket.</summary>
    internal string SocketPath => Path.Combine(Dir, "internal.sock");

    /// <summary>The bearer secret the hub was given.</summary>
    internal string Secret { get; }

    /// <summary>What the hub has printed so far (for a failing test's message).</summary>
    internal string Output
    {
        get
        {
            lock (output)
            {
                return output.ToString();
            }
        }
    }

    /// <summary>Builds a fixture and starts a hub on it; <paramref name="writes"/> passes --internal-writes; round K8:
    /// <paramref name="ctm"/> passes --ctm to both (online Conquer the Mountain's career boards on the fixture).
    /// Round ACWEB: <paramref name="achievements"/> adds riders with achievements (seed_achievements.py).</summary>
    internal static async Task<HubProcess> StartAsync(bool writes, CancellationToken cancel, bool ctm = false,
        bool achievements = false)
    {
        var dir = Directory.CreateTempSubdirectory("ssx3h").FullName;
        Directory.CreateDirectory(Path.Combine(dir, "runs"));
        var build = await RunAsync(ctm ? ["--fixture", dir, "--ctm"] : ["--fixture", dir], cancel);
        if (build.Code != 0)
        {
            throw new InvalidOperationException("hub_stub.py --fixture failed: " + build.Output);
        }
        if (achievements)
        {
            var seed = await RunAsync([Path.Combine(Repo.Root, "web", "tests", "Shared", "seed_achievements.py"), dir],
                cancel, hub: false);
            if (seed.Code != 0)
            {
                throw new InvalidOperationException("seed_achievements.py failed: " + seed.Output);
            }
        }
        var secret = Convert.ToHexStringLower(RandomNumberGenerator.GetBytes(32));
        var args = new List<string>
        {
            Repo.HubStub, "--port", "0", "--state", Path.Combine(dir, "state", "hub_state.json"),
            "--crash-dir", Path.Combine(dir, "crash"), "--runs", Path.Combine(dir, "runs"),
            "--internal-sock", Path.Combine(dir, "internal.sock"), "--name-cooldown", "4000000000",
        };
        if (writes)
        {
            args.Add("--internal-writes");
        }
        if (ctm)
        {
            args.Add("--ctm");
        }
        var output = new StringBuilder();
        var process = Start(args, output, stdin: true);
        await process.StandardInput.WriteAsync($"SSX3_INTERNAL_SECRET={secret}\n");
        process.StandardInput.Close();
        var hub = new HubProcess(process, output, dir, secret);
        var until = DateTime.UtcNow.AddSeconds(30);
        while (!File.Exists(hub.SocketPath))
        {
            if (process.HasExited || DateTime.UtcNow > until)
            {
                await hub.DisposeAsync();
                throw new InvalidOperationException("the hub's internal API did not start: " + hub.Output);
            }
            await Task.Delay(50, cancel);
        }
        return hub;
    }

    /// <summary>Stops the hub and removes its folder.</summary>
    public async ValueTask DisposeAsync()
    {
        if (!process.HasExited)
        {
            process.Kill();
            await process.WaitForExitAsync();
        }
        process.Dispose();
        Directory.Delete(Dir, recursive: true);
    }

    private static async Task<(int Code, string Output)> RunAsync(IEnumerable<string> args, CancellationToken cancel,
        bool hub = true)
    {
        var output = new StringBuilder();
        using var process = Start(hub ? [Repo.HubStub, .. args] : args, output, stdin: false);
        await process.WaitForExitAsync(cancel);
        lock (output)
        {
            return (process.ExitCode, output.ToString());
        }
    }

    private static Process Start(IEnumerable<string> args, StringBuilder output, bool stdin)
    {
        var info = new ProcessStartInfo("python3")
        {
            RedirectStandardInput = stdin,
            RedirectStandardOutput = true,
            RedirectStandardError = true,
            UseShellExecute = false,
        };
        foreach (var a in args)
        {
            info.ArgumentList.Add(a);
        }
        var process = Process.Start(info) ?? throw new InvalidOperationException("python3 did not start");
        void Add(object? _, DataReceivedEventArgs e)
        {
            if (e.Data is not null)
            {
                lock (output)
                {
                    output.AppendLine(e.Data);
                }
            }
        }
        process.OutputDataReceived += Add;
        process.ErrorDataReceived += Add;
        process.BeginOutputReadLine();
        process.BeginErrorReadLine();
        return process;
    }
}
