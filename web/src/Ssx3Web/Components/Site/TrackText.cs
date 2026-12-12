using System.Text.RegularExpressions;
using Ssx3Web.Hub;

namespace Ssx3Web.Components.Site;

/// <summary>One course as the site shows it: the hub's board catalogue grouped by game and course. <see cref="Types"/>
/// are its boards' types (<see cref="BoardText.TypeOf"/>: an SSX 3 course has one; a Track Packs course a Race and a
/// Slopestyle),
/// <see cref="Boards"/> its current boards in the catalogue's order, <see cref="Earlier"/> the boards of a pack
/// track's earlier versions (round TO: a changed track gets new boards).</summary>
public sealed record SiteTrack(string Game, string Slug, string Title, IReadOnlyList<string> Types, int? Peak,
    string Code, IReadOnlyList<HubBoard> Boards, IReadOnlyList<HubBoard> Earlier)
{
    /// <summary>Its first board's type: the one SSX 3's index groups it by.</summary>
    public string Type => Types[0];

    /// <summary>One of SSX 3's own courses (else a Track Packs course).</summary>
    public bool Own => Game == TrackText.Ssx3;
}

/// <summary>
/// Round WB5b (WEB.md 4 "/tracks/{track}", 6.8): the tracks in words and links. A track's address is its slug (the
/// title in lower case, "&amp;" as "and", apostrophes dropped, any other run of non-alphanumerics as one "-"; the
/// same rule as <c>web/tools/track_art.py</c>), its illustration <c>art/tracks/{slug}.svg</c> when one is drawn.
/// Round WB8 (Track Packs online, the game session's round TO): a pack course's address carries its game
/// (<c>tracks/tricky/garibaldi</c>, <c>tracks/ssx-2000/elysium-alps</c>), since the same names are in both games.
/// </summary>
public static partial class TrackText
{
    /// <summary>SSX 3's game key.</summary>
    public const string Ssx3 = "ssx3";

    /// <summary>The Track Packs games' address segments, by game key.</summary>
    private static readonly IReadOnlyDictionary<string, string> Segments = new Dictionary<string, string>(StringComparer.Ordinal)
    {
        ["tricky"] = "tricky", ["ssx"] = "ssx-2000", ["custom"] = "custom",
    };

    /// <summary>The courses with their own illustration (web/tools/track_art.py's list; a test keeps the two in
    /// step with art/tracks/). SSX 3's only.</summary>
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

    /// <summary>A game whose courses have pages: SSX 3 and the Track Packs games the site knows.</summary>
    public static bool HasPages(string game) => game == Ssx3 || Segments.ContainsKey(game);

    /// <summary>The game key of a pack address's segment ("ssx-2000" is "ssx"), or null for none.</summary>
    public static string? GameOfSegment(string segment) =>
        Segments.FirstOrDefault(s => s.Value == segment).Key;

    /// <summary>A track's page: <c>tracks/{slug}</c> for SSX 3's, <c>tracks/{game}/{slug}</c> for a pack's; null for
    /// a game the site has no addresses for.</summary>
    public static string? Page(string game, string slug) =>
        game == Ssx3 ? "tracks/" + slug : Segments.TryGetValue(game, out var segment) ? $"tracks/{segment}/{slug}" : null;

    /// <summary>A track's page (it has one).</summary>
    public static string Page(SiteTrack track) => Page(track.Game, track.Slug)!;

    /// <summary>A race's track page, or null when it has none (no title, or a game the site doesn't know). An older
    /// hub sends no game: it has only SSX 3's courses online.</summary>
    public static string? Page(HubTrack track) =>
        track.Title.Length > 0 && Game(track.Game, track.Pack) is { } game ? Page(game, Slug(track.Title)) : null;

    /// <summary>A board's track page, or null.</summary>
    public static string? Page(HubBoard board) =>
        board.Title.Length > 0 ? Page(board.Game, Slug(board.Title)) : null;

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

    /// <summary>A track's types for people: "Race", "Race · Slopestyle".</summary>
    public static string TypeNames(SiteTrack track) => string.Join(" · ", track.Types.Select(TypeName));

    /// <summary>"Peak 2", or "" for none.</summary>
    public static string PeakName(int? peak) => peak is { } p ? $"Peak {p}" : "";

    /// <summary>A track's peak for people: "" for a Marathon, whose title already names its stretch ("Peak 1", "All
    /// Peak").</summary>
    public static string PeakName(SiteTrack track) => track.Type == "marathon" ? "" : PeakName(track.Peak);

    /// <summary>The courses from the board catalogue, in its order: one per (game, title) with a current board and
    /// an address, with its boards. An SSX 3 title is one course (of one type); a pack's title is unique within its
    /// game (round TO), and stays when the track changes.</summary>
    public static IReadOnlyList<SiteTrack> Tracks(IReadOnlyList<HubBoard> boards) =>
        boards.Where(b => b.Title.Length > 0 && HasPages(b.Game) && (b.Game != Ssx3 || b.Pack == -1))
            .GroupBy(b => (b.Game, b.Title))
            .Where(g => g.Any(b => b.IsCurrent))
            .Select(g =>
            {
                var now = g.Where(b => b.IsCurrent).ToList();
                return new SiteTrack(g.Key.Game, Slug(g.Key.Title), g.Key.Title,
                    [.. now.Select(BoardText.TypeOf).Distinct(StringComparer.Ordinal)], now[0].Peak, now[0].Code, now,
                    [.. g.Where(b => !b.IsCurrent)]);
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
