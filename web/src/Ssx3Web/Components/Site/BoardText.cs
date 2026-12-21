using System.Globalization;
using Ssx3Web.Components.Hub;
using Ssx3Web.Hub;

namespace Ssx3Web.Components.Site;

/// <summary>
/// Round WB5a (WEB.md 4 "/leaderboards", 5 "Leaderboards", LEADERBOARDS.md 9): the boards in words and links: a
/// value as a time (<c>m:ss.cc</c>) or points, the "1v1" tag of a Showoff's run, the games and track types the index
/// filters by, and the links that keep the epoch.
/// </summary>
public static class BoardText
{
    /// <summary>The games' names (Track Packs, A7, add the last three). The index lists them in the catalogue's
    /// order (round TO: SSX 3, then the game's Track Packs menu).</summary>
    public static readonly IReadOnlyList<(string Id, string Name)> Games =
        [("ssx3", "SSX 3"), ("ssx", "SSX (2000)"), ("tricky", "SSX Tricky"), ("custom", "Custom")];

    /// <summary>A board's type for the index's Event filter: the hub's track type, or a Track Packs board's event
    /// (round TO: its type is "", its event race or slopestyle).</summary>
    public static string TypeOf(HubBoard board) => board.Type.Length > 0 ? board.Type : board.Event;

    /// <summary>A game's name ("SSX Tricky"), or its key for one the site doesn't know.</summary>
    public static string GameName(string game) => Games.FirstOrDefault(g => g.Id == game).Name ?? game;

    /// <summary>The hub's track types, in its order (HUB.md 37).</summary>
    public static readonly IReadOnlyList<(string Id, string Name)> Types =
    [
        ("race", "Race"), ("slopestyle", "Slopestyle"), ("bigair", "Big Air"), ("superpipe", "Super Pipe"),
        ("backcountry", "Backcountry"), ("marathon", "Marathon"),
    ];

    /// <summary>
    /// Round WT (the user, 2026-12-17: the game's two main modes are Race and Freestyle): a board's event beside its
    /// course. A backcountry or marathon course's trick board is "Freestyle" (the hub's EVENT_NAMES, which the game's
    /// titles use, call it by the course's type: "Backcountry", "Marathon"); any other board's, the hub's name.
    /// </summary>
    public static string EventName(HubBoard board) => EventName(board.Event, board.EventName);

    /// <summary>An event's name beside its course, as <see cref="EventName(HubBoard)"/>: "Freestyle" for bcjam and
    /// peakjam, else <paramref name="name"/>.</summary>
    public static string EventName(string eventKind, string name) =>
        eventKind is "bcjam" or "peakjam" ? "Freestyle" : name;

    /// <summary>Round WT: a board's mode where a course's boards stand side by side (a tile's two captions, the board
    /// page's switch, its earlier versions): "Race" for the timed board, "Freestyle" for the scored one.</summary>
    public static string Mode(HubBoard board) => board.Kind == "time_ms" ? "Race" : "Freestyle";

    /// <summary>Round WT: a board's name from the hub ("Happiness - Backcountry") with a backcountry trick board's
    /// event as <see cref="EventName(HubBoard)"/> says it ("Happiness - Freestyle"); the others as they are (a
    /// marathon's are "Peak 1 Race" and "Peak 1 Jam").</summary>
    public static string Name(string board, string name) =>
        board.StartsWith("bcjam-", StringComparison.Ordinal) && name.EndsWith(" - Backcountry", StringComparison.Ordinal)
            ? name[..^"Backcountry".Length] + "Freestyle"
            : name;

    /// <summary>A board's value: a time from ms, or points.</summary>
    public static string Value(string kind, long value) =>
        kind == "time_ms" ? HubFormat.Time(value) : HubFormat.Score(value);

    /// <summary>The tag after a run's name: round K8, "Career" for a run of an online career's event, "Co-op" for
    /// a co-op career's (<paramref name="career"/> solo, coop: only a hub with online Conquer the Mountain on sends
    /// it); "1v1" for a Showoff's run (round LE); else none.</summary>
    public static string? Tag(string? format, string? career = null) => career switch
    {
        "solo" => "Career",
        "coop" => "Co-op",
        _ => format == "showoff" ? "1v1" : null,
    };

