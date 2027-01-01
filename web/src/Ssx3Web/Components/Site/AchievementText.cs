using System.Globalization;
using Ssx3Web.Hub;

namespace Ssx3Web.Components.Site;

/// <summary>A reward: its kind (title, trail, nameplate, mark, banner, frame, card), id and name.</summary>
public sealed record Reward(string Kind, string Id, string Name);

/// <summary>One step: its goal (0: the hub knows it) and unit, its sign, whether it can't be earned yet, the goal in
/// words (empty for an achievement of one step), what to do for it, and its rewards.</summary>
public sealed record AchievementStep(long At, string Unit, string Sign, bool Later, string Goal, string Text,
    IReadOnlyList<Reward> Rewards);

/// <summary>An achievement: its group, its bar (main, tricky, ssx; empty for none), what to do with every step's
/// goal, and its steps.</summary>
public sealed record Achievement(string Id, string Name, string Group, string Bar, string Text,
    IReadOnlyList<AchievementStep> Steps);

/// <summary>A special one, beside the 100 %.</summary>
public sealed record SpecialAchievement(string Id, string Name, string Text, bool Later, IReadOnlyList<Reward> Rewards);

/// <summary>A Track Packs bar (tricky, ssx; both) and what all of it gives.</summary>
public sealed record PackBar(string Id, string Name, string Text, bool Later, IReadOnlyList<Reward> Rewards);

/// <summary>A row of a rider's Achievements page: the step it is about (the next one; the last one done when
/// <see cref="Done"/>), its sign (none for a special one), the steps and how many are done, the progress and the goal
/// in the step's unit (none: nothing to count), and when it was done (none while the rider hides it).</summary>
public sealed record AchievementRow(string Id, string Name, string Text, string? Sign, int Steps, int StepsDone,
    bool Done, bool Later, long N, long? Goal, string Unit, DateTimeOffset? At, int Xp, IReadOnlyList<Reward> Rewards)
{
    /// <summary>How near the step is, 0 to 1.</summary>
    public double Near => Goal is { } goal and > 0 ? Math.Clamp((double)N / goal, 0, 1) : 0;
}

/// <summary>A group on a rider's Achievements page, with its count ("3 / 15"; a special one's has no total).</summary>
public sealed record AchievementGroup(string Id, string Name, int Done, int? Of);

/// <summary>
/// Round ACWEB (HUB.md 96, 97): the achievements and the rewards on the site, as the game's pages show them: the
/// groups, a rider's rows in the game's order (nearest to done first, then what can't be earned yet, then the done
/// ones, newest first), numbers in their units, and the pictures (round ACART's, web/ART.md). The list itself is
/// generated (AchievementList.g.cs). An id the site doesn't know is left out: a newer hub's.
/// </summary>
public static class AchievementText
{
    /// <summary>The Track Packs' and the special group's ids.</summary>
    public const string PacksGroup = "packs", SpecialGroup = "special", LastChair = "last-chair";

    /// <summary>The list's groups, in the game's order.</summary>
    public static readonly IReadOnlyList<(string Id, string Name)> Groups =
    [
        ("mountain", "The mountain"), ("races", "Races"), ("tricks", "Tricks"), ("freeride", "Free Ride"),
        ("others", "With others"), ("haul", "The long haul"), (PacksGroup, "Track Packs"),
    ];

    /// <summary>The signs: their key and name.</summary>
    public static readonly IReadOnlyList<(string Id, string Name)> Signs =
        [("green", "Green circle"), ("blue", "Blue square"), ("black", "Black diamond"), ("double", "Double black diamond")];

    /// <summary>Every reward of the list, once.</summary>
    public static readonly IReadOnlyList<Reward> Rewards =
    [
        .. AchievementList.All.SelectMany(a => a.Steps).SelectMany(s => s.Rewards)
            .Concat(AchievementList.Special.SelectMany(s => s.Rewards))
            .Concat(AchievementList.Packs.SelectMany(p => p.Rewards)).Distinct(),
    ];

    /// <summary>The reward <paramref name="id"/> of a kind, or none for one the site doesn't know.</summary>
    public static Reward? Known(string kind, string? id) =>
        id is null ? null : Rewards.FirstOrDefault(r => r.Kind == kind && r.Id == id);

