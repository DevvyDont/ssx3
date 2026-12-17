using System.Text.RegularExpressions;
using Ssx3Web.Hub;

namespace Ssx3Web.Components.Site;

/// <summary>One course as the site shows it: the hub's board catalogue grouped by game and course. <see cref="Types"/>
/// are its boards' types (<see cref="BoardText.TypeOf"/>: an SSX 3 course has one; a Track Packs course a Race and a
/// Slopestyle), <see cref="Boards"/> its current boards in the catalogue's order (round TO: a changed pack track gets
/// new boards; a board's page links the earlier ones, <see cref="BoardView.Earlier"/>).</summary>
public sealed record SiteTrack(string Game, string Slug, string Title, IReadOnlyList<string> Types, int? Peak,
    string Code, IReadOnlyList<HubBoard> Boards)
{
    /// <summary>Its first board's type: the one SSX 3's index groups it by.</summary>
    public string Type => Types[0];

    /// <summary>One of SSX 3's own courses (else a Track Packs course).</summary>
    public bool Own => Game == TrackText.Ssx3;
}

/// <summary>
/// Round WB5b (WEB.md 6.8): the tracks in words. A track's slug is its title in lower case, "&amp;" as "and",
/// apostrophes dropped, any other run of non-alphanumerics as one "-" (the same rule as <c>web/tools/track_art.py</c>):
/// it keys its tile on the leaderboards, its picture, and its illustration <c>art/tracks/{slug}.svg</c> when one is
/// drawn. Round WT (WEB.md 6.18): the track pages (<c>/tracks</c>, <c>/tracks/{track}</c>, a pack's
/// <c>/tracks/{game}/{track}</c>) are gone; their addresses lead to the course's tile (<see cref="OldAddress"/>).
/// </summary>
public static partial class TrackText
{
    /// <summary>SSX 3's game key.</summary>
    public const string Ssx3 = "ssx3";

    /// <summary>The Track Packs games' segments in the old track pages' addresses, by game key.</summary>
    private static readonly IReadOnlyDictionary<string, string> Segments = new Dictionary<string, string>(StringComparer.Ordinal)
    {
        ["tricky"] = "tricky", ["ssx"] = "ssx-2000", ["custom"] = "custom",
    };

    /// <summary>The courses with their own illustration (web/tools/track_art.py's list; a test keeps the two in
    /// step with art/tracks/): every one of SSX 3's courses, and only theirs.</summary>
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

    /// <summary>A slug the site accepts in an old track page's address.</summary>
    public static bool IsSlug(string slug) => SlugShape().IsMatch(slug);

    /// <summary>A game whose courses the leaderboards list: SSX 3 and the Track Packs games the site knows.</summary>
    public static bool IsKnownGame(string game) => game == Ssx3 || Segments.ContainsKey(game);

    /// <summary>The game key of an old pack address's segment ("ssx-2000" is "ssx"), or null for none.</summary>
    public static string? GameOfSegment(string segment) =>
        Segments.FirstOrDefault(s => s.Value == segment).Key;

    /// <summary>Round WT: where an old track page's address leads now (a 301, SiteEndpoints): the course's tile on
    /// the leaderboards (<c>leaderboards#tile-ssx3-snow-jam</c>; a pack's <paramref name="pack"/> segment,
    /// <c>leaderboards?game=tricky#tile-tricky-garibaldi</c>), else the leaderboards: a slug that isn't one, an SSX 3
    /// slug that isn't one of its courses, a segment that isn't a game. Static: no hub call, so it costs nothing to
    /// keep (a pack slug that names no course lands on its game's view).</summary>
    public static string OldAddress(string? pack, string track)
    {
        var game = pack is null ? Ssx3 : GameOfSegment(pack);
        return game is null || !IsSlug(track) || (game == Ssx3 && !Drawn.Contains(track))
            ? "leaderboards" : BoardIndex.Tile(game, track);
    }

    /// <summary>A track's game: the hub's, else SSX 3 for SSX 3's own (pack -1), else none.</summary>
    public static string? Game(string? game, int pack) => game ?? (pack == -1 ? Ssx3 : null);

    /// <summary>A race's track for people: its title, with its game after a pack's ("Snowdream (SSX Tricky)").</summary>
    public static string Name(HubTrack track) => Name(track.Title, Game(track.Game, track.Pack));

    /// <summary>A live race's track for people, as <see cref="Name(HubTrack)"/>.</summary>
    public static string Name(HubLiveTrack track) => Name(track.Title, Game(track.Game, track.Pack));

    private static string Name(string title, string? game) =>
        game is null or Ssx3 ? title : $"{title} ({BoardText.GameName(game)})";

    /// <summary>The illustration's path under wwwroot: an SSX 3 course's own, or the generic one.</summary>
    public static string Art(string slug) => Drawn.Contains(slug) ? $"art/tracks/{slug}.svg" : "art/tracks/generic.svg";

    /// <summary>A track's illustration: Track Packs courses get the generic one until theirs are drawn.</summary>
    public static string Art(SiteTrack track) => track.Own ? Art(track.Slug) : "art/tracks/generic.svg";

    /// <summary>A track type for people ("Big Air").</summary>
    public static string TypeName(string type) =>
        BoardText.Types.FirstOrDefault(t => t.Id == type).Name ?? type;

    /// <summary>"Peak 2", or "" for none.</summary>
    public static string PeakName(int? peak) => peak is { } p ? $"Peak {p}" : "";

    /// <summary>A track's peak for people: "" for a Marathon, whose title already names its stretch ("Peak 1", "All
    /// Peak").</summary>
    public static string PeakName(SiteTrack track) => track.Type == "marathon" ? "" : PeakName(track.Peak);

    /// <summary>The courses from the board catalogue, in its order: one per (game, title) with a current board, of
    /// a game the site knows, with its current boards. An SSX 3 title is one course (of one type); a pack's title is
    /// unique within its game (round TO), and stays when the track changes.</summary>
    public static IReadOnlyList<SiteTrack> Tracks(IReadOnlyList<HubBoard> boards) =>
        boards.Where(b => b.Title.Length > 0 && IsKnownGame(b.Game) && (b.Game != Ssx3 || b.Pack == -1))
            .GroupBy(b => (b.Game, b.Title))
            .Where(g => g.Any(b => b.IsCurrent))
            .Select(g =>
            {
                var now = g.Where(b => b.IsCurrent).ToList();
                return new SiteTrack(g.Key.Game, Slug(g.Key.Title), g.Key.Title,
                    [.. now.Select(BoardText.TypeOf).Distinct(StringComparer.Ordinal)], now[0].Peak, now[0].Code, now);
            })
            .ToList();

    /// <summary>The games in the catalogue's order (SSX 3 first, then the Track Packs menu's: SSX (2000), SSX
    /// Tricky).</summary>
    public static IReadOnlyList<string> Games(IEnumerable<HubBoard> boards) =>
        [.. boards.Select(b => b.Game).Distinct(StringComparer.Ordinal)];

    [GeneratedRegex("[^a-z0-9]+")]
    private static partial Regex NonAlphanumeric();

    [GeneratedRegex("^[a-z0-9-]{1,40}$")]
    private static partial Regex SlugShape();
}
