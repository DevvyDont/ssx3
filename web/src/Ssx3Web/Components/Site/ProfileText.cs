using System.Globalization;
using Ssx3Web.Hub;

namespace Ssx3Web.Components.Site;

/// <summary>
/// Round R4 (RANKED.md 3.1, 3.4, 5.5, 6.2, 6.5; WEB.md 6.12): a rider profile's and the ladders' words and links: the
/// ladders, a rank's state ("Placement 3 / 5", Champion's gate), the small ladder's note ("Alpha: ranks among 3
/// riders"), the level's frame, time played, and the courses' orders. Round UR (RANKED.md 19; WEB.md 6.13): the
/// ladders are Race and Freestyle (round LM: was Trick), every match of 2 or more humans is rated, and the level gate
/// is gone.
/// </summary>
public static class ProfileText
{
    /// <summary>The two ladders, in the hub's order: their key and name (round UR: Freestyle is Jam and Showoff; round
    /// LM: its key was trick).</summary>
    public static readonly IReadOnlyList<(string Id, string Name)> Ladders =
        [("race", "Race"), ("freestyle", "Freestyle")];

    /// <summary>Under this many placed riders a ladder says how few it ranks (RANKED.md 3.1; the hub's RANKED_FEW).
    /// </summary>
    public const int Few = 10;

    /// <summary>The level frames the site draws (RANKED.md 5.5): plain below level 10, then one every 10 levels.
    /// </summary>
    public static readonly IReadOnlyList<(string Id, string Name)> Frames =
    [
        ("plain", "Plain"), ("powder", "Powder"), ("ice", "Ice"), ("glacier", "Glacier"), ("aurora", "Aurora"),
        ("summit", "Summit"), ("storm", "Storm"), ("avalanche", "Avalanche"), ("cornice", "Cornice"),
        ("couloir", "Couloir"), ("peak", "Peak"),
    ];

    /// <summary>The courses table's orders (<c>?sort=</c>): the key, the link's words. The first is the hub's.</summary>
    public static readonly IReadOnlyList<(string? Id, string Name)> Sorts =
        [(null, "Most events"), ("best", "Best place"), ("time", "Most time"), ("name", "Name")];

    /// <summary>A ladder's name ("Race", "Freestyle").</summary>
    public static string LadderName(string ladder) => ladder == "freestyle" ? "Freestyle" : "Race";

    /// <summary>A ladder's events, for its chip ("Race": every race; "Freestyle": Jam and Showoff).</summary>
    public static string LadderKind(string ladder) => ladder == "freestyle" ? "Jam and Showoff" : "Every race";

    /// <summary>What a ladder rates (RANKED.md 19.1), for its page.</summary>
    public static string LadderRule(string ladder) => ladder == "freestyle"
        ? "Rated: Slopestyle, Big Air and Super Pipe, Jam or Showoff, with 2 or more human riders, in Quick Match or a "
          + "private lobby."
        : "Rated: every race with 2 or more human riders, in Quick Match or a private lobby.";

    /// <summary>A ladder's page: <c>ranked</c> (Race) or <c>ranked/freestyle</c>, with a season that isn't the open
    /// one and a page past the first.</summary>
    public static string LadderPage(string ladder, string? season = null, int page = 1)
    {
        var path = ladder == "freestyle" ? "ranked/freestyle" : "ranked";
        var query = new List<string>();
        if (!string.IsNullOrEmpty(season))
        {
            query.Add("season=" + Uri.EscapeDataString(season));
        }
        if (page > 1)
        {
            query.Add(FormattableString.Invariant($"page={page}"));
        }
        return query.Count == 0 ? path : path + "?" + string.Join('&', query);
    }

    /// <summary>A rider's profile in a season (none: the open one) and a courses order.</summary>
    public static string ProfilePage(string name, string? season, string? sort)
    {
        var query = new List<string>();
        if (!string.IsNullOrEmpty(season))
        {
            query.Add("season=" + Uri.EscapeDataString(season));
        }
        if (!string.IsNullOrEmpty(sort))
        {
            query.Add("sort=" + Uri.EscapeDataString(sort));
        }
        var path = RaceResult.Profile(name);
        return query.Count == 0 ? path : path + "?" + string.Join('&', query);
    }

    /// <summary>An event's name as the game says it (the hub's EVENT_NAMES), but a backcountry or marathon course's
    /// trick event is "Freestyle" (round WT: <see cref="BoardText.EventName(string, string)"/>).</summary>
    public static string EventName(string eventKind) => eventKind switch
    {
        "race" => "Race",
        "slopestyle" => "Slopestyle",
        "bigair" => "Big Air",
        "superpipe" => "Super Pipe",
        "freeride" => "Free Ride",
        "bcjam" => "Freestyle",
        "peakrace" => "Marathon Race",
        "peakjam" => "Freestyle",
        _ => eventKind,
    };

