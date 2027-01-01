using System.Diagnostics;
using System.Net;
using System.Net.Sockets;
using System.Text;
using Microsoft.Playwright;
using Ssx3Web.TestSupport;
using Xunit;

[assembly: AssemblyFixture(typeof(Ssx3Web.E2E.SiteFixture))]

namespace Ssx3Web.E2E;

/// <summary>
/// Round WB0 (WEB.md 8): runs the built site twice, as Development (the gallery) and as Production (where /dev is
/// 404), on free loopback ports, and one headless Chromium for every test. Build the solution first
/// (web/build.sh e2e does). Round WB1: the Production site runs from the publish folder, as on the box: run from the
/// build output, outside Development, it can't serve the precompressed assets its manifest names (a browser asking
/// for gzip gets a 404 for every stylesheet). It reads a real hub on its fixture (tests/Shared), with
/// writes on and no status cache, and gets the secret on standard input as on the box; the Development site has no
/// hub, so it shows the hub as unreachable. Round WB2: the Production site signs in against a fake Discord
/// (FakeDiscord.cs) with the Discord pair on standard input too; fixture account 1002 is its root admin, and it asks
/// the hub about a session every 2 s instead of every 5 minutes, with sign-in's rate limit out of the way.
/// </summary>
public sealed class SiteFixture : IAsyncLifetime
{
    private readonly List<(Process Process, StringBuilder Log)> sites = [];
    private HubProcess? hub;
    private HubProcess? achievementsHub;

    /// <summary>The root admin's Discord id in the Production site's configuration (fixture account 1002).</summary>
    public const string RootAdminDiscordId = "100000000000001002";

    /// <summary>The fake Discord the Production site signs in against.</summary>
    public FakeDiscord Discord { get; private set; } = default!;

    /// <summary>The Development site.</summary>
    public Uri DevUrl { get; private set; } = default!;

    /// <summary>The Production site.</summary>
    public Uri ProdUrl { get; private set; } = default!;

    /// <summary>Round WB7b: a Production site on the same hub with Site:Public and Site:Indexing on, its own web.db.
    /// </summary>
    public Uri PublicUrl { get; private set; } = default!;

    /// <summary>Round ACWEB: a Production site on a hub of its own, whose riders have achievements
    /// (tests/Shared/seed_achievements.py).</summary>
    public Uri AchievementsUrl { get; private set; } = default!;

    private string AchievementsDatabasePath { get; } = Path.Combine(Path.GetTempPath(),
        "ssx3web-e2e-ach-" + Guid.NewGuid().ToString("N") + ".db");

    /// <summary>The public site's web.db.</summary>
    public string PublicDatabasePath { get; } = Path.Combine(Path.GetTempPath(),
        "ssx3web-e2e-public-" + Guid.NewGuid().ToString("N") + ".db");

    /// <summary>Playwright.</summary>
    public IPlaywright Playwright { get; private set; } = default!;

    /// <summary>The browser.</summary>
    public IBrowser Browser { get; private set; } = default!;

    /// <summary>Where the pages' snapshots go: SSX3_WEB_SNAPSHOTS, else web/TestResults/gallery.</summary>
    public string SnapshotDir { get; } = Environment.GetEnvironmentVariable("SSX3_WEB_SNAPSHOTS")
        ?? Path.Combine(WebRoot(), "TestResults", "gallery");