    /// <summary>A sign's name.</summary>
    public static string SignName(string sign) => Signs.FirstOrDefault(s => s.Id == sign).Name ?? "";

    /// <summary>A reward kind's word.</summary>
    public static string KindName(string kind) => kind switch
    {
        "title" => "Title", "trail" => "Trail", "nameplate" => "Nameplate", "mark" => "Name mark",
        "banner" => "Banner", "frame" => "Level frame", "card" => "Loading card", _ => "",
    };

    /// <summary>A rider's Achievements page, on one group.</summary>
    public static string Page(string name, string? group = null) =>
        RaceResult.Profile(name) + "/achievements" + (group is null ? "" : "?group=" + group);

    /// <summary>The mark a rider wears, or none.</summary>
    public static Reward? Mark(HubLook? look) => Known("mark", look?.Mark);

    /// <summary>The nameplate's classes on the panel it frames, or none.</summary>
    public static string? Nameplate(HubLook? look) =>
        Known("nameplate", look?.Nameplate) is { } plate ? $"ach-plated ach-plate--{plate.Id}" : null;

    /// <summary>The banner's class when it is an achievement's (a level banner's is a number), or none.</summary>
    public static string? Banner(HubLook? look) =>
        Known("banner", look?.Banner) is { } banner ? "ach-stripe--" + banner.Id : null;

    /// <summary>A number of a step's unit, as the game writes it: never rounded up to a goal.</summary>
    public static string Number(long n, string unit)
    {
        n = Math.Max(n, 0);
        return unit switch
        {
            "cm" => (n / 10000 / 10m).ToString("0.#", CultureInfo.InvariantCulture) + " km",
            "ms" when n < 3600000 => FormattableString.Invariant($"{n / 60000} min"),
            "ms" => FormattableString.Invariant($"{n / 3600000} h")
                + (n / 60000 % 60 is > 0 and var m ? FormattableString.Invariant($" {m} min") : ""),
            "cm/s" => FormattableString.Invariant($"{n * 36 / 1000} km/h"),
            _ => n.ToString("N0", CultureInfo.InvariantCulture)
                + (unit == "m" ? " m" : unit == "percent" ? " %" : ""),
        };
    }

    /// <summary>A row's progress: "361 / 425".</summary>
    public static string Progress(AchievementRow row) =>
        Number(row.N, row.Unit) + (row.Goal is { } goal ? " / " + Number(goal, row.Unit) : "");

    /// <summary>The share of a bar's steps done, in whole percent.</summary>
    public static int Percent(HubAchievementBar bar) => bar.OfSteps > 0 ? Math.Clamp(100 * bar.Steps / bar.OfSteps, 0, 100) : 0;

    /// <summary>Whether a bar is full.</summary>
    public static bool Full(HubAchievementBar bar) => bar.Of > 0 && bar.Done >= bar.Of;

    /// <summary>The Track Packs bars to show: only a rider who has something in one has the pack, as far as the hub
    /// can tell.</summary>
    public static IReadOnlyList<(string Name, HubAchievementBar Bar)> PackBars(HubAchievements a) =>
        [.. new[] { ("SSX Tricky", a.Bars.Tricky), ("SSX (2000)", a.Bars.Ssx) }.Where(b => b.Item2.Steps > 0)];

    /// <summary>When the 100 % was done: none when it isn't, or while the rider hides the date.</summary>
    public static DateTimeOffset? LastChairAt(HubAchievements a) => Date(a.Special.GetValueOrDefault(LastChair));

    /// <summary>A rider's rows in every group, in the page's order: <paramref name="only"/>, just the earned ones (the
    /// rider hides their stats from this viewer, and the hub sends no more).</summary>
    public static IReadOnlyList<AchievementRow> Rows(HubAchievements a, bool only, string? group = null)
    {
        if (group == SpecialGroup)
        {
            return [.. AchievementList.Special.Where(s => !only || a.Special.ContainsKey(s.Id))
                .Select(s => Special(a, s)).OrderBy(r => !r.Done)];
        }
        return [.. AchievementList.All
            .Where(x => group is null ? x.Group != PacksGroup : x.Group == group)
            .Where(x => Shows(a, x) && (!only || Steps(a, x) > 0))
            .Select(x => Row(a, x, only))
            .OrderBy(r => r.Done ? 2 : r.Later ? 1 : 0)
            .ThenByDescending(r => r.Done ? r.At?.ToUnixTimeSeconds() ?? 0 : r.Near)];
    }

