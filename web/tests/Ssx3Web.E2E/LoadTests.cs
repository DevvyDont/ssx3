using System.Diagnostics;
using System.Globalization;
using System.Net;
using System.Text;
using Xunit;

namespace Ssx3Web.E2E;

/// <summary>
/// Round WB7c (WEB.md 10, WB7 "load test"): how much the site takes on this machine, in three phases: strangers on
/// the public site (the output cache answers), strangers where nothing is cached (the private test site, cache and hub
/// status cache off: every answer asks the hub), and a signed-in rider on the public site (never cached). Explicit
/// only (<c>-explicit only</c>): CI doesn't run it. It writes TestResults/load-report.txt and fails only on errors.
/// </summary>
[Collection(SiteFixture.HubState)]
public sealed class LoadTests(SiteFixture site, ITestOutputHelper output)
{
    private static readonly string[] Public =
    [
        "/", "/status", "/leaderboards", "/leaderboards/race-ara1", "/leaderboards/race-ara1?page=2",
        "/leaderboards/bigair-aba1", "/leaderboards/race-abc1", "/ranked", "/riders/Zephyr", "/riders/Kestrel",
        "/events/race1_37401_20261201-130100", "/news", "/legal/privacy",
    ];

    [Fact(Explicit = true)]
    public async Task The_site_holds_up_under_load()
    {
        var report = new StringBuilder();
        report.AppendLine(CultureInfo.InvariantCulture, $"load test, {DateTimeOffset.UtcNow:yyyy-MM-dd HH:mm} UTC, {Environment.ProcessorCount} cpus");
        report.AppendLine("phase                       conc  requests    rps    p50 ms   p95 ms   p99 ms   max ms  errors  limited");
        var errors = 0;
        errors += await PhaseAsync(report, "strangers, public, cached", site.PublicUrl, Public, null, 32, 15);
        errors += await PhaseAsync(report, "strangers, nothing cached", site.ProdUrl, ["/", "/status"], null, 16, 15);

        var context = await site.Browser.NewContextAsync();
        var page = await context.NewPageAsync();
        Assert.Equal("/account", await site.SignInAsync(page, (100000000000000000L + 1046).ToString(
            CultureInfo.InvariantCulture), site.PublicUrl));
        var cookie = (await context.CookiesAsync()).Single(c => c.Name == "__Host-ssx3web");
        await context.CloseAsync();
        errors += await PhaseAsync(report, "signed in, public, live", site.PublicUrl,
            ["/leaderboards/race-ara1", "/riders/Zephyr", "/leaderboards", "/events/race1_37401_20261201-130100"],
            $"{cookie.Name}={cookie.Value}", 8, 15);

        output.WriteLine(report.ToString());
        var file = Path.Combine(Path.GetDirectoryName(site.SnapshotDir)!, "load-report.txt");
        Directory.CreateDirectory(Path.GetDirectoryName(file)!);
        await File.WriteAllTextAsync(file, report.ToString(), TestContext.Current.CancellationToken);
        Assert.True(errors == 0, report.ToString());
    }

    private static async Task<int> PhaseAsync(StringBuilder report, string name, Uri root, string[] paths, string? cookie,
        int concurrency, int seconds)
    {
        using var http = new HttpClient(new SocketsHttpHandler
        {
            AllowAutoRedirect = false, UseCookies = false, MaxConnectionsPerServer = concurrency,
        });
        async Task<(double Ms, HttpStatusCode Status)> OneAsync(int i)
        {
            using var request = new HttpRequestMessage(HttpMethod.Get, new Uri(root, paths[i % paths.Length]));
            if (cookie is not null)
            {
                request.Headers.Add("Cookie", cookie);
            }
            var clock = Stopwatch.StartNew();
            using var answer = await http.SendAsync(request);
            await answer.Content.CopyToAsync(Stream.Null);
            return (clock.Elapsed.TotalMilliseconds, answer.StatusCode);
        }

        for (var i = 0; i < paths.Length * 2; i++)
        {
            await OneAsync(i);                                  // warm: the JIT, the cache, the connections
        }
        var samples = new List<double>();
        var errors = 0;
        var limited = 0;                                        // 429: the page limit, counted apart from errors
        var next = 0;
        var deadline = Stopwatch.StartNew();
        var workers = Enumerable.Range(0, concurrency).Select(async _ =>
        {
            var mine = new List<double>();
            var bad = 0;
            var refused = 0;
            while (deadline.Elapsed.TotalSeconds < seconds)
            {
                var (ms, status) = await OneAsync(Interlocked.Increment(ref next));
                mine.Add(ms);
                refused += status == HttpStatusCode.TooManyRequests ? 1 : 0;
                bad += status is HttpStatusCode.OK or HttpStatusCode.TooManyRequests ? 0 : 1;
            }
            lock (samples)
            {
                samples.AddRange(mine);
                errors += bad;
                limited += refused;
            }
        });
        await Task.WhenAll(workers);
        var took = deadline.Elapsed.TotalSeconds;
        samples.Sort();
        double At(double q) => samples[Math.Min(samples.Count - 1, (int)(q * samples.Count))];
        report.AppendLine(CultureInfo.InvariantCulture,
            $"{name,-27} {concurrency,4} {samples.Count,9} {samples.Count / took,6:0} {At(0.50),9:0.0} {At(0.95),8:0.0} {At(0.99),8:0.0} {samples[^1],8:0.0} {errors,7} {limited,8}");
        return errors + limited;
    }
}
