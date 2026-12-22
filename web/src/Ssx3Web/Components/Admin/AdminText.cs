using System.Globalization;
using Ssx3Web.Hub;
using Ssx3Web.Components.Hub;

namespace Ssx3Web.Components.Admin;

/// <summary>Round WB3: the admin panel's words for times, races and results (UTC, as the hub keeps them).</summary>
public static class AdminText
{
    /// <summary>A moment: "11 Dec 17:05".</summary>
    public static string When(DateTimeOffset at) =>
        at.ToUniversalTime().ToString("d MMM HH:mm", CultureInfo.InvariantCulture);

    /// <summary>A moment with the year and seconds, for a title attribute: "11 Dec 2026 17:05:09 UTC".</summary>
    public static string Exact(DateTimeOffset at) =>
        at.ToUniversalTime().ToString("d MMM yyyy HH:mm:ss 'UTC'", CultureInfo.InvariantCulture);

    /// <summary>How long a race has run: "4:07", or "Starting" before it starts.</summary>
    public static string Elapsed(DateTimeOffset? started, DateTimeOffset now) =>
        started is { } at && now >= at
            ? ((int)(now - at).TotalMinutes).ToString(CultureInfo.InvariantCulture) + ":"
              + (now - at).Seconds.ToString("00", CultureInfo.InvariantCulture)
            : "Starting";

    /// <summary>How long the hub has run: "45 min", "3 h 12 min", "2 days 4 h".</summary>
    public static string Uptime(long seconds)
    {
        var span = TimeSpan.FromSeconds(Math.Max(0, seconds));
        return span.TotalDays >= 1
            ? FormattableString.Invariant($"{(int)span.TotalDays} day{(span.TotalDays >= 2 ? "s" : "")} {span.Hours} h")
            : span.TotalHours >= 1
                ? FormattableString.Invariant($"{(int)span.TotalHours} h {span.Minutes} min")
                : FormattableString.Invariant($"{span.Minutes} min");
    }

    /// <summary>A live race's event: "Race", "Slopestyle · Jam", "Backcountry · Race" (<see
    /// cref="Event(string, string, string, int, int, string)"/>).</summary>
    public static string Event(HubLiveRace race) =>
        Event(race.Event, race.EventName, race.Format, race.Track.Pack, race.Track.Location);

    /// <summary>A recorded race's event, as <see cref="Event(string, string, string, int, int, string)"/> says it.</summary>
    public static string Event(HubRace race) =>
        Event(race.Event, race.EventName, race.Format, race.Track.Pack, race.Track.Location, race.Track.Type);

    /// <summary>A recorded race's event, as <see cref="Event(string, string, string, int, int, string)"/> says it.</summary>
    public static string Event(HubRaceDetail race) =>
        Event(race.Event, race.EventName, race.Format, race.Track.Pack, race.Track.Location, race.Track.Type);

    /// <summary>
    /// Round MF (fork issue #104): an event with its course type and mode, where the event's name alone leaves one
    /// out: the backcountry's race (an SSX 3 location 14-16, or round BC1 a Track Packs course the hub types so: both
    /// games' Untracked) "Backcountry · Race", a Marathon's time run "Marathon · Race"; the others as <see
    /// cref="Event(string, string)"/> ("Backcountry · Jam", "Big Air · Showoff", "Race").
    /// </summary>
    public static string Event(string eventKind, string eventName, string format, int pack, int location,
        string type = "") =>
        eventKind switch
        {
            "race" when type == "backcountry" || (pack < 0 && location is >= 14 and <= 16) => "Backcountry · Race",
            "peakrace" => "Marathon · Race",
            _ => Event(eventName, format),
        };

    /// <summary>An event with its format: "Slopestyle · Jam", "Race".</summary>
    public static string Event(string eventName, string format) =>
        format is { Length: > 0 } ? eventName + " · " + CultureInfo.InvariantCulture.TextInfo.ToTitleCase(format)
            : eventName;

    /// <summary>A recorded race's outcome, for people.</summary>
    public static string Outcome(string outcome) => outcome switch
    {
        "finished" => "Finished",
        "ended" => "Ended early",
        "crashed" => "Server crashed",
        "called_off" => "Called off",
        "failed" => "Failed to start",
        "lost" => "Lost (hub restart)",
        _ => outcome,
    };

    /// <summary>A rider's result: a time for a race, points for a trick event, "-" for none.</summary>
    public static string Result(string eventKind, long timeMs, long score) =>
        eventKind is "race" or "peakrace" ? (timeMs >= 0 ? HubFormat.Time(timeMs) : "-")
        : score >= 0 ? HubFormat.Score(score) : "-";

    /// <summary>A size in bytes: "812 B", "4.2 KB".</summary>
    public static string Size(long bytes) =>
        bytes < 1024 ? FormattableString.Invariant($"{bytes} B")
        : FormattableString.Invariant($"{bytes / 1024.0:0.#} KB");

    /// <summary>A live race's state, for people.</summary>
    public static string State(string state) => state switch
    {
        "allocating" => "Starting a server",
        "loading" => "Loading",
        "racing" => "Riding",
        "done" => "Finishing",
        _ => state,
    };

    /// <summary>A rider's build is one the hub no longer accepts (shown amber).</summary>
    public static bool OffBuild(string build, HubStatus? status) =>
        status is { BuildsAny: false } && build.Length > 0 && status.Builds.All(b => b.Id != build);

    /// <summary>Where an account is now: "In an event", "In a lobby", "In the hub" or "Signed out".</summary>
    public static string Where(bool signedIn, bool racing, string? lobby) =>
        racing ? "In an event" : lobby is not null ? "In a lobby" : signedIn ? "In the hub" : "Signed out";

    /// <summary>A day: "11 Dec 2026".</summary>
    public static string Day(DateTimeOffset at) =>
        at.ToUniversalTime().ToString("d MMM yyyy", CultureInfo.InvariantCulture);

    /// <summary>An audit row's result, for people.</summary>
    public static string Result(string result) => result switch
    {
        "ok" => "Done",
        "denied" => "Refused: no permission",
        "unreachable" => "The game server didn't answer",
        "failed" => "Not saved",
        "denied: staff account" => "Refused: a staff member's account",
        "denied: root account" => "Refused: the root admin's account",
        "denied: own account" => "Refused: their own account",
        "denied: unreachable" => "Refused: the game server didn't answer",
        _ => "Refused (" + result + ")",
    };
}

/// <summary>Round WB3c: words for crash reports.</summary>
public static class CrashText
{
    /// <summary>Whose report: the rider's name, "Deleted rider", or "account N" when it has no name.</summary>
    public static string Rider(string name, bool deleted, long accountId) =>
        deleted ? "Deleted rider" : name.Length > 0 ? name
        : accountId > 0 ? FormattableString.Invariant($"account {accountId}") : "-";
}
