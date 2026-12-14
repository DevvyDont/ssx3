using System.Collections.Concurrent;
using System.Net;
using System.Net.Http.Headers;
using System.Net.Http.Json;
using System.Text;
using System.Text.Json;
using Microsoft.AspNetCore.Builder;
using Microsoft.AspNetCore.Hosting;
using Microsoft.AspNetCore.Http.Features;
using Microsoft.AspNetCore.Hosting.Server;
using Microsoft.AspNetCore.Hosting.Server.Features;
using Microsoft.Extensions.Configuration;
using Microsoft.Extensions.DependencyInjection;
using Microsoft.Extensions.Hosting;
using Microsoft.Extensions.Logging;
using SSX3Plus.Core;
using Ssx3Web.Data;
using Ssx3Web.Downloads;
using Ssx3Web.Hub;
using Xunit;

namespace Ssx3Web.Components.Tests;

/// <summary>
/// Round LW (the launcher's DESIGN.md 2.4 item 8, 2.8): the launcher's endpoints on a real Kestrel (a free loopback
/// port), web.db in memory, a fake hub and the test's clock: the link flow (pending, declined, expired, linked once),
/// a banned or deleted account's key refused and its links ended, a game server that doesn't answer (503, never 401),
/// ranges and the daily cap, the envelope from downloads/current (the old one never served after a switch, a zip only
/// from the folder whose envelope names it), unlinking; the shared release vectors through the site's linked reader;
/// and no key, link code or user code in any log line, every category at Trace.
/// </summary>
public sealed class LinkTests : IAsyncDisposable
{
    private const long Account = 1001;
    private static CancellationToken Cancel => Xunit.TestContext.Current.CancellationToken;
    private static readonly string Vectors = Path.Combine(AppContext.BaseDirectory, "release_vectors");

    private readonly FakeHub.StepTime clock = new();
    private readonly WebDb db = new(null);
    private readonly string root = Path.Combine(Path.GetTempPath(), "ssx3web-lw-" + Guid.NewGuid().ToString("N"));
    private readonly ConcurrentQueue<string> logLines = new();
    private WebApplication? app;
    private HttpClient? http;
    private string accountState = "ok";          // ok, banned, gone, down
    private int hubCalls;

    private HttpClient Http => http!;

    private LinkStore Links => app!.Services.GetRequiredService<LinkStore>();

    private async Task StartAsync(int cap = 20, bool downloads = true)
    {
        await db.MigrateAsync(Cancel);
        Directory.CreateDirectory(root);
        var builder = WebApplication.CreateSlimBuilder();
        builder.WebHost.UseUrls("http://127.0.0.1:0");
        builder.Configuration["Site:Downloads"] = downloads ? "true" : "false";
        builder.Configuration["Site:DownloadsPath"] = root;
        builder.Configuration["Site:UpdateDailyCap"] = cap.ToString(System.Globalization.CultureInfo.InvariantCulture);
        builder.Logging.ClearProviders();
        builder.Logging.SetMinimumLevel(LogLevel.Trace);
        builder.Logging.AddProvider(new QueueLogs(logLines));
        var (hub, _) = FakeHub.Client(HubReply);
        builder.Services.AddSingleton(db);
        builder.Services.AddSingleton<TimeProvider>(clock);
        builder.Services.AddSingleton(hub);
        builder.Services.AddSingleton<LinkStore>();
        builder.Services.AddSingleton<DownloadStore>();
        builder.Services.AddSingleton<ClientDownloads>();
        builder.Services.AddSingleton<UpdateChannel>();
        builder.Services.AddSingleton<LinkedAccounts>();
        app = builder.Build();
        app.MapLauncher();
        await app.StartAsync(Cancel);
        var address = app.Services.GetRequiredService<IServer>().Features.GetRequiredFeature<IServerAddressesFeature>()
            .Addresses.First();
        http = new HttpClient { BaseAddress = new Uri(address) };
    }

