using Ssx3Web.Hub;

namespace Ssx3Web;

/// <summary>Round WB1 (WEB.md 3.9, 7): the site's few endpoints that aren't pages.</summary>
internal static class SiteEndpoints
{
    /// <summary>Nothing is indexed until the site goes public (Q-WEB2; WB7 drops it with Caddy's noindex).</summary>
    internal const string Robots = "User-agent: *\nDisallow: /\n";

    /// <summary>Round WB7b: once the site is public and indexed, everything but the signed-in and admin paths. Round
    /// WR: /get's page is public (its download, link and update paths under /get/ are not); /redeem is a sign-in's.
    /// </summary>
    internal const string RobotsIndexed = "User-agent: *\nDisallow: /admin\nDisallow: /account\nDisallow: /get/\n"
        + "Disallow: /redeem\nDisallow: /signin\nDisallow: /_blazor\n";

    /// <summary>
    /// <c>/robots.txt</c>, and <c>/healthz</c> for the box (<c>ssx3-ops web status</c>): the web is up, and what it
    /// sees of the hub. Health answers only a loopback Host, so it is never served through Caddy (whose requests
    /// carry the site's own name; web.caddy also refuses the path). Round UR: <c>/ranked/showoff</c>, a 301 to
    /// <c>/ranked/trick</c>.
    /// </summary>
    internal static void MapSiteEndpoints(this IEndpointRouteBuilder app)
    {
        app.MapGet("/robots.txt", (SiteMode mode) => Results.Text(mode.Indexed ? RobotsIndexed : Robots, "text/plain"));
        app.MapGet("/healthz", async (HubStatusService hub, CancellationToken cancel) =>
            {
                var status = await hub.GetAsync(cancel);
                return Results.Text($"{{\"web\": \"ok\", \"hub\": \"{status.State.ToString().ToLowerInvariant()}\"}}",
                    "application/json");
            })
            .RequireHost("localhost", "127.0.0.1");
        // Round UR (RANKED.md 19.1): v2's Showoff ladder is the Trick ladder (Jam and Showoff): old links move.
        app.MapGet("/ranked/showoff", (HttpContext context) => Results.Redirect(
            context.Request.PathBase + "/ranked/trick" + context.Request.QueryString, permanent: true));
    }
}

/// <summary>Round WB1: the site's own log lines.</summary>
internal static partial class SiteLog
{
    [LoggerMessage(Level = LogLevel.Warning,
        Message = "hub: no internal API secret ({Problem}); the site shows the hub as unreachable")]
    internal static partial void NoSecret(ILogger logger, string problem);
}
