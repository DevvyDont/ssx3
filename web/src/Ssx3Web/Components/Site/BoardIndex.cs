using System.Globalization;
using Ssx3Web.Components.Hub;
using Ssx3Web.Hub;

namespace Ssx3Web.Components.Site;

/// <summary>Round WLB: one board on the leaderboards' index: the hub's board and its first rows (at most 3; none for
/// a board with no runs). <see cref="Record"/> is its #1.</summary>
public sealed record IndexBoard(HubBoard Board, IReadOnlyList<HubRecordRow> Top)
{
    /// <summary>The record: the board's first row, or null.</summary>
    public HubRecordRow? Record => Top.Count > 0 ? Top[0] : null;
}

/// <summary>Round WLB: one course's tile: the course and its current boards with their rows.</summary>
public sealed record IndexTrack(SiteTrack Track, IReadOnlyList<IndexBoard> Boards);

/// <summary>Round WLB: a record for the hero and the latest records: its course and its board.</summary>
public sealed record IndexRecord(IndexTrack Track, IndexBoard Board)
{
    /// <summary>The record's row.</summary>
    public HubRecordRow Row => Board.Record!;
}

/// <summary>Round WLB: one game's tile: its courses and boards (current ones) and the course whose picture it shows.
/// </summary>
public sealed record IndexGame(string Id, string Name, IReadOnlyList<IndexTrack> Tracks)
{
    /// <summary>Its boards, every course's.</summary>
    public int BoardCount => Tracks.Sum(t => t.Boards.Count);
}

/// <summary>
/// Round WLB (WEB.md 5 "Leaderboards", as built in WLB; the user's pick, review/lbd/C "Track Select"): the
/// leaderboards' index from the hub's boards: the courses with their boards' top 3 grouped by game, the newest
/// records across every game, and the words the tiles use. Each board's rows come from the list itself when the hub
/// sends them (<c>top=3</c>, a hub since WLB), else from each board's first page (<see cref="TopsAsync"/>).
/// </summary>
public static class BoardIndex
{
    /// <summary>How many boards' first pages are read at once from a hub that doesn't send them in the list.</summary>
    public const int ParallelReads = 4;

    /// <summary>A record set within this long reads "New".</summary>
    public static readonly TimeSpan Fresh = TimeSpan.FromHours(24);

    /// <summary>SSX 3's peaks' time of day, as the game lights them (the track art's palettes: WEB.md 6.8).</summary>
    public static string PeakTime(int peak) => peak switch { 1 => "Midday", 2 => "Afternoon", 3 => "Dusk", _ => "" };

    /// <summary>
    /// Each current board's first rows (at most 3) by board id. From the list when it carries them; from a hub before
    /// WLB (no <c>top</c> on any board), every board with entries asks for its first page,
    /// <see cref="ParallelReads"/> at a time (the page's output cache keeps that to once in 5 minutes for readers
    /// signed out). A board whose page didn't come back has no rows. Boards without entries have none.
    /// </summary>
    public static async Task<IReadOnlyDictionary<string, IReadOnlyList<HubRecordRow>>> TopsAsync(HubClient hub,
        HubBoards boards, string? epoch, CancellationToken cancel)
    {
        var current = boards.Boards.Where(b => b.IsCurrent).ToList();
        if (current.Any(b => b.Top is not null))
        {
            return current.ToDictionary(b => b.Id, b => (IReadOnlyList<HubRecordRow>)[.. (b.Top ?? []).Take(3)],
                StringComparer.Ordinal);
        }
        var tops = new System.Collections.Concurrent.ConcurrentDictionary<string, IReadOnlyList<HubRecordRow>>(
            StringComparer.Ordinal);
        await Parallel.ForEachAsync(current.Where(b => b.Entries > 0),
            new ParallelOptions { MaxDegreeOfParallelism = ParallelReads, CancellationToken = cancel },
            async (board, token) =>
            {
                var page = await hub.GetBoardAsync(board.Id, epoch, 1, 3, cancel: token);
                if (page is { Outcome: HubOutcome.Ok, Value: { Rows: { } rows } })
                {
                    tops[board.Id] = [.. rows.Take(3)];
                }
            });
        return tops;
    }

    /// <summary>The games with their courses, in the catalogue's order (SSX 3 first, then the Track Packs menu's):
    /// every course with a current board, of a game the site knows, each with its current boards and their rows.
    /// </summary>
    public static IReadOnlyList<IndexGame> Games(IReadOnlyList<HubBoard> boards,
        IReadOnlyDictionary<string, IReadOnlyList<HubRecordRow>> tops)
    {
        var tracks = TrackText.Tracks(boards)
            .Select(t => new IndexTrack(t,
                [.. t.Boards.Select(b => new IndexBoard(b, tops.GetValueOrDefault(b.Id) ?? []))]))
            .ToList();
        return [.. TrackText.Games(boards.Where(b => b.IsCurrent))
            .Select(g => new IndexGame(g, BoardText.GameName(g), [.. tracks.Where(t => t.Track.Game == g)]))
            .Where(g => g.Tracks.Count > 0)];
    }