    private HttpResponseMessage HubReply(HttpRequestMessage request)
    {
        Interlocked.Increment(ref hubCalls);
        return accountState switch
        {
            "down" => FakeHub.Json(HttpStatusCode.ServiceUnavailable, "{\"error\": \"busy\"}"),
            "gone" => FakeHub.Json(HttpStatusCode.NotFound, "{\"error\": \"no_account\"}"),
            "banned" => FakeHub.Json(HttpStatusCode.OK, FakeHub.AccountJson().Replace("\"banned\": false",
                "\"banned\": true", StringComparison.Ordinal)),
            _ => FakeHub.Json(HttpStatusCode.OK, FakeHub.AccountJson()),
        };
    }

    /// <inheritdoc />
    public async ValueTask DisposeAsync()
    {
        http?.Dispose();
        if (app is not null)
        {
            await app.StopAsync(CancellationToken.None);
            await app.DisposeAsync();
        }
        db.Dispose();
        if (Directory.Exists(root))
        {
            Directory.Delete(root, recursive: true);
        }
    }

    private sealed record Start(string LinkCode, string UserCode, string VerifyUrlComplete, int Interval, int ExpiresIn);

    private async Task<Start> StartLinkAsync()
    {
        using var response = await Http.PostAsync("/get/link/start", null, Cancel);
        Assert.Equal(HttpStatusCode.OK, response.StatusCode);
        using var json = JsonDocument.Parse(await response.Content.ReadAsStringAsync(Cancel));
        var r = json.RootElement;
        return new Start(r.GetProperty("link_code").GetString()!, r.GetProperty("user_code").GetString()!,
            r.GetProperty("verify_url_complete").GetString()!, r.GetProperty("interval").GetInt32(),
            r.GetProperty("expires_in").GetInt32());
    }

    private async Task<(HttpStatusCode Status, string Body)> PollAsync(string linkCode)
    {
        using var response = await Http.PostAsJsonAsync("/get/link/token", new Dictionary<string, string>
        {
            ["link_code"] = linkCode,
        }, Cancel);
        return (response.StatusCode, await response.Content.ReadAsStringAsync(Cancel));
    }

    private async Task<string> LinkAsync()
    {
        var start = await StartLinkAsync();
        Assert.True(await Links.DecideAsync(start.UserCode, Account, approve: true, Cancel));
        var (status, body) = await PollAsync(start.LinkCode);
        Assert.Equal(HttpStatusCode.OK, status);
        return JsonDocument.Parse(body).RootElement.GetProperty("key").GetString()!;
    }

    private HttpRequestMessage Get(string path, string? key, string? range = null)
    {
        var request = new HttpRequestMessage(HttpMethod.Get, path);
        if (key is not null)
        {
            request.Headers.Authorization = new AuthenticationHeaderValue("Bearer", key);
        }
        if (range is not null)
        {
            request.Headers.Range = RangeHeaderValue.Parse(range);
        }
        return request;
    }

    /// <summary>A release folder: <paramref name="vector"/> (a shared vector's envelope) as manifest.txt, and the two
    /// update zips it names as files of the manifest's sizes (sparse; the site checks the size, downloads-add the
    /// hashes); <c>current</c> points at it.</summary>
    private string Release(string folder, string vector)
    {
        var dir = Directory.CreateDirectory(Path.Combine(root, folder)).FullName;
        var envelope = File.ReadAllBytes(Path.Combine(Vectors, vector));
        File.WriteAllBytes(Path.Combine(dir, "manifest.txt"), envelope);
        var manifest = ReleaseManifest.Parse(Envelope.Parse(envelope).Manifest);
        foreach (var zip in new[] { manifest.Game.Zip, manifest.Launcher.Zip })
        {
            using var file = File.Create(Path.Combine(dir, zip.Name));
            file.SetLength(zip.Size);
            file.Position = zip.Size - 4;
            file.Write(Encoding.ASCII.GetBytes(folder[..4]));
        }
        var current = Path.Combine(root, "current");
        File.Delete(current);
        Directory.CreateSymbolicLink(current, folder);
        return dir;
    }

