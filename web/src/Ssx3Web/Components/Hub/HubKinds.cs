namespace Ssx3Web.Components.Hub;

/// <summary>Round WB0 (WEB.md 6.3): the chamfer's cut: L 20px, M 16px, S 14px.</summary>
public enum HubCut
{
    L,
    M,
    S,
}

/// <summary>Round WB0 (WEB.md 6.5): primary (the plate's orange) or secondary (glass).</summary>
public enum HubButtonKind
{
    Primary,
    Secondary,
}

/// <summary>Round WB0 (WEB.md 6.5): the hub's badges.</summary>
public enum HubBadgeKind
{
    You,
    Host,
    Ai,
    Auto,
    Now,
}

/// <summary>Round WB0 (WEB.md 6.5): a dialog's or toast's tone: none, violet (network) or red (error).</summary>
public enum HubTone
{
    Normal,
    Network,
    Error,
}

/// <summary>Round WB1 (WEB.md 5 "Status"): a state chip's colour.</summary>
public enum HubChipTone
{
    Plain,
    Good,
    Warn,
    Bad,
}

/// <summary>Round WB0 (WEB.md 6.5): one tab of <see cref="HubTabs"/>: a link to a filtered URL.</summary>
public sealed record HubTab(string Text, string Href, bool Active = false);

/// <summary>Round WB0: the CSS class fragments of the enums.</summary>
internal static class HubCss
{
    internal static string Cut(HubCut cut) => cut switch
    {
        HubCut.L => "hub-cut-l",
        HubCut.M => "hub-cut-m",
        _ => "hub-cut-s",
    };

    internal static string Tone(HubTone tone) => tone switch
    {
        HubTone.Network => "network",
        HubTone.Error => "error",
        _ => "normal",
    };

    /// <summary>A unique id for aria-labelledby, per rendered component.</summary>
    internal static string NewId(string prefix) => $"{prefix}-{Guid.NewGuid():N}"[..(prefix.Length + 9)];
}
