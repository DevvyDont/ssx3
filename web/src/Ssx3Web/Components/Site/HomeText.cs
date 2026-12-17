using System.Globalization;
using Ssx3Web.Components.Admin;
using Ssx3Web.Components.Hub;
using Ssx3Web.Hub;

namespace Ssx3Web.Components.Site;

/// <summary>Round WHB: one thing the PC version does, for home's "on PC" row: its name and a line (none for a name
/// that says it all).</summary>
public sealed record PcFeature(string Name, string? Line);

/// <summary>Round WHB: a signed-in rider's last race on home's card: its course, when, the race's line (event, heats,
/// riders), the rider's distance from the winner (or what they won by), their place (none for a DNF or a race they
/// aren't in), and their time or points.</summary>
public sealed record HomeRace(HubRace Race, SiteTrack Track, string Course, DateTimeOffset At, string Line,
    string? Gap, bool Behind, int? Place, bool Dnf, string Value, bool Points);

/// <summary>
/// Round WHB (the user's pick: review/home/B3, "SSX3+"; WEB.md 6.11): home's words and the
/// pieces it builds from the hub's replies: the hero's courses, the "on PC" row, the last race card, the boards'
/// tiles.
/// </summary>
public static class HomeText
{
    /// <summary>The port's name (the user, 2026-12-14). "SSX3Plus" only where a "+" can't go.</summary>
    public const string Brand = "SSX3+";

    /// <summary>The hero's courses, in turn (B3's): SSX 3's, SSX Tricky's and SSX (2000)'s. The hero shows those the
    /// box's picture set has; none: the first course's art.</summary>
    public static readonly IReadOnlyList<SiteTrack> HeroCourses =
    [
        Course(TrackText.Ssx3, "Snow Jam"),
        Course("tricky", "Garibaldi"),
        Course(TrackText.Ssx3, "Metro-City"),
        Course("ssx", "Elysium Alps"),
        Course(TrackText.Ssx3, "Peak 1"),
    ];

    /// <summary>The PC version's features as testers have them today (docs/port/OPTIONS.md, PACKAGING.md; nothing
    /// planned).</summary>
    public static readonly IReadOnlyList<PcFeature> Pc =
    [
        new("Any resolution", "Widescreen up to 32:9, the HUD kept in shape"),
        new("High frame rates", "Up to 360 fps or unlimited, smoothed between game ticks"),
        new("Controller or keyboard", null),
        new("Track Packs", "SSX Tricky's and SSX (2000)'s courses, converted from your own discs"),
        new("Online events", "Up to six riders"),
    ];

    /// <summary>A course as the site keys its picture and art (the hub's game, the slug of the title).</summary>
    public static SiteTrack Course(string game, string title) =>
        new(game, TrackText.Slug(title), title, ["race"], null, "", []);

    /// <summary>A course for people with its game after a pack's: "Snow Jam", "Garibaldi · SSX Tricky".</summary>
    public static string Name(SiteTrack track) =>
        track.Own || track.Game.Length == 0 ? track.Title : $"{track.Title} · {BoardText.GameName(track.Game)}";

    /// <summary>"1 rider online", "14 riders online" (the number set apart by the page).</summary>
    public static string RidersWord(int count) => count == 1 ? "rider online" : "riders online";

    /// <summary>A place's ordinal ending: "st", "nd", "rd", "th".</summary>
    public static string Ordinal(int n) =>
        n % 100 is >= 11 and <= 13 ? "th" : (n % 10) switch { 1 => "st", 2 => "nd", 3 => "rd", _ => "th" };

    /// <summary>A board's event for its tile: "Race", "Slopestyle · SSX Tricky" (a pack course's game after it).
    /// </summary>
    public static string Event(HubBoard board) =>
        board.Game == TrackText.Ssx3 ? BoardText.EventName(board)
            : $"{BoardText.EventName(board)} · {BoardText.GameName(board.Game)}";

    /// <summary>A patch note's version as its faint numerals: "0.8.2-alpha" is "0.8.2".</summary>
    public static string Numerals(string version) =>
        version.Replace("-alpha", "", StringComparison.Ordinal).Split('+')[0];

    /// <summary>The rider's last race as the card shows it, found by their rider name now.</summary>
    public static HomeRace LastRace(HubRace race, string rider)
    {
        var timed = RaceResult.Timed(race.Event);
        long? Value(HubRaceRider r)
        {
            var v = timed ? r.TimeMs : race.Heats > 1 && r.MatchTotal is { } total ? total : r.Score;
            return r.Dnf || v < 0 ? null : v;
        }
        string Amount(long v) => timed ? HubFormat.Time(v) : HubFormat.Score(v);
        string Who(HubRaceRider r) => r.Ai ? "AI rider" : r.Deleted ? "Deleted rider" : r.Name;

        var placed = race.Riders.Where(r => r.Place > 0 && !r.Dnf).OrderBy(r => r.Place).ThenBy(r => r.Slot).ToList();
        var me = race.Riders.FirstOrDefault(r => !r.Ai && string.Equals(r.Name, rider, StringComparison.OrdinalIgnoreCase));
        var winner = placed.FirstOrDefault();
        string? gap = null;
        var behind = false;
        if (me is not null && Value(me) is { } mine)
        {
            if (me == winner)
            {
                var second = placed.Skip(1).Select(Value).FirstOrDefault(v => v is not null);
                gap = race.Riders.Count == 1 ? "rode alone"
                    : second is { } s ? "won by " + Amount(Math.Abs(s - mine)) : "won";
            }
            else if (winner is not null && Value(winner) is { } best)
            {
                gap = (timed ? HubFormat.Gap(Math.Abs(mine - best)) : HubFormat.Score(Math.Abs(best - mine)))
                    + " behind " + Who(winner);
                behind = true;
            }
        }
        var value = me is null ? "-" : me.Dnf ? "DNF" : Value(me) is { } v
            ? timed ? HubFormat.Time(v) : v.ToString("N0", CultureInfo.InvariantCulture) : "-";
        var line = string.Join(" · ", new[]
        {
            AdminText.Event(race.EventName, race.Format),
            race.Heats > 1 ? $"{race.Heats} heats" : "",
            race.Riders.Count == 1 ? "1 rider" : $"{race.Riders.Count} riders",
        }.Where(x => x.Length > 0));
        var track = Track(race.Track);
        return new HomeRace(race, track, Name(track), race.EndedAt ?? race.StartedAt, line, gap, behind,
            me is { Place: > 0, Dnf: false } ? me.Place : null, me?.Dnf == true, value,
            !timed && value is not ("-" or "DNF"));
    }

    /// <summary>A race's course as the site keys its picture: an older hub sends no game (SSX 3's own then); an
    /// unknown game shows the generic art.</summary>
    public static SiteTrack Track(HubTrack track) =>
        new(TrackText.Game(track.Game, track.Pack) ?? "", TrackText.Slug(track.Title), track.Title,
            [track.Type.Length > 0 ? track.Type : "race"], track.Peak, track.Code, []);
}