    private static string GameZip => "ssx3-game-0.8.0-alpha+3f2a91c0.zip";

    [Fact]
    public async Task The_link_flow_pending_declined_expired_and_linked_once()
    {
        await StartAsync();
        var start = await StartLinkAsync();
        Assert.Matches("^[BCDFGHJKLMNPQRSTVWXZ]{4}-[BCDFGHJKLMNPQRSTVWXZ]{4}$", start.UserCode);
        Assert.Matches("^lc_[A-Za-z0-9_-]{43}$", start.LinkCode);
        Assert.EndsWith("/link?code=" + start.UserCode, start.VerifyUrlComplete, StringComparison.Ordinal);
        Assert.Equal((5, 600), (start.Interval, start.ExpiresIn));

        Assert.Equal(HttpStatusCode.PreconditionRequired, (await PollAsync(start.LinkCode)).Status);    // pending
        Assert.NotNull(await Links.PendingAsync(start.UserCode, Cancel));
        Assert.True(await Links.DecideAsync(start.UserCode, Account, approve: true, Cancel));
        Assert.False(await Links.DecideAsync(start.UserCode, Account, approve: false, Cancel));       // decided once
        var (status, body) = await PollAsync(start.LinkCode);
        Assert.Equal(HttpStatusCode.OK, status);
        var key = JsonDocument.Parse(body).RootElement.GetProperty("key").GetString()!;
        Assert.Matches("^dk_[A-Za-z0-9_-]{43}$", key);
        Assert.Equal(HttpStatusCode.Gone, (await PollAsync(start.LinkCode)).Status);              // linked once
        var links = await Links.ForAccountAsync(Account, Cancel);
        Assert.Equal(LinkStore.Hash(key), Assert.Single(links).KeyHash);                            // only the hash

        var declined = await StartLinkAsync();
        Assert.True(await Links.DecideAsync(declined.UserCode, Account, approve: false, Cancel));
        Assert.Equal(HttpStatusCode.Forbidden, (await PollAsync(declined.LinkCode)).Status);

        var late = await StartLinkAsync();
        clock.Advance(TimeSpan.FromMinutes(10) + TimeSpan.FromSeconds(1));
        Assert.Equal(HttpStatusCode.Gone, (await PollAsync(late.LinkCode)).Status);                 // expired
        Assert.Null(await Links.PendingAsync(late.UserCode, Cancel));
        Assert.False(await Links.DecideAsync(late.UserCode, Account, approve: true, Cancel));

        Assert.Equal(HttpStatusCode.Gone, (await PollAsync("lc_" + new string('A', 43))).Status);   // unknown
        using var bad = await Http.PostAsync("/get/link/token", new StringContent("{\"link_code\": 7}", Encoding.UTF8,
            "application/json"), Cancel);
        Assert.Equal(HttpStatusCode.BadRequest, bad.StatusCode);
        Assert.Single(await Links.ForAccountAsync(Account, Cancel));
    }

    [Fact]
    public async Task User_codes_are_read_in_any_case_with_spaces_and_dashes()
    {
        Assert.Equal("BCDF-GHJK", LinkStore.NormalizeUserCode(" bcdf ghjk "));
        Assert.Equal("BCDF-GHJK", LinkStore.NormalizeUserCode("BCDFGHJK"));
        Assert.Null(LinkStore.NormalizeUserCode("BCDF-GHJA"));        // a vowel: never in a code
        Assert.Null(LinkStore.NormalizeUserCode("BCDF-GHJ"));
        Assert.Null(LinkStore.NormalizeUserCode("BCDF-GHJKL"));
        Assert.Null(LinkStore.NormalizeUserCode(null));
    }

