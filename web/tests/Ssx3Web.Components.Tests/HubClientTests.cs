using System.Net;
using System.Text;
using Microsoft.Extensions.Logging.Abstractions;
using Microsoft.Extensions.Options;
using Ssx3Web.Hub;
using Xunit;
using static Ssx3Web.Components.Tests.FakeHub;

namespace Ssx3Web.Components.Tests;

/// <summary>
/// Round WB1 (WEB.md 3.5 H2): the hub client's edge cases with a stand-in handler: the secret's rules, replies the
/// site can't read, a hub that doesn't answer, and the status cache's windows. The real hub's replies are the
/// contract tests' (tests/Ssx3Web.Contract.Tests).
/// </summary>
public sealed class HubClientTests
{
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

    [Theory]
    [InlineData(HttpStatusCode.OK, false)]
    [InlineData(HttpStatusCode.NotFound, false)]
    [InlineData(HttpStatusCode.Forbidden, false)]
    [InlineData(HttpStatusCode.TooManyRequests, true)]
    [InlineData(HttpStatusCode.InternalServerError, true)]
    [InlineData(HttpStatusCode.ServiceUnavailable, true)]
    public async Task A_reply_the_hub_didnt_really_give_is_a_fault(HttpStatusCode status, bool fault)
    {
        // Round WB7c: a fault keeps the page out of the output cache; a 4xx is the hub's answer (a 429 aside).
        var faults = new FaultCounter();
        var (client, _) = Client(_ => status == HttpStatusCode.OK
            ? Json(HttpStatusCode.OK, StatusJson)
            : Json(status, """{"error":"x","message":"x"}"""), faults: faults);
        await client.GetStatusAsync(TestContext.Current.CancellationToken);
        Assert.Equal(fault ? 1 : 0, faults.Count);
    }

    [Fact]
    public async Task No_answer_and_an_unreadable_reply_are_faults_and_so_is_an_unreachable_status_from_the_cache()
    {
        var cancel = TestContext.Current.CancellationToken;
        var faults = new FaultCounter();
        var (down, _) = Client(_ => throw new HttpRequestException("refused"), faults: faults);
        Assert.Equal(HubOutcome.Unreachable, (await down.GetStatusAsync(cancel)).Outcome);
        Assert.Equal(1, faults.Count);
        var (garbled, _) = Client(_ => Json(HttpStatusCode.OK, "{"), faults: faults);
        Assert.Equal(HubOutcome.Error, (await garbled.GetStatusAsync(cancel)).Outcome);
        Assert.Equal(2, faults.Count);
        var none = new HubClient(null, HubSecrets.Parse("SSX3_INTERNAL_SECRET=" + Secret),
            NullLogger<HubClient>.Instance, faults);
        Assert.Equal(HubOutcome.Unreachable, (await none.GetStatusAsync(cancel)).Outcome);
        Assert.Equal(3, faults.Count);

        // The status service: the read that finds the hub down, and the next one, served from its cache.
        var statusFaults = new FaultCounter();
        using var status = new HubStatusService(down, Options.Create(new HubOptions { UnreachableCacheSeconds = 60 }),
            TimeProvider.System, statusFaults);
        Assert.Equal(HubState.Unreachable, (await status.GetAsync(cancel)).State);
        Assert.Equal(HubState.Unreachable, (await status.GetAsync(cancel)).State);
        Assert.Equal(2, statusFaults.Count);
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
    public async Task Status_cache_ignores_wall_clock_steps()
    {
        var cancel = TestContext.Current.CancellationToken;
        var (client, handler) = Client(_ => Json(HttpStatusCode.OK, StatusJson));
        var time = new StepTime();
        using var service = new HubStatusService(client, Options.Create(new HubOptions()), time);
        await service.GetAsync(cancel);
        time.StepWall(TimeSpan.FromHours(1));
        await service.GetAsync(cancel);
        Assert.Equal(1, handler.Calls);
        time.StepWall(TimeSpan.FromHours(-2));
        time.Advance(TimeSpan.FromSeconds(16));
        var fresh = await service.GetAsync(cancel);
        Assert.Equal(2, handler.Calls);
        Assert.Equal(time.GetUtcNow(), fresh.CheckedAt);
    }

    [Fact]
    public async Task Maintenance_is_its_own_state()
    {
        var (client, _) = Client(_ => Json(HttpStatusCode.OK, MaintenanceJson("Soon")));
        using var service = new HubStatusService(client, Options.Create(new HubOptions()), new StepTime());
        var snapshot = await service.GetAsync(TestContext.Current.CancellationToken);
        Assert.Equal(HubState.Maintenance, snapshot.State);
        Assert.Equal("Soon", snapshot.Status!.Maintenance.Message);
    }

    private static (HubOutcome, int, string?) Outcome<T>(HubResult<T> r) => (r.Outcome, r.Status, r.Error);
}
