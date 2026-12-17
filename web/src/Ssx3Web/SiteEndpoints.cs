using Ssx3Web.Components.Site;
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
    /// the second ladder; round LM: it is <c>/ranked/freestyle</c>, and <c>/ranked/trick</c> (0.9.0's) a 301 too.
    /// Round WT: the track pages' addresses, 301s to the leaderboards (<see cref="TrackText.OldAddress"/>). Round WE:
    /// an event's page is <c>/events/{run_key}</c>, and the admin's <c>/admin/events</c>; the old <c>/races/...</c> and
    /// <c>/admin/races...</c> addresses 301 to them (their query kept).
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
        // Round UR (RANKED.md 19.1): v2's Showoff ladder is the second ladder (Jam and Showoff); round LM (RANKED.md
        // 21): its name is Freestyle, so 0.9.0's /ranked/trick moves too: old links land in one hop.
        foreach (var old in new[] { "/ranked/showoff", "/ranked/trick" })
        {
            app.MapGet(old, (HttpContext context) => Results.Redirect(
                context.Request.PathBase + "/ranked/freestyle" + context.Request.QueryString, permanent: true));
        }
        // Round WT (WEB.md 6.18): the track pages are gone (the leaderboards show every course); their addresses lead
        // to the course's tile there for good. No sign-in and no hub call: the answer depends on the address only.
        app.MapGet("/tracks", (HttpContext context) => Moved(context, "leaderboards"));
        app.MapGet("/tracks/{track}", (HttpContext context, string track) =>
            Moved(context, TrackText.OldAddress(null, track)));
        app.MapGet("/tracks/{pack}/{track}", (HttpContext context, string pack, string track) =>
            Moved(context, TrackText.OldAddress(pack, track)));
        // Round WE (WEB.md 6.19): "event" is the word for a match of any kind (a race is only the Race mode), so an
        // event's page moved to /events/; old links (shared results, bookmarks) land there in one hop, signed in or
        // not (the event page asks for sign-in itself on the private site).
        app.MapGet("/races/{runKey}", (HttpContext context, string runKey) =>
            Moved(context, RaceResult.Page(runKey) + context.Request.QueryString));
        app.MapGet("/admin/races", (HttpContext context) => Moved(context, "admin/events" + context.Request.QueryString));
        app.MapGet("/admin/races/{runKey}", (HttpContext context, string runKey) =>
            Moved(context, "admin/events/" + Uri.EscapeDataString(runKey) + context.Request.QueryString));
    }

    /// <summary>A 301 to the site's own <paramref name="path"/> (relative to its base).</summary>
    private static IResult Moved(HttpContext context, string path) =>
        Results.Redirect(context.Request.PathBase + "/" + path, permanent: true);
}

/// <summary>Round WB1: the site's own log lines.</summary>
internal static partial class SiteLog
{
    [LoggerMessage(Level = LogLevel.Warning,
        Message = "hub: no internal API secret ({Problem}); the site shows the hub as unreachable")]
    internal static partial void NoSecret(ILogger logger, string problem);
}