    [Fact]
    public async Task A_banned_or_deleted_account_s_key_is_refused_and_its_links_end()
    {
        await StartAsync();
        Release("rel7", "seq7.txt");
        var key = await LinkAsync();
        using (var ok = await Http.SendAsync(Get("/get/update/alpha/" + GameZip, key, "bytes=0-9"), Cancel))
        {
            Assert.Equal(HttpStatusCode.PartialContent, ok.StatusCode);
        }
        accountState = "banned";
        clock.Advance(LinkedAccounts.Keep);                  // the cached answer (a minute) runs out
        using (var refused = await Http.SendAsync(Get("/get/update/alpha/" + GameZip, key), Cancel))
        {
            Assert.Equal(HttpStatusCode.Unauthorized, refused.StatusCode);
            Assert.Equal("Bearer", refused.Headers.WwwAuthenticate.Single().Scheme);
        }
        Assert.Equal("banned", Assert.Single(await Links.ForAccountAsync(Account, Cancel)).EndedWhy);
        accountState = "ok";                                 // an unban doesn't bring an ended link back
        clock.Advance(LinkedAccounts.Keep);
        using (var still = await Http.SendAsync(Get("/get/update/alpha/" + GameZip, key), Cancel))
        {
            Assert.Equal(HttpStatusCode.Unauthorized, still.StatusCode);
        }

        // A banned rider's approved code gives no key.
        accountState = "banned";
        clock.Advance(LinkedAccounts.Keep);
        var start = await StartLinkAsync();
        Assert.True(await Links.DecideAsync(start.UserCode, Account, approve: true, Cancel));
        Assert.Equal(HttpStatusCode.Forbidden, (await PollAsync(start.LinkCode)).Status);

        accountState = "ok";
        clock.Advance(LinkedAccounts.Keep);
        var other = await LinkAsync();
        accountState = "gone";
        clock.Advance(LinkedAccounts.Keep);
        using (var gone = await Http.SendAsync(Get("/get/update/alpha", other), Cancel))
        {
            Assert.Equal(HttpStatusCode.Unauthorized, gone.StatusCode);
        }
        Assert.Contains(await Links.ForAccountAsync(Account, Cancel), l => l.EndedWhy == "deleted");
    }

    [Fact]
    public async Task A_game_server_that_doesn_t_answer_is_503_never_401_and_ends_nothing()
    {
        await StartAsync();
        Release("rel7", "seq7.txt");
        accountState = "down";
        var start = await StartLinkAsync();
        Assert.True(await Links.DecideAsync(start.UserCode, Account, approve: true, Cancel));
        Assert.Equal(HttpStatusCode.ServiceUnavailable, (await PollAsync(start.LinkCode)).Status);
        accountState = "ok";
        var key = JsonDocument.Parse((await PollAsync(start.LinkCode)).Body).RootElement.GetProperty("key").GetString();
        accountState = "down";
        clock.Advance(LinkedAccounts.Keep);
        using (var zip = await Http.SendAsync(Get("/get/update/alpha/" + GameZip, key), Cancel))
        {
            Assert.Equal(HttpStatusCode.ServiceUnavailable, zip.StatusCode);
        }
        using (var envelope = await Http.SendAsync(Get("/get/update/alpha", key), Cancel))
        {
            Assert.Equal(HttpStatusCode.OK, envelope.StatusCode);        // the envelope never waits for the hub
        }
        Assert.True(Assert.Single(await Links.ForAccountAsync(Account, Cancel)).Live);
    }

