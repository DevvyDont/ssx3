using System.Text.RegularExpressions;
using Ssx3Web.Hub;

namespace Ssx3Web.Components.Site;

/// <summary>One SSX 3 course as the site shows it: the hub's board catalogue grouped by course (its boards in the
/// catalogue's order).</summary>
public sealed record SiteTrack(string Slug, string Title, string Type, int? Peak, string Code, IReadOnlyList<HubBoard> Boards);

/// <summary>
/// Round WB5b (WEB.md 4 "/tracks/{track}", 6.8): the tracks in words and links. A track's address is its slug (the
/// title in lower case, "&amp;" as "and", apostrophes dropped, any other run of non-alphanumerics as one "-"; the
/// same rule as <c>web/tools/track_art.py</c>), its illustration <c>art/tracks/{slug}.svg</c> when one is drawn.
/// Only SSX 3's own courses have pages; Track Packs' tracks (A7) are keyed by content hash and get theirs later.
/// </summary>
public static partial class TrackText
{
    /// <summary>The courses with their own illustration (web/tools/track_art.py's list; a test keeps the two in
    /// step with art/tracks/).</summary>
    public static readonly IReadOnlySet<string> Drawn = new HashSet<string>(StringComparer.Ordinal)
    {
        "snow-jam", "metro-city", "ruthless-ridge", "intimidator", "gravitude", "r-and-b", "style-mile", "kick-doubt",
        "crows-nest", "launch-time", "much-2-much", "the-junction", "schizophrenia", "perpendiculous", "happiness",
        "ruthless", "the-throne", "peak-1", "peak-2", "all-peak",
    };

    /// <summary>A title's slug: "Crow's Nest" is "crows-nest", "R&amp;B" is "r-and-b".</summary>
    public static string Slug(string title)
    {
        var s = title.ToLowerInvariant().Replace("&", " and ", StringComparison.Ordinal)
            .Replace("'", "", StringComparison.Ordinal);
        return NonAlphanumeric().Replace(s, "-").Trim('-');
    }

    /// <summary>A slug the site accepts in an address.</summary>
    public static bool IsSlug(string slug) => SlugShape().IsMatch(slug);

    /// <summary>A track's page: <c>tracks/{slug}</c>.</summary>
    public static string Page(string slug) => "tracks/" + slug;

    /// <summary>A race's track page, or null when the race wasn't on one of SSX 3's own courses.</summary>
    public static string? Page(HubTrack track) => track.Pack == -1 && track.Title.Length > 0 ? Page(Slug(track.Title)) : null;

    /// <summary>The illustration's path under wwwroot: the track's own, or the generic one.</summary>
    public static string Art(string slug) => Drawn.Contains(slug) ? $"art/tracks/{slug}.svg" : "art/tracks/generic.svg";

    /// <summary>A track type for people ("Big Air").</summary>
    public static string TypeName(string type) =>
        BoardText.Types.FirstOrDefault(t => t.Id == type).Name ?? type;

    /// <summary>"Peak 2", or "" for none.</summary>
    public static string PeakName(int? peak) => peak is { } p ? $"Peak {p}" : "";

    /// <summary>A track's peak for people: "" for a Marathon, whose title already names its stretch ("Peak 1", "All
    /// Peak").</summary>
    public static string PeakName(SiteTrack track) => track.Type == "marathon" ? "" : PeakName(track.Peak);

    /// <summary>SSX 3's courses from the board catalogue, in its order: one per (type, title), with its boards.</summary>
    public static IReadOnlyList<SiteTrack> Tracks(IReadOnlyList<HubBoard> boards) =>
        boards.Where(b => b.Game == "ssx3" && b.Pack == -1 && b.Title.Length > 0)
            .GroupBy(b => (b.Type, b.Title))
            .Select(g => new SiteTrack(Slug(g.Key.Title), g.Key.Title, g.Key.Type, g.First().Peak, g.First().Code,
                g.ToList()))
            .ToList();

    [GeneratedRegex("[^a-z0-9]+")]
    private static partial Regex NonAlphanumeric();

    [GeneratedRegex("^[a-z0-9-]{1,40}$")]
    private static partial Regex SlugShape();
}