    /// <summary>A rank label's metal, for its badge's colour: bronze .. diamond, champion; none for no label.</summary>
    public static string? Tier(string? label)
    {
        var word = label?.Split(' ', 2)[0].ToLowerInvariant();
        return word is "bronze" or "silver" or "gold" or "platinum" or "diamond" or "champion" ? word : null;
    }

    /// <summary>Round R5A: a rank label's badge (our art, art/ranks/): "Gold II" gold-2, "Champion #2" champion, any
    /// label without a tier ("Placement 3 / 5", "Unranked") unranked. Round LM: the divisions count upward (III, three
    /// pips, the tier's best); a tier without its division is I, its first.
    /// </summary>
    public static string BadgeArt(string? label)
    {
        var tier = Tier(label);
        if (tier is null)
        {
            return "art/ranks/unranked.svg";
        }
        if (tier == "champion")
        {
            return "art/ranks/champion.svg";
        }
        var division = label!.Split(' ', 3) is { Length: > 1 } words ? words[1] : "";
        var n = division switch { "III" => 3, "II" => 2, _ => 1 };
        return FormattableString.Invariant($"art/ranks/{tier}-{n}.svg");
    }

    /// <summary>Round R5A: a frame's picture (our art, art/frames/; anything unknown: plain).</summary>
    public static string FrameArt(string? frame) => $"art/frames/{Frame(frame)}.svg";

    /// <summary>Round R5A: the banners (RANKED.md 5.5): 0-5 the hub's six slot colours, 6-9 at levels 15, 25, 35, 45.
    /// </summary>
    public const int Banners = 10;

    /// <summary>Round R5A: a banner's picture (our art, art/banners/: a stripe); anything unknown: the first.</summary>
    public static string BannerArt(int banner) =>
        FormattableString.Invariant($"art/banners/{(banner is >= 0 and < Banners ? banner : 0)}.svg");

    /// <summary>A known frame's id (anything else draws plain).</summary>
    public static string Frame(string? frame) => Frames.Any(f => f.Id == frame) ? frame! : "plain";

    /// <summary>A frame's name ("Powder").</summary>
    public static string FrameName(string? frame) => Frames.FirstOrDefault(f => f.Id == Frame(frame)).Name;

    /// <summary>A rank point change: "+20", "-11", "0".</summary>
    public static string Change(int change) =>
        change > 0 ? "+" + change.ToString(CultureInfo.InvariantCulture) : change.ToString(CultureInfo.InvariantCulture);

    /// <summary>Rank points: "1,512 RP".</summary>
    public static string Points(int rp) => rp.ToString("N0", CultureInfo.InvariantCulture) + " RP";

    /// <summary>A count with its noun ("1 match", "31 matches").</summary>
    public static string Count(int n, string one, string many) =>
        n.ToString("N0", CultureInfo.InvariantCulture) + " " + (n == 1 ? one : many);

    /// <summary>The small ladder's note (RANKED.md 3.1): "Alpha: ranks among 3 riders" while a season's ladder has
    /// fewer than <see cref="Few"/> placed riders (none while nobody is placed).</summary>
    public static string? FewNote(HubSeason? season, string ladder)
    {
        if (season is null)
        {
            return null;
        }
        var n = ladder == "freestyle" ? season.Riders.Freestyle : season.Riders.Race;
        return n is > 0 and < Few ? $"{season.Label}: ranks among {Count(n, "rider", "riders")}" : null;
    }

    /// <summary>Champion's gate still to meet (RANKED.md 3.1): "Champion at 8 opponents, 2 so far" and, while the
    /// matches are short too, "and 20 matches, 9 so far".</summary>
    public static string Gate(HubChampionGate gate)
    {
        var parts = new List<string>();
        if (gate.Opponents < gate.Of)
        {
            parts.Add(FormattableString.Invariant($"{gate.Of} opponents, {gate.Opponents} so far"));
        }
        if (gate.Matches < gate.MatchesOf)
        {
            parts.Add(FormattableString.Invariant($"{gate.MatchesOf} matches, {gate.Matches} so far"));
        }
        return parts.Count == 0 ? "Champion at the next match" : "Champion at " + string.Join(" and ", parts);
    }

    /// <summary>The share of a division filled, 0-100, for its bar (a Champion's is full).</summary>
    public static int Fill(HubLadderState state) =>
        state.Tier == "champion" ? 100 : Math.Clamp(state.InDivision ?? 0, 0, 100);

    /// <summary>Time played: "45 min", "6 h 36 min".</summary>
    public static string Hours(double minutes)
    {
        var m = (int)Math.Round(minutes, MidpointRounding.AwayFromZero);
        return m < 60 ? FormattableString.Invariant($"{m} min")
            : m % 60 == 0 ? FormattableString.Invariant($"{m / 60} h")
            : FormattableString.Invariant($"{m / 60} h {m % 60} min");
    }