    [Fact]
    public async Task Update_zips_need_a_live_key_honour_ranges_and_count_resumes_apart()
    {
        await StartAsync(cap: 2);
        var dir = Release("rel7", "seq7.txt");
        using (var none = await Http.SendAsync(Get("/get/update/alpha/" + GameZip, null), Cancel))
        {
            Assert.Equal(HttpStatusCode.Unauthorized, none.StatusCode);
        }
        using (var stranger = await Http.SendAsync(Get("/get/update/alpha/" + GameZip, "dk_" + new string('Q', 43)),
                   Cancel))
        {
            Assert.Equal(HttpStatusCode.Unauthorized, stranger.StatusCode);
        }
        var key = await LinkAsync();
        using (var other = await Http.SendAsync(Get("/get/update/alpha/ssx3-0.8.0-alpha+3f2a91c0.zip", key), Cancel))
        {
            Assert.Equal(HttpStatusCode.NotFound, other.StatusCode);      // only the zips the envelope names
        }
        using (var channel = await Http.SendAsync(Get("/get/update/public/" + GameZip, key), Cancel))
        {
            Assert.Equal(HttpStatusCode.NotFound, channel.StatusCode);
        }
        using (var whole = await Http.SendAsync(Get("/get/update/alpha/ssx3-launcher-1.0.0.zip", key), Cancel))
        {
            Assert.Equal(HttpStatusCode.OK, whole.StatusCode);
            Assert.Equal(27779539, whole.Content.Headers.ContentLength);
            Assert.Equal("application/zip", whole.Content.Headers.ContentType?.MediaType);
            Assert.Contains("no-store", whole.Headers.CacheControl?.ToString(), StringComparison.Ordinal);
        }
        using (var tail = await Http.SendAsync(Get("/get/update/alpha/" + GameZip, key, "bytes=16512341-"), Cancel))
        {
            Assert.Equal(HttpStatusCode.PartialContent, tail.StatusCode);         // a resume: not counted
            Assert.Equal("rel7", await tail.Content.ReadAsStringAsync(Cancel));
            Assert.Equal(16512341, tail.Content.Headers.ContentRange?.From);
        }
        using (var second = await Http.SendAsync(Get("/get/update/alpha/" + GameZip, key, "bytes=0-99"), Cancel))
        {
            Assert.Equal(HttpStatusCode.PartialContent, second.StatusCode);       // from the start: counted (2 of 2)
        }
        using (var capped = await Http.SendAsync(Get("/get/update/alpha/" + GameZip, key), Cancel))
        {
            Assert.Equal(HttpStatusCode.TooManyRequests, capped.StatusCode);
            Assert.NotNull(capped.Headers.RetryAfter);
        }
        using (var resumed = await Http.SendAsync(Get("/get/update/alpha/" + GameZip, key, "bytes=100-"), Cancel))
        {
            Assert.Equal(HttpStatusCode.PartialContent, resumed.StatusCode);      // resumes have their own cap
        }
        clock.Advance(TimeSpan.FromDays(1));                                       // the next UTC day
        accountState = "ok";
        using (var tomorrow = await Http.SendAsync(Get("/get/update/alpha/" + GameZip, key), Cancel))
        {
            Assert.Equal(HttpStatusCode.OK, tomorrow.StatusCode);
        }
        var counts = await app!.Services.GetRequiredService<DownloadStore>().ForAccountAsync(Account, Cancel);
        Assert.Equal(2, counts.Single(c => c.DownloadId == GameZip).Count);         // counted as /get's, per account
        Assert.True(Directory.Exists(dir));
    }

