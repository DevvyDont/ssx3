using System.Diagnostics;
using System.Net;
using System.Net.Sockets;
using System.Text;
using Microsoft.Playwright;
using Xunit;

[assembly: AssemblyFixture(typeof(Ssx3Web.E2E.SiteFixture))]

namespace Ssx3Web.E2E;

/// <summary>
/// Round WB0 (WEB.md 8): runs the built site twice, as Development (the gallery) and as Production (where /dev is
/// 404), on free loopback ports, and one headless Chromium for every test. Build the solution first
/// (web/build.sh e2e does).
/// </summary>
public sealed class SiteFixture : IAsyncLifetime
{
    private readonly List<(Process Process, StringBuilder Log)> sites = [];

    /// <summary>The Development site.</summary>
    public Uri DevUrl { get; private set; } = default!;

    /// <summary>The Production site.</summary>
    public Uri ProdUrl { get; private set; } = default!;

    /// <summary>Playwright.</summary>
    public IPlaywright Playwright { get; private set; } = default!;

    /// <summary>The browser.</summary>
    public IBrowser Browser { get; private set; } = default!;

    /// <summary>Where the gallery's snapshots go: SSX3_WEB_SNAPSHOTS, else web/TestResults/gallery.</summary>
    public string SnapshotDir { get; } = Environment.GetEnvironmentVariable("SSX3_WEB_SNAPSHOTS")
        ?? Path.Combine(WebRoot(), "TestResults", "gallery");

    /// <inheritdoc />
    public async ValueTask InitializeAsync()
    {
        DevUrl = Start("Development");
        ProdUrl = Start("Production");
        await WaitReadyAsync(DevUrl);
        await WaitReadyAsync(ProdUrl);
        Playwright = await Microsoft.Playwright.Playwright.CreateAsync();
        Browser = await Playwright.Chromium.LaunchAsync(new BrowserTypeLaunchOptions { Headless = true });
    }

    /// <inheritdoc />
    public async ValueTask DisposeAsync()
    {
        if (Browser is not null)
        {
            await Browser.CloseAsync();
        }
        Playwright?.Dispose();
        foreach (var (process, _) in sites)
        {
            if (!process.HasExited)
            {
                process.Kill(entireProcessTree: true);
            }
            process.Dispose();
        }
    }

    /// <summary>The site's output so far, for a failure message.</summary>
    public string Logs() => string.Join("\n---\n", sites.Select(s => s.Log.ToString()));

    /// <summary>The web/ folder: the test runs from tests/Ssx3Web.E2E/bin/{configuration}/{tfm}/.</summary>
    private static string WebRoot() =>
        Path.GetFullPath(Path.Combine(AppContext.BaseDirectory, "..", "..", "..", "..", ".."));

    private Uri Start(string environment)
    {
        var bin = new DirectoryInfo(AppContext.BaseDirectory.TrimEnd(Path.DirectorySeparatorChar));
        var tfm = bin.Name;
        var configuration = bin.Parent!.Name;
        var project = Path.Combine(WebRoot(), "src", "Ssx3Web");
        var dll = Path.Combine(project, "bin", configuration, tfm, "Ssx3Web.dll");
        if (!File.Exists(dll))
        {
            throw new FileNotFoundException("Build the site first (web/build.sh build).", dll);
        }

        var url = new Uri($"http://127.0.0.1:{FreePort()}");
        var info = new ProcessStartInfo("dotnet")
        {
            WorkingDirectory = project,
            RedirectStandardOutput = true,
            RedirectStandardError = true,
            UseShellExecute = false,
        };
        info.ArgumentList.Add(dll);
        info.ArgumentList.Add("--urls");
        info.ArgumentList.Add(url.ToString().TrimEnd('/'));
        info.Environment["ASPNETCORE_ENVIRONMENT"] = environment;
        info.Environment["DOTNET_NOLOGO"] = "1";

        var log = new StringBuilder();
        var process = new Process { StartInfo = info };
        process.OutputDataReceived += (_, e) => { lock (log) { log.AppendLine(e.Data); } };
        process.ErrorDataReceived += (_, e) => { lock (log) { log.AppendLine(e.Data); } };
        process.Start();
        process.BeginOutputReadLine();
        process.BeginErrorReadLine();
        sites.Add((process, log));
        return url;
    }

    private async Task WaitReadyAsync(Uri url)
    {
        using var http = new HttpClient { Timeout = TimeSpan.FromSeconds(2) };
        var deadline = DateTime.UtcNow.AddSeconds(60);
        while (DateTime.UtcNow < deadline)
        {
            if (sites.Any(s => s.Process.HasExited))
            {
                throw new InvalidOperationException("The site exited:\n" + Logs());
            }
            try
            {
                using var response = await http.GetAsync(url);
                if (response.StatusCode == HttpStatusCode.OK)
                {
                    return;
                }
            }
            catch (HttpRequestException)
            {
                // Not listening yet.
            }
            catch (TaskCanceledException)
            {
                // Too slow to answer yet.
            }
            await Task.Delay(250);
        }
        throw new TimeoutException($"The site at {url} didn't start:\n" + Logs());
    }

    private static int FreePort()
    {
        using var listener = new TcpListener(IPAddress.Loopback, 0);
        listener.Start();
        return ((IPEndPoint)listener.LocalEndpoint).Port;
    }
}