    /// <inheritdoc />
    public async ValueTask InitializeAsync()
    {
        hub = await HubProcess.StartAsync(writes: true, CancellationToken.None);
        achievementsHub = await HubProcess.StartAsync(writes: false, CancellationToken.None, achievements: true);
        Discord = new FakeDiscord(FreePort());
        MakeDownload();
        MakeShots();
        DevUrl = Start("Development", null);
        ProdUrl = Start("Production", hub);
        PublicUrl = Start("Production", hub, open: true);
        AchievementsUrl = Start("Production", achievementsHub, database: AchievementsDatabasePath);
        await WaitReadyAsync(DevUrl);
        await WaitReadyAsync(ProdUrl);
        await WaitReadyAsync(PublicUrl);
        await WaitReadyAsync(AchievementsUrl);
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
        Discord?.Dispose();
        foreach (var (process, _) in sites)
        {
            if (!process.HasExited)
            {
                process.Kill(entireProcessTree: true);
            }
            process.Dispose();
        }
        if (hub is not null)
        {
            await hub.DisposeAsync();
        }
        if (achievementsHub is not null)
        {
            await achievementsHub.DisposeAsync();
        }
        foreach (var file in new[] { DatabasePath, DatabasePath + "-wal", DatabasePath + "-shm", PublicDatabasePath,
                     PublicDatabasePath + "-wal", PublicDatabasePath + "-shm", AchievementsDatabasePath,
                     AchievementsDatabasePath + "-wal", AchievementsDatabasePath + "-shm" })
        {
            File.Delete(file);
        }
        foreach (var dir in new[] { DownloadsPath, ShotsPath })
        {
            if (Directory.Exists(dir))
            {
                Directory.Delete(dir, recursive: true);
            }
        }
    }

    /// <summary>Round WB6b: the Production site's downloads folder, as <c>ssx3-ops web downloads-add</c> lays it out,
    /// with one made-up build (<see cref="DownloadId"/>: a zip of zeros, its .sha256 and a guide); removed at the end.
    /// </summary>
    public string DownloadsPath { get; } = Path.Combine(Path.GetTempPath(), "ssx3web-e2e-dl-" + Guid.NewGuid().ToString("N"));

    /// <summary>The made-up build's id.</summary>
    public const string DownloadId = "0.6.2-alpha+a70a1d1c";

    /// <summary>The made-up build's zip size.</summary>
    public const int DownloadSize = 2 * 1024 * 1024;

    /// <summary>Round PNV: a made-up release only in the downloads folder (not in use, not built in), which the
    /// patch-notes picker and /news?kind=patch list without a rebuild.</summary>
    public const string LaterId = "99.0.0-alpha+0badc0de";

    private void MakeDownload()
    {
        var dir = Directory.CreateDirectory(Path.Combine(DownloadsPath, DownloadId)).FullName;
        var zip = Path.Combine(dir, $"ssx3-{DownloadId}.zip");
        File.WriteAllBytes(zip, new byte[DownloadSize]);
        var hash = Convert.ToHexStringLower(System.Security.Cryptography.SHA256.HashData(File.ReadAllBytes(zip)));
        File.WriteAllText(zip + ".sha256", $"{hash}  ssx3-{DownloadId}.zip\n");
        File.WriteAllText(Path.Combine(dir, "README.txt"), "SSX 3 Online alpha: the tester guide.\n");
        Directory.CreateSymbolicLink(Path.Combine(DownloadsPath, "current"), DownloadId);
        Directory.CreateDirectory(Path.Combine(DownloadsPath, LaterId + "@99"));
    }

    /// <summary>Round WLB: the Production sites' track pictures, as <c>ssx3-ops web shots-add</c> lays them out, with
    /// one made-up set (<see cref="ShotsSet"/>): Snow Jam, Crow's Nest and (round WHB, home's hero) Peak 1 as flat
    /// colour placeholders made here, at every width; the other courses show their art. Never a real screenshot
    /// (CLAUDE.md hard rule 1). Removed at the end.</summary>
    public string ShotsPath { get; } = Path.Combine(Path.GetTempPath(),
        "ssx3web-e2e-shots-" + Guid.NewGuid().ToString("N"));

    /// <summary>The made-up set's id.</summary>
    public const string ShotsSet = "20261215-120000-0e2e0e2e";