    [Fact]
    public async Task The_envelope_comes_from_current_and_the_old_one_is_never_served_after_a_switch()
    {
        await StartAsync();
        using (var empty = await Http.GetAsync("/get/update/alpha", Cancel))
        {
            Assert.Equal(HttpStatusCode.NotFound, empty.StatusCode);
        }
        Release("rel7", "seq7.txt");
        var key = await LinkAsync();
        using (var first = await Http.GetAsync("/get/update/alpha", Cancel))
        {
            Assert.Equal(HttpStatusCode.OK, first.StatusCode);
            Assert.Equal(File.ReadAllBytes(Path.Combine(Vectors, "seq7.txt")),
                await first.Content.ReadAsByteArrayAsync(Cancel));
            Assert.Equal("no-store", first.Headers.CacheControl?.ToString());
        }
        Release("rel8", "seq8.txt");                    // downloads-add's switch: current -> the new folder
        using (var second = await Http.GetAsync("/get/update/alpha", Cancel))
        {
            Assert.Equal(File.ReadAllBytes(Path.Combine(Vectors, "seq8.txt")),
                await second.Content.ReadAsByteArrayAsync(Cancel));
        }
        using (var zip = await Http.SendAsync(Get("/get/update/alpha/" + GameZip, key, "bytes=16512341-"), Cancel))
        {
            Assert.Equal("rel8", await zip.Content.ReadAsStringAsync(Cancel));   // the zip of the folder in use
        }
        // An envelope the reader refuses (another channel's) means no update at all.
        Release("relp", "bad_channel.txt");
        using (var refused = await Http.GetAsync("/get/update/alpha", Cancel))
        {
            Assert.Equal(HttpStatusCode.NotFound, refused.StatusCode);
        }
        // A 0.7.x folder (no envelope) offers nothing to launchers either.
        Directory.CreateDirectory(Path.Combine(root, "classic"));
        File.Delete(Path.Combine(root, "current"));
        Directory.CreateSymbolicLink(Path.Combine(root, "current"), "classic");
        using (var classic = await Http.GetAsync("/get/update/alpha", Cancel))
        {
            Assert.Equal(HttpStatusCode.NotFound, classic.StatusCode);
        }
    }

    [Fact]
    public async Task Unlinking_in_the_launcher_ends_the_key_and_a_key_sent_with_the_envelope_keeps_it_alive()
    {
        await StartAsync();
        Release("rel7", "seq7.txt");
        var key = await LinkAsync();
        clock.Advance(TimeSpan.FromDays(80));
        using (var check = await Http.SendAsync(Get("/get/update/alpha", key), Cancel))
        {
            Assert.Equal(HttpStatusCode.OK, check.StatusCode);                    // used now: 90 days from here
        }
        clock.Advance(TimeSpan.FromDays(80));
        using (var still = await Http.SendAsync(Get("/get/update/alpha/" + GameZip, key, "bytes=0-0"), Cancel))
        {
            Assert.Equal(HttpStatusCode.PartialContent, still.StatusCode);
        }
        clock.Advance(TimeSpan.FromDays(91));
        using (var unused = await Http.SendAsync(Get("/get/update/alpha", key), Cancel))
        {
            Assert.Equal(HttpStatusCode.Unauthorized, unused.StatusCode);         // 90 days unused end a link
        }
        Assert.Equal("unused", Assert.Single(await Links.ForAccountAsync(Account, Cancel)).EndedWhy);

        var again = await LinkAsync();
        using (var unlink = new HttpRequestMessage(HttpMethod.Delete, "/get/link"))
        {
            unlink.Headers.Authorization = new AuthenticationHeaderValue("Bearer", again);
            using var done = await Http.SendAsync(unlink, Cancel);
            Assert.Equal(HttpStatusCode.NoContent, done.StatusCode);
        }
        using (var twice = new HttpRequestMessage(HttpMethod.Delete, "/get/link"))
        {
            twice.Headers.Authorization = new AuthenticationHeaderValue("Bearer", again);
            using var done = await Http.SendAsync(twice, Cancel);
            Assert.Equal(HttpStatusCode.Unauthorized, done.StatusCode);
        }
        Assert.Contains(await Links.ForAccountAsync(Account, Cancel), l => l.EndedWhy == "launcher");
        clock.Advance(LinkStore.EndedKeep + TimeSpan.FromDays(1));
        Assert.Empty(await Links.ForAccountAsync(Account, Cancel));                // ended links go after 30 days
    }

    [Fact]
    public async Task Downloads_off_means_no_linking_and_no_update_channel()
    {
        await StartAsync(downloads: false);
        using var start = await Http.PostAsync("/get/link/start", null, Cancel);
        Assert.Equal(HttpStatusCode.NotFound, start.StatusCode);
        using var envelope = await Http.GetAsync("/get/update/alpha", Cancel);
        Assert.Equal(HttpStatusCode.NotFound, envelope.StatusCode);
    }

