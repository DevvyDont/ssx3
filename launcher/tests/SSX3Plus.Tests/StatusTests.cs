// DESIGN.md 5.1, 8.2 item 5: /v1/status asked with the installed game's build id; its answers; the origin's rules.
using System.Net;
using System.Text;
using SSX3Plus.Core;

namespace SSX3Plus.Tests;

public sealed class StatusTests
{
    sealed class Fake(HttpStatusCode code, string body) : HttpMessageHandler
    {
        public HttpRequestMessage? Seen;

        protected override Task<HttpResponseMessage> SendAsync(HttpRequestMessage r, CancellationToken ct)
        {
            Seen = r;
            return Task.FromResult(new HttpResponseMessage(code) {
                Content = new StringContent(body, Encoding.UTF8, "application/json") });
        }
    }

    static async Task<(OnlineStatus, Fake)> Ask(HttpStatusCode code, string body)
    {
        var fake = new Fake(code, body);
        using var http = new HttpClient(fake);
        var st = await StatusClient.FetchAsync(http, new Uri("https://example.test"), "0.8.0-alpha+3f2a91c0",
                                               TestContext.Current.CancellationToken);
        return (st, fake);
    }

    [Fact]
    public async Task OpenWithTheBuildHeader()
    {
        var (st, fake) = await Ask(HttpStatusCode.OK, """
            {"message": "Welcome\u0007 to the alpha", "region": "EU", "ping_ms": 0, "maintenance": false,
             "min_build": "", "online": {"riders": 7, "races": 1, "searching": 0}}
            """);
        Assert.Equal(new OnlineStatus(OnlineState.Open, 7, 1, "Welcome to the alpha"), st);
        Assert.Equal("https://example.test/v1/status", fake.Seen!.RequestUri!.ToString());
        Assert.Equal("0.8.0-alpha+3f2a91c0", fake.Seen.Headers.GetValues("X-SSX3-Build").Single());
        Assert.Equal("SSX 3 Online: 7 riders, 1 event", st.Chip);
    }

    [Fact]
    public async Task MaintenanceUpdateNeededAndFailures()
    {
        var maintenance = await Ask(HttpStatusCode.OK, """{"maintenance": true, "message": "Back at 18:00"}""");
        Assert.Equal(OnlineState.Maintenance, maintenance.Item1.State);
        Assert.Equal(OnlineState.UpdateNeeded, (await Ask(HttpStatusCode.UpgradeRequired, "{}")).Item1.State);
        var (bad, _) = await Ask(HttpStatusCode.ServiceUnavailable, "");
        Assert.Equal(new OnlineStatus(OnlineState.Unreachable, Message: "HTTP 503"), bad);
        Assert.Equal(OnlineState.Unreachable, (await Ask(HttpStatusCode.OK, "not json")).Item1.State);
        Assert.Equal(OnlineState.Unreachable, (await Ask(HttpStatusCode.Found, "")).Item1.State);   // no redirects
        var (neg, _) = await Ask(HttpStatusCode.OK, """{"online": {"riders": -4, "races": -1}}""");
        Assert.Equal(new OnlineStatus(OnlineState.Open, 0, 0, ""), neg);
        Assert.Equal(200, OnlineStatus.Clean(new string('x', 500)).Length);
    }

    [Theory]
    [InlineData("https://ssx3.example", null, "https://ssx3.example/")]
    [InlineData("https://ssx3.example/", "https://other.example", "https://ssx3.example/")]   // compiled in wins
    [InlineData("", "https://dev.example:8443", "https://dev.example:8443/")]
    [InlineData("", "http://127.0.0.1:5280", "http://127.0.0.1:5280/")]                     // development: loopback
    [InlineData("", "http://dev.example", null)]
    [InlineData("http://127.0.0.1:5280", null, null)]                                       // a release: https only
    [InlineData("", "https://dev.example/v1", null)]
    [InlineData("", "https://user@dev.example", null)]
    [InlineData("", "ftp://dev.example", null)]
    [InlineData("", "", null)]
    public void TheOriginsRules(string compiled, string? env, string? want) =>
        Assert.Equal(want, StatusClient.ResolveOrigin(compiled, env)?.ToString());
}
