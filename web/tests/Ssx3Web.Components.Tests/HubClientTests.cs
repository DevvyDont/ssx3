using System.Net;
using System.Text;
using Microsoft.Extensions.Logging.Abstractions;
using Microsoft.Extensions.Options;
using Ssx3Web.Hub;
using Xunit;

namespace Ssx3Web.Components.Tests;

/// <summary>
/// Round WB1 (WEB.md 3.5 H2): the hub client's edge cases with a stand-in handler: the secret's rules, replies the
/// site can't read, a hub that doesn't answer, and the status cache's windows. The real hub's replies are the
/// contract tests' (tests/Ssx3Web.Contract.Tests).
/// </summary>
public sealed class HubClientTests
{
    private const string Secret = "0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef";

    private const string StatusJson = """
        {"status": {"message": "SSX 3 alpha", "region": "EU", "ping_ms": 0, "maintenance": false, "min_build": "",
         "online": {"riders": 2, "races": 1, "searching": 0}}, "internal_writes": false, "alpha": true,
         "builds": [{"id": "0.6.0-alpha+abc", "label": "ALPHA 0.6.0"}], "builds_any": false, "data": ["x"],
         "maintenance": {"on": false, "message": ""}, "max_races": 4, "races_live": 1, "accounts": 9,
         "signed_in": 2, "lobbies": 1, "searching": 0, "invites_unused": 3, "records": {"on": true, "epoch": "alpha"},
         "crash_reports": true, "started_at": "2026-12-10T15:00:00Z", "uptime_s": 60, "a_new_field": 1}
        """;

    [Theory]
    [InlineData("SSX3_INTERNAL_SECRET=" + Secret, true)]
    [InlineData("# a comment\n\nDISCORD_CLIENT_SECRET=x\nSSX3_INTERNAL_SECRET=\"" + Secret + "\"\n", true)]
    [InlineData("SSX3_INTERNAL_SECRET='" + Secret + "'", true)]
    [InlineData(" SSX3_INTERNAL_SECRET = " + Secret + " ", true)]
    [InlineData("SSX3_INTERNAL_SECRET=short", false)]
    [InlineData("SSX3_INTERNAL_SECRET=" + Secret + " with spaces", false)]
    [InlineData("DISCORD_CLIENT_SECRET=" + Secret, false)]
    [InlineData("", false)]
    public void Secret_follows_the_hubs_rules(string text, bool usable)
    {
        var secrets = HubSecrets.Parse(text);
        Assert.Equal(usable, secrets.InternalSecret is not null);
        Assert.Equal(usable, secrets.Problem is null);
        if (usable)
        {
            Assert.Equal(Secret, secrets.InternalSecret);
        }
    }

    [Fact]
    public void Secret_comes_from_stdin_or_a_file_never_elsewhere()
    {
        var stdin = HubSecrets.Load("stdin", () => new MemoryStream(Encoding.UTF8.GetBytes(
            "DISCORD_CLIENT_ID=1\nSSX3_INTERNAL_SECRET=" + Secret + "\n")));
        Assert.Equal(Secret, stdin.InternalSecret);
        var file = Path.GetTempFileName();
        try
        {
            File.WriteAllText(file, "SSX3_INTERNAL_SECRET=" + Secret);
            Assert.Equal(Secret, HubSecrets.Load("file:" + file).InternalSecret);
        }
        finally
        {
            File.Delete(file);
        }
        Assert.Null(HubSecrets.Load("").InternalSecret);
        Assert.Null(HubSecrets.Load("env:SSX3_INTERNAL_SECRET").InternalSecret);
        Assert.NotNull(HubSecrets.Load("file:/nonexistent/secret").Problem);
    }

    [Fact]
    public async Task Status_is_read_and_unknown_fields_are_ignored()
    {
        var (client, handler) = Client(_ => Json(HttpStatusCode.OK, StatusJson));
        var result = await client.GetStatusAsync(TestContext.Current.CancellationToken);
        Assert.Equal(HubOutcome.Ok, result.Outcome);
        Assert.Equal(2, result.Value!.SignedIn);
        Assert.Equal("ALPHA 0.6.0", Assert.Single(result.Value.Builds).Label);
        Assert.Equal(new DateTimeOffset(2026, 12, 10, 15, 0, 0, TimeSpan.Zero), result.Value.StartedAt);
        Assert.Equal("Bearer " + Secret, handler.Last!.Headers.Authorization!.ToString());
        Assert.Equal("/i/v1/status", handler.Last.RequestUri!.AbsolutePath);
    }

    [Fact]
    public async Task Replies_the_site_cant_read_are_errors_not_values()
    {
        var cancel = TestContext.Current.CancellationToken;
        var (html, _) = Client(_ => new HttpResponseMessage(HttpStatusCode.BadRequest)
        {
            Content = new StringContent("<html>Bad request</html>", Encoding.UTF8, "text/html"),
        });
        Assert.Equal((HubOutcome.Error, 400, "bad_reply"), Outcome(await html.GetStatusAsync(cancel)));
        var (json401, _) = Client(_ => Json(HttpStatusCode.Unauthorized,
            """{"error": "unauthorized", "message": "The internal API needs its bearer secret."}"""));
        Assert.Equal((HubOutcome.Error, 401, "unauthorized"), Outcome(await json401.GetStatusAsync(cancel)));
        var (broken, _) = Client(_ => Json(HttpStatusCode.OK, """{"status": """));
        Assert.Equal((HubOutcome.Error, 200, "bad_reply"), Outcome(await broken.GetStatusAsync(cancel)));
    }

