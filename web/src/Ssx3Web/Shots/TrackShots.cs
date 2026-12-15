using System.Text.RegularExpressions;
using Ssx3Web.Account;

namespace Ssx3Web.Shots;

/// <summary>
/// Round WLB: one set of track pictures, as <c>ssx3-ops web shots-add</c> made it: its id, which is in every
/// picture's address (a new set gets new addresses, so a picture may be cached for a year), and the pictures it holds
/// at every width (<see cref="TrackShots.Widths"/>), each keyed by its game and track slug
/// (<see cref="TrackShots.Key"/>).
/// </summary>
public sealed record ShotSet(string Id, IReadOnlySet<string> Keys)
{
    /// <summary>The set has the track's picture.</summary>
    public bool Has(string game, string slug) => Keys.Contains(TrackShots.Key(game, slug));

    /// <summary>The track's picture <paramref name="width"/> wide: <c>shots/{set}/{game}-{slug}-{width}.webp</c>.
    /// </summary>
    public string Url(string game, string slug, int width) =>
        $"shots/{Id}/{TrackShots.Key(game, slug)}-{width}.webp";

    /// <summary>Every width of the track's picture, for an <c>img</c>'s <c>srcset</c>.</summary>
    public string SrcSet(string game, string slug) =>
        string.Join(", ", TrackShots.Widths.Select(w => $"{Url(game, slug, w)} {w}w"));
}

/// <summary>
/// Round WLB (CLAUDE.md hard rule 1's 2026-12-14 exception; WEB.md 6.2, 6.9): the in-game track pictures the box
/// serves, raw shots we took ourselves, never in git or the client download. <c>Site:ShotsPath</c> is the box's
/// <c>/srv/ssx3/web/shots</c>, mounted read-only (none: no pictures, the site's SVG art everywhere). Only
/// <c>ssx3-ops web shots-add</c> fills it, after checking every file: each set in a folder of its own
/// (<c>YYYYmmdd-HHMMSS-</c> and 8 hex of its checksums), <c>current</c> a link to the one in use. A set holds WebP
/// pictures named <c>{game}-{slug}-{width}.webp</c> (the hub's game key, the site's track slug, 480 / 960 / 1280
/// wide, 16:9). The set in use is read again every 30 s, so shots-add needs no restart; the pages say whether a
/// track has a picture (the server decides: never a broken image), and <c>/shots/{set}/{file}</c> serves any kept
/// set's, so a page cached before a switch still finds its pictures.
/// </summary>
public sealed partial class TrackShots(IConfiguration configuration, TimeProvider clock, ILogger<TrackShots> log)
{
    /// <summary>The widths of every picture, in pixels (16:9: 270, 540 and 720 high).</summary>
    public static readonly IReadOnlyList<int> Widths = [480, 960, 1280];

    private static readonly TimeSpan Refresh = TimeSpan.FromSeconds(30);
    private readonly Lock gate = new();
    private (DateTimeOffset At, ShotSet? Set)? cached;

    /// <summary>A picture's key: the hub's game key and the site's track slug (<c>ssx3-snow-jam</c>,
    /// <c>tricky-garibaldi</c>, <c>ssx-elysium-alps</c>).</summary>
    public static string Key(string game, string slug) => game + "-" + slug;

    /// <summary>The set in use, or null (no folder, no set yet, or it can't be read).</summary>
    public ShotSet? Current()
    {
        if (configuration["Site:ShotsPath"] is not { Length: > 0 } root)
        {
            return null;
        }
        var now = clock.GetUtcNow();
        lock (gate)
        {
            if (cached is { } c && now - c.At < Refresh && now >= c.At)
            {
                return c.Set;
            }
        }
        var set = Read(root);
        lock (gate)
        {
            cached = (now, set);
        }
        return set;
    }

    /// <summary>The file behind <c>/shots/{set}/{file}</c>: a picture of a kept set, or null (a name of any other
    /// shape never reaches the disk).</summary>
    public string? File(string set, string file)
    {
        if (configuration["Site:ShotsPath"] is not { Length: > 0 } root || !SetShape().IsMatch(set)
            || !FileShape().IsMatch(file))
        {
            return null;
        }
        var path = Path.Combine(Path.GetFullPath(root), set, file);
        return System.IO.File.Exists(path) ? path : null;
    }

    private ShotSet? Read(string root)
    {
        try
        {
            var current = new DirectoryInfo(Path.Combine(root, "current"));
            if (!current.Exists || current.ResolveLinkTarget(returnFinalTarget: true) is not DirectoryInfo target
                || !SetShape().IsMatch(target.Name)
                || !string.Equals(target.Parent?.FullName, Path.GetFullPath(root).TrimEnd('/'),
                    StringComparison.Ordinal))
            {
                return null;
            }
            var widths = new Dictionary<string, int>(StringComparer.Ordinal);
            foreach (var file in target.EnumerateFiles("*.webp"))
            {
                if (FileShape().Match(file.Name) is { Success: true } match)
                {
                    var key = match.Groups["key"].Value;
                    widths[key] = widths.GetValueOrDefault(key) + 1;
                }
            }
            return new ShotSet(target.Name,
                widths.Where(w => w.Value == Widths.Count).Select(w => w.Key).ToHashSet(StringComparer.Ordinal));
        }
        catch (Exception e) when (e is IOException or UnauthorizedAccessException)
        {
            log.LogWarning("shots: the folder couldn't be read ({Error})", e.GetType().Name);
            return null;
        }
    }

    [GeneratedRegex("^[0-9]{8}-[0-9]{6}-[0-9a-f]{8}$")]
    private static partial Regex SetShape();

    [GeneratedRegex(@"^(?<key>(?:ssx3|tricky|ssx)-[a-z0-9](?:[a-z0-9-]{0,38}[a-z0-9])?)-(?:480|960|1280)\.webp$")]
    private static partial Regex FileShape();
}

/// <summary>Round WLB: <c>/shots/{set}/{file}</c>, the track pictures.</summary>
public static class TrackShotEndpoints
{
    /// <summary>Maps the pictures: a kept set's file with a year's caching (its address never changes), for whoever
    /// may see the boards (signed in until the site is public). Not rate-limited: they are a page's images.</summary>
    public static IEndpointRouteBuilder MapTrackShots(this IEndpointRouteBuilder app)
    {
        app.MapGet("/shots/{set}/{file}", (string set, string file, TrackShots shots, HttpContext context) =>
        {
            if (shots.File(set, file) is not { } path)
            {
                return Results.NotFound();
            }
            context.Response.Headers.CacheControl = "public, max-age=31536000, immutable";
            return Results.File(path, "image/webp");
        }).RequireAuthorization(SiteAuth.ViewerPolicy);
        return app;
    }
}
