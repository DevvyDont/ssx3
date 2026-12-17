namespace Ssx3Web.Admin;

/// <summary>One permission: its name in web.db, its label in the staff page, and what it allows.</summary>
public sealed record PermissionInfo(string Name, string Label, string Allows);

/// <summary>
/// Round WB3 (WEB.md 3.7, 4 "Admin capabilities by role"): what staff may do, one permission per kind of action. Roles
/// are presets of these; the root admin can tune any staff member's set (the preset becomes custom). Managing staff
/// is not among them: only the root admin does it, so no one can be given it.
/// </summary>
public static class Permissions
{
    /// <summary>See the account list and an account's detail, without Discord ids.</summary>
    public const string AccountsView = "accounts.view";

    /// <summary>See Discord ids and names.</summary>
    public const string AccountsDiscord = "accounts.discord";

    /// <summary>Kick an account from the hub.</summary>
    public const string AccountsKick = "accounts.kick";

    /// <summary>Ban and unban.</summary>
    public const string AccountsBan = "accounts.ban";

    /// <summary>Sign an account's devices out.</summary>
    public const string AccountsRevoke = "accounts.revoke";

    /// <summary>Rename an account (past the name rules' cooldown).</summary>
    public const string AccountsRename = "accounts.rename";

    /// <summary>Delete an account.</summary>
    public const string AccountsDelete = "accounts.delete";

    /// <summary>Make, list and withdraw invites.</summary>
    public const string Invites = "invites";

    /// <summary>Maintenance on and off (the kill switch's level 1).</summary>
    public const string Maintenance = "maintenance";

    /// <summary>See live and past races.</summary>
    public const string RacesView = "races.view";

    /// <summary>End a race, or all of them.</summary>
    public const string RacesEnd = "races.end";

    /// <summary>Read crash reports.</summary>
    public const string Crashes = "crashes";

    /// <summary>Remove and restore runs on the boards (WB5); round RP4: and matches' replays.</summary>
    public const string RunsModerate = "runs.moderate";

    /// <summary>Write and publish news (WB6).</summary>
    public const string News = "news";

    /// <summary>Read the audit log.</summary>
    public const string AuditView = "audit.view";

    /// <summary>Every permission, in the staff page's order.</summary>
    public static readonly IReadOnlyList<PermissionInfo> All =
    [
        new(AccountsView, "View accounts", "The account list and detail, without Discord ids."),
        new(AccountsDiscord, "Discord ids", "Discord ids and names in the account list."),
        new(AccountsKick, "Kick", "Disconnect an account from the hub."),
        new(AccountsBan, "Ban and unban", "Ban an account (it is signed out) and lift a ban."),
        new(AccountsRevoke, "Sign out devices", "Sign every device of an account out."),
        new(AccountsRename, "Rename", "Change an account's rider name."),
        new(AccountsDelete, "Delete accounts", "Delete an account; its runs stay as Deleted rider."),
        new(Invites, "Invites", "Make, list and withdraw invites."),
        new(Maintenance, "Maintenance", "Turn maintenance on and off for everyone."),
        new(RacesView, "View events", "Live and past events."),
        new(RacesEnd, "End events", "End an event, or every event under way."),
        new(Crashes, "Crash reports", "Read crash reports."),
        new(RunsModerate, "Moderate boards", "Remove and restore runs on the boards, and replays."),
        new(News, "News", "Write and publish news."),
        new(AuditView, "Audit log", "Read the audit log."),
    ];

    /// <summary>The moderator preset (WEB.md 4).</summary>
    public static readonly IReadOnlySet<string> Moderator = new HashSet<string>(StringComparer.Ordinal)
    {
        AccountsView, AccountsKick, AccountsBan, AccountsRevoke, RacesView, RunsModerate,
    };

    /// <summary>The admin preset: every permission.</summary>
    public static readonly IReadOnlySet<string> Admin =
        new HashSet<string>(All.Select(p => p.Name), StringComparer.Ordinal);

    /// <summary>A name this site knows.</summary>
    public static bool IsKnown(string name) => Admin.Contains(name);

    /// <summary>The preset a set matches: moderator, admin, or custom.</summary>
    public static string PresetOf(IReadOnlySet<string> set) =>
        set.SetEquals(Admin) ? Presets.Admin : set.SetEquals(Moderator) ? Presets.Moderator : Presets.Custom;

    /// <summary>A preset's permissions (custom: none).</summary>
    public static IReadOnlySet<string> Of(string preset) => preset switch
    {
        Presets.Admin => Admin,
        Presets.Moderator => Moderator,
        _ => new HashSet<string>(StringComparer.Ordinal),
    };
}

/// <summary>Round WB3: the presets' names, as web.db stores them.</summary>
public static class Presets
{
    /// <summary>The moderator preset.</summary>
    public const string Moderator = "moderator";

    /// <summary>The admin preset.</summary>
    public const string Admin = "admin";

    /// <summary>Tuned by the root admin.</summary>
    public const string Custom = "custom";

    /// <summary>A preset's label.</summary>
    public static string Label(string preset) => preset switch
    {
        Admin => "Admin",
        Moderator => "Moderator",
        _ => "Staff (custom)",
    };
}
