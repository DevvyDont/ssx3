using Ssx3Web.Hub;

namespace Ssx3Web;

/// <summary>Round WB1 (WEB.md 3.9, 7): the site's few endpoints that aren't pages.</summary>
internal static class SiteEndpoints
{
    /// <summary>Nothing is indexed until the site goes public (Q-WEB2; WB7 drops it with Caddy's noindex).</summary>
    internal const string Robots = "User-agent: *\nDisallow: /\n";

    /// <summary>
    /// <c>/robots.txt</c>, and <c>/healthz</c> for the box (<c>ssx3-ops web status</c>): the web is up, and what it
    /// sees of the hub. Health answers only a loopback Host, so it is never served through Caddy (whose requests
    /// carry the site's own name; web.caddy also refuses the path).
    /// </summary>
    internal static void MapSiteEndpoints(this IEndpointRouteBuilder app)
    {
        app.MapGet("/robots.txt", () => Results.Text(Robots, "text/plain"));
        app.MapGet("/healthz", async (HubStatusService hub, CancellationToken cancel) =>
            {
                var status = await hub.GetAsync(cancel);
                return Results.Text($"{{\"web\": \"ok\", \"hub\": \"{status.State.ToString().ToLowerInvariant()}\"}}",
                    "application/json");
            })
            .RequireHost("localhost", "127.0.0.1");
    }
}

/// <summary>Round WB1: the site's own log lines.</summary>
internal static partial class SiteLog
{
    [LoggerMessage(Level = LogLevel.Warning,
        Message = "hub: no internal API secret ({Problem}); the site shows the hub as unreachable")]
    internal static partial void NoSecret(ILogger logger, string problem);
}