    [Fact]
    public async Task No_answer_is_unreachable()
    {
        var cancel = TestContext.Current.CancellationToken;
        var (refused, _) = Client(_ => throw new HttpRequestException("Connection refused"));
        Assert.Equal(HubOutcome.Unreachable, (await refused.GetStatusAsync(cancel)).Outcome);
        var (slow, _) = Client(_ => throw new TaskCanceledException("timeout"));
        Assert.Equal(HubOutcome.Unreachable, (await slow.GetStatusAsync(cancel)).Outcome);
        var unconfigured = new HubClient(null, HubSecrets.Parse("SSX3_INTERNAL_SECRET=" + Secret),
            NullLogger<HubClient>.Instance);
        Assert.Equal(HubOutcome.Unreachable, (await unconfigured.GetStatusAsync(cancel)).Outcome);
        var (noSecret, handler) = Client(_ => Json(HttpStatusCode.OK, StatusJson), HubSecrets.None);
        Assert.Equal(HubOutcome.Unreachable, (await noSecret.GetStatusAsync(cancel)).Outcome);
        Assert.Null(handler.Last);
    }

    [Fact]
    public async Task Status_cache_keeps_its_windows()
    {
        var cancel = TestContext.Current.CancellationToken;
        var up = true;
        var (client, handler) = Client(_ => up ? Json(HttpStatusCode.OK, StatusJson)
            : throw new HttpRequestException("Connection refused"));
        var time = new StepTime();
        using var service = new HubStatusService(client, Options.Create(new HubOptions()), time);
        Assert.Equal(HubState.Online, (await service.GetAsync(cancel)).State);
        time.Advance(TimeSpan.FromSeconds(14));
        up = false;
        Assert.Equal(HubState.Online, (await service.GetAsync(cancel)).State);
        Assert.Equal(1, handler.Calls);
        time.Advance(TimeSpan.FromSeconds(2));
        Assert.Equal(HubState.Unreachable, (await service.GetAsync(cancel)).State);
        up = true;
        time.Advance(TimeSpan.FromSeconds(4));
        Assert.Equal(HubState.Unreachable, (await service.GetAsync(cancel)).State);
        time.Advance(TimeSpan.FromSeconds(2));
        var back = await service.GetAsync(cancel);
        Assert.Equal(HubState.Online, back.State);
        Assert.Equal(3, handler.Calls);
        Assert.Equal(time.GetUtcNow(), back.CheckedAt);
    }

    [Fact]
    public async Task Maintenance_is_its_own_state()
    {
        var (client, _) = Client(_ => Json(HttpStatusCode.OK, StatusJson.Replace(
            "\"maintenance\": {\"on\": false, \"message\": \"\"}",
            "\"maintenance\": {\"on\": true, \"message\": \"Soon\"}",
            StringComparison.Ordinal)));
        using var service = new HubStatusService(client, Options.Create(new HubOptions()), new StepTime());
        var snapshot = await service.GetAsync(TestContext.Current.CancellationToken);
        Assert.Equal(HubState.Maintenance, snapshot.State);
        Assert.Equal("Soon", snapshot.Status!.Maintenance.Message);
    }

    private static (HubOutcome, int, string?) Outcome<T>(HubResult<T> r) => (r.Outcome, r.Status, r.Error);

    private static HttpResponseMessage Json(HttpStatusCode code, string body) =>
        new(code) { Content = new StringContent(body, Encoding.UTF8, "application/json") };

    private static (HubClient, StubHandler) Client(Func<HttpRequestMessage, HttpResponseMessage> reply,
        HubSecrets? secrets = null)
    {
        var handler = new StubHandler(reply);
        var http = new HttpClient(handler) { BaseAddress = HubConnection.BaseAddress };
        return (new HubClient(http, secrets ?? HubSecrets.Parse("SSX3_INTERNAL_SECRET=" + Secret),
            NullLogger<HubClient>.Instance), handler);
    }

    private sealed class StubHandler(Func<HttpRequestMessage, HttpResponseMessage> reply) : HttpMessageHandler
    {
        public HttpRequestMessage? Last { get; private set; }

        public int Calls { get; private set; }

        protected override Task<HttpResponseMessage> SendAsync(HttpRequestMessage request, CancellationToken cancel)
        {
            Last = request;
            Calls++;
            return Task.FromResult(reply(request));
        }
    }

    private sealed class StepTime : TimeProvider
    {
        private DateTimeOffset now = new(2026, 12, 10, 12, 0, 0, TimeSpan.Zero);

        public override DateTimeOffset GetUtcNow() => now;

        public void Advance(TimeSpan by) => now += by;
    }
}