    /// <summary>Every board's record across <paramref name="games"/>, the newest first (a tie: the catalogue's
    /// order).</summary>
    public static IReadOnlyList<IndexRecord> Newest(IEnumerable<IndexGame> games) =>
        [.. games.SelectMany(g => g.Tracks)
            .SelectMany(t => t.Boards.Where(b => b.Record is not null).Select(b => new IndexRecord(t, b)))
            .Select((r, i) => (r, i))
            .OrderByDescending(x => x.r.Row.At).ThenBy(x => x.i)
            .Select(x => x.r)];

    /// <summary>A track's boards the filter shows: SSX 3's by the course's type, a pack course's by board (its event:
    /// race or slopestyle; <see cref="BoardText.TypeOf"/>).</summary>
    public static IReadOnlyList<IndexBoard> Shown(IndexTrack track, string? type) =>
        type is null ? track.Boards : [.. track.Boards.Where(b => BoardText.TypeOf(b.Board) == type)];

    /// <summary>A course's tile's id on the index (<c>tile-ssx3-snow-jam</c>): a board page's way back lands on it.
    /// </summary>
    public static string TileId(SiteTrack track) => TileId(track.Game, track.Slug);

    /// <summary>The tile id of <paramref name="game"/>'s course <paramref name="slug"/>.</summary>
    public static string TileId(string game, string slug) => $"tile-{game}-{slug}";

    /// <summary>Round WT: a course's tile on the leaderboards, its game's view landing on it
    /// (<c>leaderboards#tile-ssx3-snow-jam</c>, <c>leaderboards?game=tricky#tile-tricky-garibaldi</c>): a profile's
    /// course and an old track page's address lead there.</summary>
    public static string Tile(string game, string slug) =>
        BoardText.Index(game, null, null, null) + "#" + TileId(game, slug);

    /// <summary>The record was set within <see cref="Fresh"/> of <paramref name="now"/>.</summary>
    public static bool IsNew(IndexBoard board, DateTimeOffset now) =>
        board.Record is { } r && now - r.At < Fresh;

    /// <summary>A value without its unit: a time (<c>2:41.08</c>) or points (<c>48,210</c>; the page sets "pts"
    /// smaller after it).</summary>
    public static string Number(string kind, long value) =>
        kind == "time_ms" ? HubFormat.Time(value) : value.ToString("N0", CultureInfo.InvariantCulture);

    /// <summary>What a board keeps: "Best time" or "High score".</summary>
    public static string KindName(string kind) => kind == "time_ms" ? "Best time" : "High score";

    /// <summary>The record's lead over second place: "0:04.43 ahead of Kestrel", "3,830 pts ahead of Kestrel"; none
    /// with one rider.</summary>
    public static string? Lead(IndexBoard board)
    {
        if (board.Top.Count < 2)
        {
            return null;
        }
        var gap = Math.Abs(board.Top[1].Value - board.Top[0].Value);
        var amount = board.Board.Kind == "time_ms" ? HubFormat.Time(gap) : HubFormat.Score(gap);
        return $"{amount} ahead of {board.Top[1].Name}";
    }

    /// <summary>How long ago, the hub's way: "just now", "5 h ago", "yesterday", "3 days ago".</summary>
    public static string Ago(DateTimeOffset at, DateTimeOffset now)
    {
        var hours = (now - at).TotalHours;
        if (hours < 1)
        {
            return "just now";
        }
        if (hours < 24)
        {
            return ((int)hours).ToString(CultureInfo.InvariantCulture) + " h ago";
        }
        var days = (int)(hours / 24);
        return days == 1 ? "yesterday" : days.ToString(CultureInfo.InvariantCulture) + " days ago";
    }

    /// <summary>A time's full UTC text, for a tooltip: "Tue, 15 Dec 2026 18:00:00 GMT".</summary>
    public static string Utc(DateTimeOffset at) => at.UtcDateTime.ToString("R", CultureInfo.InvariantCulture);

    /// <summary>A time as a <c>datetime</c> attribute: ISO 8601 in UTC.</summary>
    public static string Iso(DateTimeOffset at) =>
        at.UtcDateTime.ToString("yyyy-MM-dd'T'HH:mm:ss'Z'", CultureInfo.InvariantCulture);

    /// <summary>A game's short name for a small caption: "Tricky", "SSX (2000)".</summary>
    public static string ShortGame(string game) => game == "tricky" ? "Tricky" : BoardText.GameName(game);

    /// <summary>"1 course", "20 courses".</summary>
    public static string Courses(int count) =>
        count == 1 ? "1 course" : count.ToString(CultureInfo.InvariantCulture) + " courses";

    /// <summary>"1 board", "26 boards".</summary>
    public static string Boards(int count) =>
        count == 1 ? "1 board" : count.ToString(CultureInfo.InvariantCulture) + " boards";
}