    /// <summary>How a board is ordered, for people.</summary>
    public static string Order(HubBoard board) => board.Better == "lower" ? "fastest first" : "most points first";

    /// <summary>"1 rider", "12 riders".</summary>
    public static string Riders(int count) =>
        count == 1 ? "1 rider" : count.ToString(CultureInfo.InvariantCulture) + " riders";

    /// <summary>A board's page: <c>leaderboards/{id}</c>, with the epoch when it isn't the current one and the page
    /// when it isn't the first.</summary>
    public static string Page(string board, string? epoch = null, int page = 1)
    {
        var query = new List<string>();
        if (!string.IsNullOrEmpty(epoch))
        {
            query.Add("epoch=" + Uri.EscapeDataString(epoch));
        }
        if (page > 1)
        {
            query.Add("page=" + page.ToString(CultureInfo.InvariantCulture));
        }
        return "leaderboards/" + Uri.EscapeDataString(board) + (query.Count > 0 ? "?" + string.Join('&', query) : "");
    }

    /// <summary>Round WRP: a board's page as <see cref="Page(string, string?, int)"/>, carrying the index's filters it
    /// was opened from (<see cref="BoardFrom"/>), so the page's way back keeps them: <c>&amp;game=</c> only when it
    /// isn't the board's own game, then <c>&amp;peak=</c> and <c>&amp;type=</c>.</summary>
    public static string Page(HubBoard board, string? epoch, BoardFrom? from, int page = 1)
    {
        var link = Page(board.Id, epoch, page);
        if (from is null)
        {
            return link;
        }
        var query = new List<string>();
        if (from.Game is { } game && game != board.Game)
        {
            query.Add("game=" + Uri.EscapeDataString(game));
        }
        if (from.Peak is { } p)
        {
            query.Add("peak=" + p.ToString(CultureInfo.InvariantCulture));
        }
        if (from.Type is { } type)
        {
            query.Add("type=" + Uri.EscapeDataString(type));
        }
        return query.Count == 0 ? link : link + (link.Contains('?', StringComparison.Ordinal) ? "&" : "?")
            + string.Join('&', query);
    }

    /// <summary>The index with its filters: <c>leaderboards?game=&amp;peak=&amp;type=&amp;epoch=</c>, each left out
    /// when it is null (or the default game).</summary>
    public static string Index(string? game, int? peak, string? type, string? epoch)
    {
        var query = new List<string>();
        if (game is { Length: > 0 } and not "ssx3")
        {
            query.Add("game=" + Uri.EscapeDataString(game));
        }
        if (peak is { } p)
        {
            query.Add("peak=" + p.ToString(CultureInfo.InvariantCulture));
        }
        if (!string.IsNullOrEmpty(type))
        {
            query.Add("type=" + Uri.EscapeDataString(type));
        }
        if (!string.IsNullOrEmpty(epoch))
        {
            query.Add("epoch=" + Uri.EscapeDataString(epoch));
        }
        return "leaderboards" + (query.Count > 0 ? "?" + string.Join('&', query) : "");
    }
}

/// <summary>
/// Round WRP: the leaderboards' filters a board's page was opened from (the index's <c>game</c>, <c>peak</c> and
/// <c>type</c>), carried on the board's links so its "All leaderboards" goes back to the same view. Each is null when
/// unset; <see cref="Read"/> drops a value the index wouldn't take.
/// </summary>
public sealed record BoardFrom(string? Game, int? Peak, string? Type)
{
    /// <summary>No filters.</summary>
    public static readonly BoardFrom None = new(null, null, null);

    /// <summary>The filters from a board page's query: a game the site knows, Peak 1-3, a known track type; anything
    /// else reads as unset (the index does the same).</summary>
    public static BoardFrom Read(string? game, int? peak, string? type) => new(
        BoardText.Games.Any(g => g.Id == game) ? game : null,
        peak is >= 1 and <= 3 ? peak : null,
        BoardText.Types.Any(t => t.Id == type) ? type : null);
}
