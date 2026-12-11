using System.Globalization;
using Ssx3Web.Hub;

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

    /// <summary>A live race's event: "Race", "Slopestyle · Jam".</summary>
    public static string Event(HubLiveRace race) =>
        race.Format is { Length: > 0 } format
            ? race.EventName + " · " + CultureInfo.InvariantCulture.TextInfo.ToTitleCase(format)
            : race.EventName;

    /// <summary>A live race's state, for people.</summary>
    public static string State(string state) => state switch
    {
        "allocating" => "Starting a server",
        "loading" => "Loading",
        "racing" => "Racing",
        "done" => "Finishing",
        _ => state,
    };

    /// <summary>A rider's build is one the hub no longer accepts (shown amber).</summary>
    public static bool OffBuild(string build, HubStatus? status) =>
        status is { BuildsAny: false } && build.Length > 0 && status.Builds.All(b => b.Id != build);

    /// <summary>An audit row's result, for people.</summary>
    public static string Result(string result) => result switch
    {
        "ok" => "Done",
        "denied" => "Refused: no permission",
        "unreachable" => "The game server didn't answer",
        "failed" => "Not saved",
        _ => "Refused (" + result + ")",
    };
}
