using System.Globalization;
using Ssx3Web.Components.Hub;
using Ssx3Web.Hub;

namespace Ssx3Web.Components.Site;

/// <summary>Round WB1 (WEB.md 5 "Status"): how the hub's state reads on the site.</summary>
internal static class StatusText
{
    /// <summary>The chip's colour.</summary>
    internal static HubChipTone Tone(HubState state) => state switch
    {
        HubState.Online => HubChipTone.Good,
        HubState.Maintenance => HubChipTone.Warn,
        _ => HubChipTone.Bad,
    };

    /// <summary>The header's decorative ping bars.</summary>
    internal static int Bars(HubState state) => state switch
    {
        HubState.Online => 4,
        HubState.Maintenance => 2,
        _ => 0,
    };

    /// <summary>The chip's word.</summary>
    internal static string Word(HubState state) => state switch
    {
        HubState.Online => "Online",
        HubState.Maintenance => "Maintenance",
        _ => "Unreachable",
    };

    /// <summary>The maintenance message, or a plain one when the hub gave none.</summary>
    internal static string Maintenance(HubStatus status) => status.Maintenance.Message is { Length: > 0 } message
        ? message
        : "The game server is in maintenance.";

    /// <summary>The client builds the hub accepts, by their labels.</summary>
    internal static string Builds(HubStatus status) => status.BuildsAny
        ? "Any build (a test server)"
        : status.Builds.Count == 0 ? "None" : string.Join(", ", status.Builds.Select(b => b.Label));

    /// <summary>When the site asked: a time in UTC, for "Checked at".</summary>
    internal static string Checked(DateTimeOffset at) =>
        at.UtcDateTime.ToString("HH:mm:ss", CultureInfo.InvariantCulture) + " UTC";
}
