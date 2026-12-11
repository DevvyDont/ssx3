using System.Globalization;
using Ssx3Web.Hub;

namespace Ssx3Web.Components.Pages.Account;

/// <summary>Round WB2: the account page's words for dates and the rename cooldown (UTC, as the hub keeps them).
/// </summary>
public static class AccountText
{
    /// <summary>A day, such as "11 Dec 2026".</summary>
    public static string Date(DateTimeOffset at) =>
        at.UtcDateTime.ToString("d MMM yyyy", CultureInfo.InvariantCulture);

    /// <summary>When the rider may rename: now, or the day the cooldown ends.</summary>
    public static string Cooldown(DateTimeOffset? until, DateTimeOffset? now = null) =>
        until is { } u && u > (now ?? DateTimeOffset.UtcNow)
            ? "You can change your name again on " + Date(u) + "."
            : "You can change your name now. After a change, the next one waits a while.";

    /// <summary>A device's sign-out button's accessible name: which device, and since when.</summary>
    public static string SignOutLabel(HubFamily family) => family.CreatedAt is { } since
        ? "Sign out " + family.Device + ", signed in " + Date(since)
        : "Sign out " + family.Device + ", last used " + Date(family.LastUsedAt);

    /// <summary>A device's line under its name: since when (when the hub kept it) and its last use.</summary>
    public static string DeviceLine(HubFamily family) => family.CreatedAt is { } since
        ? "Signed in " + Date(since) + " · last used " + Date(family.LastUsedAt)
        : "Last used " + Date(family.LastUsedAt);
}
