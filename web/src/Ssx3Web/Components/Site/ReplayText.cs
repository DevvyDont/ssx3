using System.Text.RegularExpressions;
using Ssx3Web.Hub;

namespace Ssx3Web.Components.Site;

/// <summary>
/// Round RP4 (REPLAYS.md 4.1, 7, 13; WEB.md 6.16): a match's replay code in words. The hub's code is 8 characters of
/// its code alphabet (A-Z and 2-9 without I, L, O, 0, 1), sent bare ("4CN7SPTU") and shown in two groups
/// ("4CN7-SPTU"), as the game's keyboard takes it. A value that isn't one shows nothing.
/// </summary>
public static partial class ReplayText
{
    /// <summary>The code as the site shows and copies it (ABCD-EFGH), or null for none or a malformed one. The game
    /// takes it in any case, with or without the dash.</summary>
    public static string? Show(string? code) =>
        code is { Length: 8 } c && Code().IsMatch(c) ? string.Concat(c.AsSpan(0, 4), "-", c.AsSpan(4)) : null;

    /// <summary>"Changed in 0.9.3" when the current release no longer plays the replay (the release check's
    /// verdict), else null.</summary>
    public static string? Changed(HubReplayAdmin? info) =>
        info is { Plays: false, ChangedIn: { Length: > 0 } version } ? "Changed in " + version : null;

    /// <summary>A replay's state for the admin's race page.</summary>
    public static string State(string state) => state switch
    {
        "ready" => "Ready",
        "saving" => "Saving",
        "removed" => "Removed",
        _ => state,
    };

    /// <summary>Whether the current release plays it, for the admin's race page.</summary>
    public static string Plays(HubReplayAdmin info) => info switch
    {
        { Plays: true } => "Yes",
        { Plays: false, ChangedTick: { } tick } => FormattableString.Invariant(
            $"No: changed in {info.ChangedIn ?? "a later build"} at race tick {tick}"),
        { Plays: false } => $"No: changed in {info.ChangedIn ?? "a later build"}",
        _ => "Not checked",
    };

    [GeneratedRegex("^[A-HJKMNP-Z2-9]{8}$")]
    private static partial Regex Code();
}