    /// <summary>A course's best: "1:56.83" or "52,000 pts".</summary>
    public static string Best(HubCourseBest best) => BoardText.Value(best.Kind, best.Value);

    /// <summary>A course row's picture and tile: the hub's game and the slug of the title.</summary>
    public static SiteTrack Track(HubProfileCourse course) =>
        new(course.Game, TrackText.Slug(course.Title), course.Title, [course.Event], null, course.Code, []);

    /// <summary>The courses in <paramref name="sort"/>'s order (none or unknown: the hub's, most raced first).</summary>
    public static IReadOnlyList<HubProfileCourse> Sorted(IReadOnlyList<HubProfileCourse> courses, string? sort) =>
        sort switch
        {
            "best" => [.. courses.OrderBy(c => c.Best is null).ThenBy(c => c.Best?.Rank ?? int.MaxValue)
                .ThenByDescending(c => c.Races)],
            "time" => [.. courses.OrderByDescending(c => c.Minutes).ThenByDescending(c => c.Races)],
            "name" => [.. courses.OrderBy(c => c.Title, StringComparer.OrdinalIgnoreCase)
                .ThenBy(c => EventName(c.Event), StringComparer.Ordinal)],
            _ => courses,
        };

    /// <summary>A known order's key (anything else is the hub's order).</summary>
    public static string? Sort(string? sort) => Sorts.Any(s => s.Id is not null && s.Id == sort) ? sort : null;

    /// <summary>A rated match's words on the rider's row (round UR: every match of 2 or more humans): "+20 RP (place
    /// +23, catch-up -3)", or "Placement 3 / 5" for a placement match (round R5A), else "Rated"; none for a match that
    /// isn't rated.</summary>
    public static string? RecentChange(HubProfileRecent recent)
    {
        if (recent.Ranked is null)
        {
            return null;
        }
        if (recent.RpChange is not { } change)
        {
            return recent.Placement is { } pl
                ? FormattableString.Invariant($"Placement {pl.Played} / {pl.Of}") : "Rated";
        }
        var detail = recent.RpPlace is { } p && recent.RpCatchUp is { } c
            ? $" (place {Change(p)}, catch-up {Change(c)})" : "";
        return $"{Change(change)} RP{detail}";
    }

    /// <summary>A ladder state the site draws: ranked, placement, else unranked (round UR: an old hub's "locked").
    /// </summary>
    public static string StateKey(HubLadderState state) =>
        state.State is "ranked" or "placement" ? state.State : "unranked";

    /// <summary>"Gold II" for a rank shown, else the state's words ("Placement 3 / 5", "Unranked").</summary>
    public static string Summary(HubLadderState state) => state.State switch
    {
        "ranked" => state.ChampionPlace is { } n ? FormattableString.Invariant($"Champion #{n}")
            : state.Label ?? "Ranked",
        "placement" => state.Placement is { } p ? FormattableString.Invariant($"Placement {p.Played} / {p.Of}")
            : "Placement",
        _ => "Unranked",
    };

    /// <summary>The level's next unlock to show (round UR: the ranked queue's level gate is gone, so a "ranked"
    /// unlock from a hub that still offers it is left out).</summary>
    public static HubNextUnlock? NextUnlock(HubProfileLevel level) =>
        level.NextUnlock is { Kind: not "ranked" } next ? next : null;

    /// <summary>A day, or a dash for none.</summary>
    public static string Day(DateTimeOffset? at) => at is { } a ? Admin.AdminText.Day(a) : "-";

    /// <summary>A number with thousands separators.</summary>
    public static string Number(int n) => n.ToString("N0", CultureInfo.InvariantCulture);

    /// <summary>The XP still needed for the next level (the rider's own profile only).</summary>
    public static string? XpLine(HubProfileLevel level) =>
        level is { IntoLevel: { } into, LevelXp: { } need }
            ? $"{into.ToString("N0", CultureInfo.InvariantCulture)} / {need.ToString("N0", CultureInfo.InvariantCulture)} XP to level {level.Level + 1}"
            : null;

    /// <summary>The share of the level filled, 0-100 (own profile).</summary>
    public static int XpFill(HubProfileLevel level) =>
        level is { IntoLevel: { } into, LevelXp: > 0 } ? (int)Math.Clamp(into * 100 / level.LevelXp!.Value, 0, 100) : 0;

    /// <summary>The banner's class (prof-banner--1 .. --10 for banners 0-9: RANKED.md 5.5); the first for any other.
    /// Round R5A: the stripe itself is the banner's picture (BannerArt).</summary>
    public static string Banner(int banner) =>
        FormattableString.Invariant($"prof-banner--{(banner is >= 0 and < Banners ? banner + 1 : 1)}");

    /// <summary>The fill's class step (0, 10, ... 100) for a bar: the CSP allows no style attribute.</summary>
    public static int Step(int percent) => Math.Clamp((percent + 5) / 10 * 10, 0, 100);
}
