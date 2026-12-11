using System.Net;
using System.Text;
using Microsoft.Extensions.Logging.Abstractions;
using Ssx3Web.Hub;

namespace Ssx3Web.Components.Tests;

/// <summary>Round WB1: a stand-in hub for the client's and the pages' tests: a handler that answers, a status reply,
/// and a clock that moves only when told.</summary>
internal static class FakeHub
{
    internal const string Secret = "0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef";

    internal const string StatusJson = """
        {"status": {"message": "SSX 3 alpha", "region": "EU", "ping_ms": 0, "maintenance": false, "min_build": "",
         "online": {"riders": 2, "races": 1, "searching": 0}}, "internal_writes": false, "alpha": true,
         "builds": [{"id": "0.6.0-alpha+abc", "label": "ALPHA 0.6.0"}], "builds_any": false, "data": ["x"],
         "maintenance": {"on": false, "message": ""}, "max_races": 4, "races_live": 1, "accounts": 9,
         "signed_in": 2, "lobbies": 1, "searching": 0, "invites_unused": 3, "records": {"on": true, "epoch": "alpha"},
         "crash_reports": true, "started_at": "2026-12-10T15:00:00Z", "uptime_s": 60, "a_new_field": 1}
        """;

    internal static HttpResponseMessage Json(HttpStatusCode code, string body) =>
        new(code) { Content = new StringContent(body, Encoding.UTF8, "application/json") };

    internal static (HubClient, StubHandler) Client(Func<HttpRequestMessage, HttpResponseMessage> reply,
        HubSecrets? secrets = null, IHubFaultSink? faults = null)
    {
        var handler = new StubHandler(reply);
        var http = new HttpClient(handler) { BaseAddress = HubConnection.BaseAddress };
        return (new HubClient(http, secrets ?? HubSecrets.Parse("SSX3_INTERNAL_SECRET=" + Secret),
            NullLogger<HubClient>.Instance, faults), handler);
    }

    /// <summary>Round WB7c: counts the hub faults it hears of.</summary>
    internal sealed class FaultCounter : IHubFaultSink
    {
        public int Count { get; private set; }

        public void Faulted() => Count++;
    }

    internal sealed class StubHandler(Func<HttpRequestMessage, HttpResponseMessage> reply) : HttpMessageHandler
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

    /// <summary>A clock the tests step: <see cref="Advance"/> moves both clocks, <see cref="StepWall"/> only the
    /// wall clock (as an NTP step or a WSL clock jump does).</summary>
    internal sealed class StepTime : TimeProvider
    {
        private DateTimeOffset now = new(2026, 12, 10, 12, 0, 0, TimeSpan.Zero);
        private long ticks = 1_000_000;

        public override DateTimeOffset GetUtcNow() => now;

        public override long TimestampFrequency => TimeSpan.TicksPerSecond;

        public override long GetTimestamp() => ticks;

        public void Advance(TimeSpan by)
        {
            now += by;
            ticks += by.Ticks;
        }

        public void StepWall(TimeSpan by) => now += by;
    }

    /// <summary>An account reply for 1001 Zephyr with three devices, the first saved before round LB2 (no start, as
    /// the live hub has them): a read's [AccountReply], or with <paramref name="write"/> a write's [AccountChanged].
    /// </summary>
    internal static string AccountJson(bool write = false) => (write ? "{\"changed\": true, " : "{") + """
        "account": {"id": 1001, "name": "Zephyr", "name_set": true, "provider": "discord",
          "created_at": "2026-12-01T10:00:00Z", "invite": "fixture", "banned": false, "ban_reason": "",
          "lobby": null, "racing": false, "signed_in": false, "build": "", "build_label": "",
          "name_changed_at": null, "name_cooldown_until": null,
          "families": [
            {"id": "fx1001old", "device": "Windows", "created_at": null,
             "last_used_at": "2026-11-30T09:00:00Z", "expires_at": "2036-01-01T00:00:00Z"},
            {"id": "fx1001a", "device": "Discord", "created_at": "2026-12-01T10:00:00Z",
             "last_used_at": "2026-12-02T10:00:00Z", "expires_at": "2036-01-01T00:00:00Z"},
            {"id": "fx1001b", "device": "Steam Deck", "created_at": "2026-12-01T10:01:00Z",
             "last_used_at": "2026-12-03T10:00:00Z", "expires_at": "2036-01-01T00:00:00Z"}]}}
        """;

    /// <summary>The status reply with maintenance on and its message.</summary>
    internal static string MaintenanceJson(string message) => StatusJson.Replace(
        "\"maintenance\": {\"on\": false, \"message\": \"\"}",
        "\"maintenance\": {\"on\": true, \"message\": \"" + message + "\"}",
        StringComparison.Ordinal);
}
