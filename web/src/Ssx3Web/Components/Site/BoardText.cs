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
    /// <summary>The games, in the index's order (Track Packs, A7, add the last three).</summary>
    public static readonly IReadOnlyList<(string Id, string Name)> Games =
        [("ssx3", "SSX 3"), ("ssx", "SSX (2000)"), ("tricky", "SSX Tricky"), ("custom", "Custom")];

    /// <summary>The hub's track types, in its order (HUB.md 37).</summary>
    public static readonly IReadOnlyList<(string Id, string Name)> Types =
    [
        ("race", "Race"), ("slopestyle", "Slopestyle"), ("bigair", "Big Air"), ("superpipe", "Super Pipe"),
        ("backcountry", "Backcountry"), ("marathon", "Marathon"),
    ];

    /// <summary>A board's value: a time from ms, or points.</summary>
    public static string Value(string kind, long value) =>
        kind == "time_ms" ? HubFormat.Time(value) : HubFormat.Score(value);

    /// <summary>The tag after a run's name: "1v1" for a Showoff's run (round LE), else none.</summary>
    public static string? Tag(string? format) => format == "showoff" ? "1v1" : null;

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