    [Fact]
    public async Task No_key_link_code_or_user_code_reaches_a_log()
    {
        await StartAsync();
        Release("rel7", "seq7.txt");
        var start = await StartLinkAsync();
        await PollAsync(start.LinkCode);
        Assert.True(await Links.DecideAsync(start.UserCode, Account, approve: true, Cancel));
        var key = JsonDocument.Parse((await PollAsync(start.LinkCode)).Body).RootElement.GetProperty("key").GetString()!;
        foreach (var path in new[] { "/get/update/alpha", "/get/update/alpha/" + GameZip, "/get/update/alpha/nope.zip" })
        {
            using var response = await Http.SendAsync(Get(path, key, "bytes=0-0"), Cancel);
        }
        using (var unlink = new HttpRequestMessage(HttpMethod.Delete, "/get/link"))
        {
            unlink.Headers.Authorization = new AuthenticationHeaderValue("Bearer", key);
            using var done = await Http.SendAsync(unlink, Cancel);
        }
        Assert.NotEmpty(logLines);                       // Trace: Kestrel's and hosting's request lines are there
        var all = string.Join("\n", logLines);
        Assert.DoesNotContain(key, all, StringComparison.Ordinal);
        Assert.DoesNotContain(key[3..], all, StringComparison.Ordinal);
        Assert.DoesNotContain(start.LinkCode[3..], all, StringComparison.Ordinal);
        Assert.DoesNotContain(start.UserCode, all, StringComparison.Ordinal);
        Assert.DoesNotContain("dk_", all, StringComparison.Ordinal);
        Assert.DoesNotContain("lc_", all, StringComparison.Ordinal);
    }

    [Fact]
    public void The_shared_release_vectors_pass_through_the_site_s_linked_reader()
    {
        TrustedKey Key(string n, KeyRole role) =>
            TrustedKey.FromPem(role, File.ReadAllText(Path.Combine(Vectors, $"test_key_{n}.pub.pem")));
        TrustedKey[] trusted = [Key("a", KeyRole.Release), Key("b", KeyRole.Backup)];
        var n = 0;
        foreach (var line in File.ReadAllLines(Path.Combine(Vectors, "cases.txt")).Where(l => l.Length > 0 && l[0] != '#'))
        {
            var c = line.Split('\t');
            var bytes = File.ReadAllBytes(Path.Combine(Vectors, c[0]));
            if (c[0] == "bad_envelope_crlf.txt" && !bytes.Contains((byte)'\r'))
            {
                // The fork's copy of this vector lost its CRs on the way in (git ls-files --eol: i/lf; notes'
                // TODO.md), so it reads as a valid envelope; the case is made here as release_manifest.py writes it.
                bytes = Encoding.ASCII.GetBytes(Encoding.ASCII.GetString(bytes).Replace("\n", "\r\n",
                    StringComparison.Ordinal));
            }
            string got;
            try
            {
                got = "ok:" + ManifestVerifier.Open(bytes, trusted, c[1])
                    .SignedBy.ToString().ToLowerInvariant();
            }
            catch (ManifestRefusedException e)
            {
                got = "refused:" + e.Code.ToString().ToLowerInvariant();
            }
            Assert.True(got == c[2], $"{c[0]}: {got}, not {c[2]}");
            n++;
        }
        Assert.True(n >= 39, $"only {n} cases");
    }

    private sealed class QueueLogs(ConcurrentQueue<string> lines) : ILoggerProvider
    {
        public ILogger CreateLogger(string categoryName) => new Logger(categoryName, lines);

        public void Dispose()
        {
        }

        private sealed class Logger(string category, ConcurrentQueue<string> lines) : ILogger
        {
            public IDisposable? BeginScope<TState>(TState state) where TState : notnull => null;

            public bool IsEnabled(LogLevel logLevel) => true;

            public void Log<TState>(LogLevel logLevel, EventId eventId, TState state, Exception? exception,
                Func<TState, Exception?, string> formatter) =>
                lines.Enqueue($"{logLevel} {category}: {formatter(state, exception)} {exception}");
        }
    }
}