    /// <summary>The placeholders: lossless WebPs of one flat colour each (Pillow, 16:9 at 480, 960 and 1280 wide).
    /// </summary>
    private static readonly Dictionary<string, string> Placeholders = new()
    {
            ["ssx3-snow-jam-480.webp"] =
                "UklGRigAAABXRUJQVlA4TBsAAAAv30FDAAdQrl6Usf8BAEX6/58i+p/63//+TxoA",
            ["ssx3-snow-jam-960.webp"] =
                "UklGRjgAAABXRUJQVlA4TCwAAAAvv8OGAAdQrl6Usf8BAEX6/58i+p/63//+97///e9///vf//73v//9" +
                "7/+WAA==",
            ["ssx3-snow-jam-1280.webp"] =
                "UklGRk4AAABXRUJQVlA4TEEAAAAv/8SzAAdQrl6Usf8BBW3bMOUPvzuO6H+G//znP//5z3/+85///Oc/" +
                "//nPf/7zn//85z//+c9//vOf//znP/+rAQA=",
            ["ssx3-crows-nest-480.webp"] =
                "UklGRigAAABXRUJQVlA4TBsAAAAv30FDAAdQsRIXpf8BAEX6/58i+p/63//+TxoA",
            ["ssx3-crows-nest-960.webp"] =
                "UklGRjgAAABXRUJQVlA4TCwAAAAvv8OGAAdQsRIXpf8BAEX6/58i+p/63//+97///e9///vf//73v//9" +
                "7/+WAA==",
            ["ssx3-crows-nest-1280.webp"] =
                "UklGRk4AAABXRUJQVlA4TEEAAAAv/8SzAAdQsRIXpf8BBW3bMOUPvzuO6H+G//znP//5z3/+85///Oc/" +
                "//nPf/7zn//85z//+c9//vOf//znP/+rAQA=",
            // Round WHB: a second of home's hero courses, so the hero turns two pictures.
            ["ssx3-peak-1-480.webp"] =
                "UklGRigAAABXRUJQVlA4TBsAAAAv30FDAAdQvBLXqP8BAEX6/58i+p/63//+TxoA",
            ["ssx3-peak-1-960.webp"] =
                "UklGRjgAAABXRUJQVlA4TCwAAAAvv8OGAAdQvBLXqP8BAEX6/58i+p/63//+97///e9///vf//73v//9" +
                "7/+WAA==",
            ["ssx3-peak-1-1280.webp"] =
                "UklGRk4AAABXRUJQVlA4TEEAAAAv/8SzAAdQvBLXqP8BBW3bMOUPvzuO6H+G//znP//5z3/+85///Oc/" +
                "//nPf/7zn//85z//+c9//vOf//znP/+rAQA=",
    };

    private void MakeShots()
    {
        var dir = Directory.CreateDirectory(Path.Combine(ShotsPath, ShotsSet)).FullName;
        foreach (var (name, data) in Placeholders)
        {
            File.WriteAllBytes(Path.Combine(dir, name), Convert.FromBase64String(data));
        }
        Directory.CreateSymbolicLink(Path.Combine(ShotsPath, "current"), ShotsSet);
    }

    /// <summary>The collection of the tests that change the hub's shared state (maintenance): they run one at a time.
    /// </summary>
    public const string HubState = "Hub state";

    /// <summary>The Production site's web.db (round WB3): a fresh file per run, removed at the end.</summary>
    public string DatabasePath { get; } = Path.Combine(Path.GetTempPath(),
        "ssx3web-e2e-" + Guid.NewGuid().ToString("N") + ".db");

    /// <summary>Turns the hub's maintenance on with <paramref name="message"/>, or off when it is null.</summary>
    public Task SetMaintenanceAsync(string? message) => HubWriteAsync(message is null ? HttpMethod.Delete
        : HttpMethod.Put, "i/v1/maintenance", message is null ? null
        : System.Text.Json.JsonSerializer.Serialize(new Dictionary<string, string> { ["message"] = message }));

