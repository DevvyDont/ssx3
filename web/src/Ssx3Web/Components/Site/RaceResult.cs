using System.Globalization;
using Ssx3Web.Components.Admin;
using Ssx3Web.Components.Hub;
using Ssx3Web.Hub;

namespace Ssx3Web.Components.Site;

/// <summary>One row of a race's result card: <see cref="Gap"/> marks a gap to the winner; <see cref="Href"/> is the
/// rider's profile (none for AI and deleted riders).</summary>
public sealed record ResultRow(int? Place, int Slot, string Name, string Character, string Value, bool Gap,
    bool You, bool Ai, bool Auto, bool Dnf, string? Href, HubLook? Look = null);

/// <summary>
/// Round WB4 (WEB.md 5 "Race result"): a recorded race as the lobby's Last match card shows it: riders in place order
/// (DNFs last), a race's winner with a time and the others with gaps (or every time, <c>?view=times</c>), a trick
/// event's points (a match's totals), and the YOU / AI / AUTO badges.
/// </summary>
public static class RaceResult
{
    /// <summary>The "?view=" values.</summary>
    public const string Gaps = "gaps", Times = "times";

    /// <summary>A timed event (a race); else points.</summary>
    public static bool Timed(string eventKind) => eventKind is "race" or "peakrace";

    /// <summary>The rows, for <paramref name="view"/> (gaps or times), with <paramref name="viewer"/>'s row marked
    /// (their rider name; null when signed out).</summary>
    public static IReadOnlyList<ResultRow> Rows(HubRaceDetail race, string? view, string? viewer)
    {
        var timed = Timed(race.Event);
        var ordered = race.Riders.OrderBy(r => r.Place > 0 && !r.Dnf ? r.Place : int.MaxValue).ThenBy(r => r.Slot)
            .ToList();
        var winner = timed ? ordered.FirstOrDefault(r => r.Place == 1 && !r.Dnf && r.TimeMs >= 0) : null;
        var gaps = view != Times;
        return [.. ordered.Select(r =>
        {
            var human = !r.Ai && !r.Deleted && r.Name.Length > 0;
            string value;
            var gap = false;
            if (r.Dnf)
            {
                value = "DNF";
            }
            else if (timed)
            {
                gap = gaps && winner is not null && r != winner && r.TimeMs >= 0;
                value = r.TimeMs < 0 ? "-" : gap ? HubFormat.Gap(r.TimeMs - winner!.TimeMs) : HubFormat.Time(r.TimeMs);
            }
            else
            {
                var points = race.Heats > 1 && r.MatchTotal is { } total ? total : r.Score;
                value = points < 0 ? "-" : HubFormat.Score(points);
            }
            return new ResultRow(r.Place > 0 && !r.Dnf ? r.Place : null, r.Slot + 1,
                r.Ai ? "AI rider" : r.Deleted ? "Deleted rider" : r.Name, r.CharacterName, value, gap,
                human && viewer is not null && string.Equals(r.Name, viewer, StringComparison.OrdinalIgnoreCase),
                r.Ai, r.Auto, r.Dnf, human ? Profile(r.Name) : null, human ? r.Look : null);
        })];
    }

    /// <summary>A rider's profile link.</summary>
    public static string Profile(string name) => "riders/" + Uri.EscapeDataString(name);

    /// <summary>An event's result page (round WE: <c>events/</c>; <c>races/</c> 301s here).</summary>
    public static string Page(string runKey) => "events/" + Uri.EscapeDataString(runKey);

    /// <summary>A heat cell: "#2 · 30,000 pts", "DNF", with " (AUTO)" when the bot rode its finish.</summary>
    public static string Heat(string eventKind, HubHeat heat) =>
        (heat.Dnf ? "DNF" : "#" + heat.Place.ToString(CultureInfo.InvariantCulture) + " · "
            + AdminText.Result(eventKind, heat.Value, heat.Value)) + (heat.Auto ? " (AUTO)" : "");

    /// <summary>How the race ended, when not simply finished (null): for the card's notice.</summary>
    public static string? Notice(string outcome) => outcome switch
    {
        "finished" => null,
        "ended" => "This event was ended early: the results are as they stood.",
        "crashed" => "The server stopped during this event: the results are as they stood.",
        "called_off" => "This event was called off before it started.",
        "failed" => "This event couldn't start.",
        _ => "This event didn't finish normally.",
    };

    /// <summary>A rider's part in one of their races: their place (none for a DNF), slot (1-6), time or points, and
    /// whether they didn't finish.</summary>
    public sealed record Part(int? Place, int Slot, string Value, bool Dnf);

    /// <summary>Round WB5b: a race's winner for a track's recent races: their name ("AI rider", "Deleted rider") and
    /// part; "No finisher" when nobody finished.</summary>
    public static (string Name, Part Part) Winner(HubRace race)
    {
        var first = race.Riders.Where(r => r.Place > 0 && !r.Dnf).OrderBy(r => r.Place).ThenBy(r => r.Slot)
            .FirstOrDefault();
        if (first is null)
        {
            return ("No finisher", new Part(null, 1, "-", false));
        }
        var points = race.Heats > 1 && first.MatchTotal is { } total ? total : first.Score;
        var value = Timed(race.Event) ? (first.TimeMs >= 0 ? HubFormat.Time(first.TimeMs) : "-")
            : points >= 0 ? HubFormat.Score(points) : "-";
        return (first.Ai ? "AI rider" : first.Deleted ? "Deleted rider" : first.Name,
            new Part(first.Place, first.Slot + 1, value, false));
    }

    /// <summary>A rider's part in <paramref name="race"/>, found by their rider name now.</summary>
    public static Part Mine(HubRace race, string name)
    {
        var me = race.Riders.FirstOrDefault(r => !r.Ai && string.Equals(r.Name, name, StringComparison.OrdinalIgnoreCase));
        if (me is null)
        {
            return new Part(null, 1, "-", false);
        }
        var points = race.Heats > 1 && me.MatchTotal is { } total ? total : me.Score;
        var value = me.Dnf ? "DNF" : Timed(race.Event) ? (me.TimeMs >= 0 ? HubFormat.Time(me.TimeMs) : "-")
            : points >= 0 ? HubFormat.Score(points) : "-";
        return new Part(me.Place > 0 && !me.Dnf ? me.Place : null, me.Slot + 1, value, me.Dnf);
    }

    /// <summary>A race's second line in a rider's list: "Big Air · Jam · 2 heats · 3 riders · 2 Dec 2026".</summary>
    public static string Line(HubRace race) =>
        string.Join(" · ", new[]
        {
            AdminText.Event(race),
            race.Heats > 1 ? $"{race.Heats} heats" : "",
            race.Riders.Count == 1 ? "1 rider" : $"{race.Riders.Count} riders",
            AdminText.Day(race.StartedAt),
        }.Where(x => x.Length > 0));
}