    /// <summary>The nearest ones still to earn.</summary>
    public static IReadOnlyList<AchievementRow> Nearest(HubAchievements a, int count) =>
        [.. Rows(a, false).Where(r => !r.Done && !r.Later).Take(count)];

    /// <summary>The ones the rider chose for their profile.</summary>
    public static IReadOnlyList<AchievementRow> Shown(HubAchievements a)
    {
        var rows = new List<AchievementRow>();
        foreach (var id in a.Shown.Distinct().Take(3))
        {
            if (AchievementList.All.FirstOrDefault(x => x.Id == id) is { } x && Steps(a, x) > 0)
            {
                rows.Add(Row(a, x, true));
            }
            else if (AchievementList.Special.FirstOrDefault(s => s.Id == id) is { } s && a.Special.ContainsKey(id))
            {
                rows.Add(Special(a, s));
            }
        }
        return rows;
    }

    /// <summary>The page's groups with their counts; the Track Packs' only for a rider who has something in it.
    /// </summary>
    public static IReadOnlyList<AchievementGroup> GroupsOf(HubAchievements a)
    {
        var groups = new List<AchievementGroup>();
        foreach (var (id, name) in Groups)
        {
            var mine = AchievementList.All.Where(x => x.Group == id && Shows(a, x)).ToList();
            if (mine.Count > 0)
            {
                groups.Add(new AchievementGroup(id, name, mine.Count(x => Steps(a, x) >= x.Steps.Count), mine.Count));
            }
        }
        groups.Add(new AchievementGroup(SpecialGroup, "Special",
            AchievementList.Special.Count(s => a.Special.ContainsKey(s.Id)), null));
        return groups;
    }

    /// <summary>An XP line's reason, for people: an achievement's name.</summary>
    public static string XpReason(HubXpLine line) => line.Reason switch
    {
        "achievement" => AchievementList.All.FirstOrDefault(a => a.Id == line.Achievement?.Id)?.Name ?? "Achievement",
        "ride" => "Riding",
        "finish" => "Finished",
        "match" => "Event completed",
        "beat" => "Riders beaten",
        "win" => "Win",
        "freeride" => "Free Ride",
        "day_first" => "First event of the day",
        "day_win" => "First win of the day",
        "discovery" => "First run on a board",
        "rank_up" => "Up a place on a board",
        _ => "Other",
    };

    private static int Steps(HubAchievements a, Achievement x) =>
        a.List.TryGetValue(x.Id, out var s) ? Math.Clamp(s.Step, 0, x.Steps.Count) : 0;

    private static bool Shows(HubAchievements a, Achievement x) => x.Group != PacksGroup || Steps(a, x) > 0
        || (x.Bar == "tricky" ? a.Bars.Tricky.Steps > 0 : x.Bar == "ssx" ? a.Bars.Ssx.Steps > 0
            : a.Bars.Tricky.Steps > 0 && a.Bars.Ssx.Steps > 0);

    private static AchievementRow Row(HubAchievements a, Achievement x, bool earned)
    {
        var done = Steps(a, x);
        var all = done == x.Steps.Count || (earned && done > 0);
        var k = all ? done - 1 : done;
        var step = x.Steps[k];
        var state = a.List.GetValueOrDefault(x.Id);
        var at = all && state is not null && state.At.Count > k ? Date(state.At[k]) : null;
        return new AchievementRow(x.Id, x.Name, step.Text, step.Sign, x.Steps.Count, done, all, !all && step.Later,
            state?.N ?? 0, step.At > 0 ? step.At : state?.Of, step.Unit, at, AchievementList.SignXp[step.Sign],
            step.Rewards);
    }

    private static AchievementRow Special(HubAchievements a, SpecialAchievement s)
    {
        var done = a.Special.TryGetValue(s.Id, out var at);
        return new AchievementRow(s.Id, s.Name, s.Text, null, 1, done ? 1 : 0, done, !done && s.Later, 0, null, "",
            Date(at), 0, s.Rewards);
    }

    private static DateTimeOffset? Date(long unix) => unix > 0 ? DateTimeOffset.FromUnixTimeSeconds(unix) : null;
}