    /// <summary>
    /// Signs <paramref name="page"/>'s browser context in to the Production site as the Discord user
    /// <paramref name="discordId"/> (the fixture's account N has the Discord id 100000000000000000 + N), through the
    /// sign-in page's button; returns where the browser ended up.
    /// </summary>
    public async Task<string> SignInAsync(IPage page, string? discordId, Uri? site = null)
    {
        await page.Context.AddCookiesAsync(
        [
            new Microsoft.Playwright.Cookie
            {
                Name = FakeDiscord.UserCookie, Value = discordId ?? "-", Domain = "127.0.0.1", Path = "/oauth2",
            },
        ]);
        await page.GotoAsync(new Uri(site ?? ProdUrl, "/signin").ToString());
        await page.GetByRole(AriaRole.Link, new() { Name = "Sign in with Discord" }).ClickAsync();
        // Through the fake Discord and back: the account page, the page saying why not, or (round WR) the redeem
        // page for a Discord id with no account.
        try
        {
            // The URL, then the footer (the layout's end: the page is parsed). Not the load event: after the
            // redirects back from Discord, Playwright sometimes misses it (1 run in 5 timed out on a loaded page).
            await page.WaitForURLAsync(url => new Uri(url) is var u && u.Port == (site ?? ProdUrl).Port
                && (u.AbsolutePath is "/account" or "/redeem"
                    || u.AbsolutePath.StartsWith("/signin/denied/", StringComparison.Ordinal)),
                new() { WaitUntil = WaitUntilState.Commit });
            await page.Locator("footer.site-footer").WaitForAsync();
        }
        catch (TimeoutException e)
        {
            throw new TimeoutException($"Sign-in as {discordId ?? "(refused)"} stopped at {page.Url}; the fake "
                + $"Discord refused: {string.Join(" | ", Discord.Problems)}", e);
        }
        return new Uri(page.Url).AbsolutePath;
    }

    /// <summary>Round WR: a new invite (note <paramref name="note"/>) on the hub; its code, which the hub shows once.
    /// </summary>
    public async Task<string> MakeInviteAsync(string note)
    {
        using var reply = System.Text.Json.JsonDocument.Parse(await HubWriteAsync(HttpMethod.Post, "i/v1/invites",
            System.Text.Json.JsonSerializer.Serialize(new Dictionary<string, string> { ["note"] = note })));
        return reply.RootElement.GetProperty("invite").GetProperty("code").GetString()!;
    }

    /// <summary>One write on the hub's internal API as account 1001 (e2e set-up, not the site's); its reply.</summary>
    public async Task<string> HubWriteAsync(HttpMethod method, string path, string? json = null)
    {
        var socket = hub!.SocketPath;
        using var handler = new SocketsHttpHandler
        {
            ConnectCallback = async (_, cancel) =>
            {
                var unix = new Socket(AddressFamily.Unix, SocketType.Stream, ProtocolType.Unspecified);
                await unix.ConnectAsync(new UnixDomainSocketEndPoint(socket), cancel);
                return new NetworkStream(unix, ownsSocket: true);
            },
        };
        using var http = new HttpClient(handler) { BaseAddress = new Uri("http://hub/") };
        using var request = new HttpRequestMessage(method, path);
        request.Headers.Authorization = new System.Net.Http.Headers.AuthenticationHeaderValue("Bearer", hub.Secret);
        request.Headers.Add("X-Actor", "1001");
        request.Headers.Add("X-Reason", "e2e%20test");
        if (json is not null)
        {
            request.Content = new StringContent(json, Encoding.UTF8, "application/json");
        }
        using var response = await http.SendAsync(request);
        response.EnsureSuccessStatusCode();
        return await response.Content.ReadAsStringAsync();
    }

    /// <summary>The site's output so far, for a failure message.</summary>
    public string Logs() => string.Join("\n---\n", sites.Select(s => s.Log.ToString()))
        + (hub is null ? "" : "\n---\n" + hub.Output);

    /// <summary>The web/ folder: the test runs from tests/Ssx3Web.E2E/bin/{configuration}/{tfm}/.</summary>
    private static string WebRoot() =>
        Path.GetFullPath(Path.Combine(AppContext.BaseDirectory, "..", "..", "..", "..", ".."));

