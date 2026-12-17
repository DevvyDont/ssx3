using Ssx3Web.Components.Hub;
using Ssx3Web.Hub;

namespace Ssx3Web.Components.Site;

/// <summary>
/// Round WRP (WEB.md 6.10; the board page in the leaderboards' "Track Select" style): what one board's page shows
/// beyond its rows: its course (for the picture), the course's other boards (the switch), the way back to the
/// leaderboards with the filters it came from, the podium's gaps and the pager's page numbers. Round WT: the course's
/// earlier versions' boards.
/// </summary>
public static class BoardView
{
    /// <summary>The rows the podium holds on a board's first page.</summary>
    public const int Podium = 3;

    /// <summary>A board's course as the site keys its picture and art: the hub's game and the slug of the title.
    /// </summary>
    public static SiteTrack Track(HubBoard board) =>
        new(board.Game, TrackText.Slug(board.Title), board.Title, [BoardText.TypeOf(board)], board.Peak, board.Code,
            [board]);

    /// <summary>Where a course is: "SSX 3 · Peak 1", "SSX 3" (a Marathon), "SSX Tricky · Track Packs".</summary>
    public static string Where(SiteTrack track)
    {
        var part = track.Own ? TrackText.PeakName(track) : "Track Packs";
        return part.Length > 0 ? $"{BoardText.GameName(track.Game)} · {part}" : BoardText.GameName(track.Game);
    }

    /// <summary>The boards of <paramref name="board"/>'s course in the catalogue's order, itself included: the same
    /// game and title, the same version (a pack track's content hash) and both current or both earlier. Only itself
    /// when the catalogue didn't come (or doesn't list it).</summary>
    public static IReadOnlyList<HubBoard> Siblings(HubBoard board, IReadOnlyList<HubBoard>? boards)
    {
        var same = boards?.Where(b => b.Game == board.Game && b.Title == board.Title
            && (b.Hash ?? "") == (board.Hash ?? "") && b.IsCurrent == board.IsCurrent).ToList();
        return same is { Count: > 0 } && same.Any(b => b.Id == board.Id) ? same : [board];
    }

    /// <summary>
    /// Round WT (WEB.md 6.18): a current board's course's earlier versions' boards (a changed pack track starts new
    /// ones: round TO), for the page's "Earlier versions" line: the same game and title, not current, the newest
    /// version first (the catalogue lists them oldest first), each labelled by its mode (<see cref="BoardText.Mode"/>),
    /// with the version's number (the oldest 1) when there is more than one: "Race", "Freestyle · v2". None for an
    /// earlier version's board, or when the catalogue didn't come.
    /// </summary>
    public static IReadOnlyList<(HubBoard Board, string Label)> Earlier(HubBoard board, IReadOnlyList<HubBoard>? boards)
    {
        if (!board.IsCurrent || board.Title.Length == 0 || boards is null)
        {
            return [];
        }
        var old = boards.Where(b => !b.IsCurrent && b.Game == board.Game && b.Title == board.Title).ToList();
        var versions = old.Select(b => b.Hash ?? "").Distinct(StringComparer.Ordinal).ToList();
        return [.. old.Select(b => (Board: b, Version: versions.IndexOf(b.Hash ?? "") + 1))
            .OrderByDescending(x => x.Version)                  // stable: a version's boards in the catalogue's order
            .Select(x => (x.Board, versions.Count > 1
                ? FormattableString.Invariant($"{BoardText.Mode(x.Board)} · v{x.Version}")
                : BoardText.Mode(x.Board)))];
    }

    /// <summary>The leaderboards the page goes back to: the filters it was opened from (the board's own game when
    /// none), the epoch, and the board's course tile as the place to land when that view has it.</summary>
    public static string Back(HubBoard board, BoardFrom from, string? epoch)
    {
        var index = BoardText.Index(from.Game ?? board.Game, from.Peak, from.Type, epoch);
        return from.Game is null || from.Game == board.Game ? index + "#" + BoardIndex.TileId(Track(board)) : index;
    }

    /// <summary>A podium place's distance from the record: "+0:01.67" behind a time, "3,830 pts behind" a score,
    /// "Tied" on the same value.</summary>
    public static string Gap(string kind, long record, long value)
    {
        var gap = Math.Abs(value - record);
        return gap == 0 ? "Tied" : kind == "time_ms" ? HubFormat.Gap(gap) : HubFormat.Score(gap) + " behind";
    }

    /// <summary>The pager's page numbers: the first, the last and the two beside the current one, with null where
    /// pages are skipped (1 ... 4 5 6 ... 12). Every page when there are at most 7.</summary>
    public static IReadOnlyList<int?> Window(int current, int pages)
    {
        if (pages <= 7)
        {
            return [.. Enumerable.Range(1, Math.Max(pages, 1)).Select(n => (int?)n)];
        }
        var near = new SortedSet<int> { 1, pages };
        for (var n = Math.Max(1, current - 1); n <= Math.Min(pages, current + 1); n++)
        {
            near.Add(n);
        }
        var shown = new List<int?>();
        var last = 0;
        foreach (var n in near)
        {
            if (n - last == 2)
            {
                shown.Add(n - 1);           // one page skipped: show it rather than a gap
            }
            else if (n - last > 2)
            {
                shown.Add(null);
            }
            shown.Add(n);
            last = n;
        }
        return shown;
    }
}