    private Uri Start(string environment, HubProcess? withHub, bool open = false, string? database = null)
    {
        var bin = new DirectoryInfo(AppContext.BaseDirectory.TrimEnd(Path.DirectorySeparatorChar));
        var tfm = bin.Name;
        var configuration = bin.Parent!.Name;
        var project = Path.Combine(WebRoot(), "src", "Ssx3Web");
        var published = environment != "Development";
        var root = published ? Path.Combine(project, "bin", configuration, tfm, "publish") : project;
        var dll = Path.Combine(published ? root : Path.Combine(project, "bin", configuration, tfm), "Ssx3Web.dll");
        if (!File.Exists(dll))
        {
            var how = published ? "Publish it first (web/build.sh publish)." : "Build it first (web/build.sh build).";
            throw new FileNotFoundException(how, dll);
        }

        var url = new Uri($"http://127.0.0.1:{FreePort()}");
        var info = new ProcessStartInfo("dotnet")
        {
            WorkingDirectory = root,
            RedirectStandardInput = withHub is not null,
            RedirectStandardOutput = true,
            RedirectStandardError = true,
            UseShellExecute = false,
        };
        info.ArgumentList.Add(dll);
        info.ArgumentList.Add("--urls");
        info.ArgumentList.Add(url.ToString().TrimEnd('/'));
        info.Environment["ASPNETCORE_ENVIRONMENT"] = environment;
        info.Environment["DOTNET_NOLOGO"] = "1";
        if (withHub is not null)
        {
            info.Environment["Hub__SocketPath"] = withHub.SocketPath;
            info.Environment["Hub__SecretSource"] = "stdin";
            info.Environment["Hub__StatusCacheSeconds"] = "0";
            info.Environment["Hub__UnreachableCacheSeconds"] = "0";
            info.Environment["Discord__AuthorizeUrl"] = Discord.BaseUrl + "/oauth2/authorize";
            info.Environment["Discord__ApiUrl"] = Discord.BaseUrl + "/api";
            info.Environment["Site__RootAdminDiscordId"] = RootAdminDiscordId;
            info.Environment["Site__RevalidateSeconds"] = "2";
            info.Environment["Site__SignInPerMinute"] = "1000";
            info.Environment["Site__RedeemPerMinute"] = "1000";        // round WR: many redeems from one address
            // Round WB7c: many tests, and the load test, from one address: the page limit out of their way (the
            // Development site keeps the default, which HubPageTests checks).
            info.Environment["Site__RequestBurst"] = "10000000";
            info.Environment["Site__RequestsPerSecond"] = "1000000";
            info.Environment["Site__DatabasePath"] = database ?? (open ? PublicDatabasePath : DatabasePath);
            if (open)
            {
                info.Environment["Site__Public"] = "true";
                info.Environment["Site__Indexing"] = "true";
            }
            else
            {
                // Round WB7b: the private site's tests change the hub and read the result at once (as the hub
                // status cache is off for them); the public site keeps the output cache, which PublicTests checks.
                info.Environment["Site__OutputCache"] = "false";
            }
            info.Environment["Site__Downloads"] = "true";
            info.Environment["Site__DownloadsPath"] = DownloadsPath;
            info.Environment["Site__ShotsPath"] = ShotsPath;
        }
        else
        {
            // The Development site serves no sign-in tests: a low limit, which AccountTests checks.
            info.Environment["Site__SignInPerMinute"] = "5";
        }

        var log = new StringBuilder();
        var process = new Process { StartInfo = info };
        process.OutputDataReceived += (_, e) => { lock (log) { log.AppendLine(e.Data); } };
        process.ErrorDataReceived += (_, e) => { lock (log) { log.AppendLine(e.Data); } };
        process.Start();
        process.BeginOutputReadLine();
        process.BeginErrorReadLine();
        if (withHub is not null)
        {
            // As the box's unit does: the env file on standard input, then end of file.
            process.StandardInput.Write($"# e2e\nSSX3_INTERNAL_SECRET={withHub.Secret}\n"
                + $"DISCORD_CLIENT_ID={FakeDiscord.ClientId}\nDISCORD_CLIENT_SECRET={FakeDiscord.ClientSecret}\n");
            process.StandardInput.Close();
        }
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
