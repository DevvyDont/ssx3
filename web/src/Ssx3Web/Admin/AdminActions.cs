using System.Security.Claims;
using Microsoft.Extensions.Options;
using Ssx3Web.Account;
using Ssx3Web.Data;
using Ssx3Web.Hub;

namespace Ssx3Web.Admin;

/// <summary>
/// One kind of admin write: its audit name, the permission it needs (null: the root admin only), and whether it is
/// destructive (step-up: a fresh sign-in; WEB.md 3.6).
/// </summary>
public sealed record AdminAction(string Name, string? Permission, bool Destructive, bool NeverOwn = false);

/// <summary>Round WB3: the admin writes the panel can make.</summary>
public static class AdminCatalog
{
    /// <summary>Maintenance on, with its message.</summary>
    public static readonly AdminAction MaintenanceOn = new("maintenance.on", Permissions.Maintenance, true);

    /// <summary>Maintenance off.</summary>
    public static readonly AdminAction MaintenanceOff = new("maintenance.off", Permissions.Maintenance, true);

    /// <summary>Add a staff member or change their permissions.</summary>
    public static readonly AdminAction StaffSet = new("staff.set", null, true);

    /// <summary>Remove a staff member.</summary>
    public static readonly AdminAction StaffRemove = new("staff.remove", null, true);

    // Round WB3b: accounts and invites. Destructive (step-up): ban, a Discord id's ban, delete (WEB.md 3.6).

    /// <summary>Kick an account from the hub (its game goes back to the sign-in).</summary>
    public static readonly AdminAction AccountKick = new("accounts.kick", Permissions.AccountsKick, false);

    /// <summary>Sign out every device of an account.</summary>
    public static readonly AdminAction AccountRevoke = new("accounts.revoke", Permissions.AccountsRevoke, false);

    /// <summary>Sign out one device of an account.</summary>
    public static readonly AdminAction AccountSignOutDevice =
        new("accounts.device", Permissions.AccountsRevoke, false);

    /// <summary>Ban an account (and sign it out).</summary>
    public static readonly AdminAction AccountBan = new("accounts.ban", Permissions.AccountsBan, true);

    /// <summary>Unban an account.</summary>
    public static readonly AdminAction AccountUnban = new("accounts.unban", Permissions.AccountsBan, false);

    /// <summary>Ban a Discord id with no account yet.</summary>
    public static readonly AdminAction DiscordBan = new("accounts.discord-ban", Permissions.AccountsBan, true);

    /// <summary>Unban a Discord id.</summary>
    public static readonly AdminAction DiscordUnban = new("accounts.discord-unban", Permissions.AccountsBan, false);

    /// <summary>Rename an account (the hub's rules, no cooldown).</summary>
    public static readonly AdminAction AccountRename = new("accounts.rename", Permissions.AccountsRename, false);

    /// <summary>Delete an account (its runs stay as Deleted rider).</summary>
    public static readonly AdminAction AccountDelete = new("accounts.delete", Permissions.AccountsDelete, true);

    /// <summary>Make an invite (its code is shown once and never kept or logged).</summary>
    public static readonly AdminAction InviteMake = new("invites.make", Permissions.Invites, false);

    /// <summary>Withdraw the unused invites with one note.</summary>
    public static readonly AdminAction InviteWithdraw = new("invites.withdraw", Permissions.Invites, false);

    // Round WB3c: races. Destructive (step-up): ending one, and ending all (WEB.md 3.6).

    /// <summary>End a race under way (its host's End match).</summary>
    public static readonly AdminAction RaceEnd = new("races.end", Permissions.RacesEnd, true);

    /// <summary>End every race under way.</summary>
    public static readonly AdminAction RacesEndAll = new("races.end-all", Permissions.RacesEnd, true);

    // Round WB5c: the boards' moderation. Never on one's own runs (NeverOwn: a moderator doesn't restore a run of theirs
    // that someone removed); reversible, so no fresh sign-in.

    /// <summary>One run off the boards.</summary>
    public static readonly AdminAction RunRemove = new("runs.remove", Permissions.RunsModerate, false, NeverOwn: true);

    /// <summary>One run back on the boards.</summary>
    public static readonly AdminAction RunRestore = new("runs.restore", Permissions.RunsModerate, false, NeverOwn: true);

    /// <summary>Every run of an account off one board or all.</summary>
    public static readonly AdminAction RunsRemoveAccount = new("runs.remove-account", Permissions.RunsModerate, false,
        NeverOwn: true);

    /// <summary>Every run of an account back on one board or all.</summary>
    public static readonly AdminAction RunsRestoreAccount = new("runs.restore-account", Permissions.RunsModerate, false,
        NeverOwn: true);

    // Round RP4 (REPLAYS.md 4.4): a match's replay off and back (its code stops answering; the file stays to its
    // expiry). The boards' moderators do it; reversible, so no fresh sign-in. A replay is a whole match's, not one
    // account's, so there is no own-account guard (the race read names no accounts).

    /// <summary>A replay off: its code answers nothing in the game or on the site.</summary>
    public static readonly AdminAction ReplayRemove = new("replays.remove", Permissions.RunsModerate, false);

    /// <summary>A removed replay back.</summary>
    public static readonly AdminAction ReplayRestore = new("replays.restore", Permissions.RunsModerate, false);

    // Round WB6a: news and patch notes (web.db). Reversible (a post taken down can be published again), so no fresh
    // sign-in; only a post never published can be deleted.

    /// <summary>Write a new post or save one.</summary>
    public static readonly AdminAction NewsSave = new("news.save", Permissions.News, false);

    /// <summary>Publish a post: it shows on /news.</summary>
    public static readonly AdminAction NewsPublish = new("news.publish", Permissions.News, false);

    /// <summary>Take a published post down.</summary>
    public static readonly AdminAction NewsTakeDown = new("news.take-down", Permissions.News, false);

    /// <summary>Delete a post that was never published.</summary>
    public static readonly AdminAction NewsDelete = new("news.delete", Permissions.News, false);

    /// <summary>Close a rider's deletion request without deleting the account (round WB7a).</summary>
    public static readonly AdminAction DeletionClose = new("deletions.close", Permissions.AccountsDelete, false);

    /// <summary>Finish a deletion request whose account is already gone from the game server: the site's own data
    /// about it goes too (round WB7a).</summary>
    public static readonly AdminAction DeletionFinish = new("deletions.finish", Permissions.AccountsDelete, false);

    /// <summary>End one linked PC of an account: its launcher's download key stops working (round LW; the launcher's
    /// DESIGN.md 2.4 item 5). A sign-out of sorts, so the same permission as signing devices out.</summary>
    public static readonly AdminAction LinkEnd = new("accounts.unlink", Permissions.AccountsRevoke, false);
}

/// <summary>How an admin write ended.</summary>
public enum AdminOutcome
{
    /// <summary>Done, and audited.</summary>
    Ok,

    /// <summary>The user lacks the permission (audited as denied).</summary>
    Denied,

    /// <summary>A destructive action with a sign-in older than the step-up window: sign in again first.</summary>
    StepUp,

    /// <summary>The reason is missing, too long, or has control characters.</summary>
    BadReason,

    /// <summary>The hub (or web.db) refused or couldn't be reached (audited with its answer).</summary>
    Failed,
}

/// <summary>An admin write's result; <see cref="Message"/> is for people.</summary>
public sealed record AdminResult<T>(AdminOutcome Outcome, T? Value, string? Message, string? RequestId)
{
    /// <summary>It worked.</summary>
    public bool Ok => Outcome == AdminOutcome.Ok;
}

/// <summary>Round WB3: the admin panel's settings.</summary>
public sealed class AdminOptions
{
    /// <summary>How fresh a sign-in a destructive action needs (WEB.md 3.6: 15 minutes).</summary>
    public TimeSpan StepUpWindow { get; set; } = TimeSpan.FromMinutes(15);

    /// <summary>How often an open panel re-checks its user with the hub (banned, deleted).</summary>
    public TimeSpan CircuitRecheck { get; set; } = TimeSpan.FromMinutes(1);

    /// <summary>The root admin's Discord id (<c>Site:RootAdminDiscordId</c>), whose account only they may act on.
    /// </summary>
    public string? RootAdminDiscordId { get; set; }
}

/// <summary>
/// Round WB3 (WEB.md 3.7): the one path for every admin write. In order: the permission, read from web.db now; for a
/// destructive action, a sign-in younger than the step-up window; a reason of 1-200 characters; then the write, with
/// the actor, the reason and a fresh request id; then the audit row with how it ended and the same request id. A
/// refusal for a missing permission is audited too (the panel never offers it, so one means a stale page or a
/// forged call). Round WB3b: an action on an account (<c>account</c>) is refused, and audited, when the account is a
/// staff member's or the root admin's and the actor isn't the root admin, and when it bans or deletes the actor's own.
/// </summary>
public sealed partial class AdminActions(StaffAccess access, AuditStore audit, StaffStore staff, HubClient hub,
    TimeProvider time, IOptions<AdminOptions> options, ILogger<AdminActions> log,
    Microsoft.AspNetCore.OutputCaching.IOutputCacheStore cache)
{
    /// <summary>The longest reason (the hub's limit for X-Reason).</summary>
    public const int MaxReason = 200;

    /// <summary>The user's sign-in is fresh enough for a destructive action.</summary>
    public bool IsFresh(ClaimsPrincipal user) =>
        user.SignedInAt() is { } at && time.GetUtcNow() - at <= options.Value.StepUpWindow;

    /// <summary>A reason the hub takes: 1-200 characters once trimmed, no control characters; else null.</summary>
    public static string? CleanReason(string? reason) =>
        reason?.Trim() is { Length: > 0 and <= MaxReason } r && !r.Any(char.IsControl) ? r : null;

    /// <summary>A write to the hub: <paramref name="write"/> gets the headers to send. With <paramref name="account"/>
    /// or <paramref name="discord"/>, the account or Discord id it acts on (the staff guard).</summary>
    public async Task<AdminResult<T>> RunAsync<T>(ClaimsPrincipal user, AdminAction action, string target,
        string? reason, Func<HubWrite, CancellationToken, Task<HubResult<T>>> write, CancellationToken cancel,
        string detail = "", long? account = null, string? discord = null)
    {
        var (view, clean, refused) = await CheckAsync<T>(user, action, target, reason, detail, cancel, account,
            discord);
        if (refused is not null)
        {
            return refused;
        }
        var rid = NewRequestId();
        var result = await write(new HubWrite(view.AccountId!.Value, clean!, rid), cancel);
        var text = result.Outcome switch
        {
            HubOutcome.Ok => "ok",
            HubOutcome.Unreachable => "unreachable",
            _ => FormattableString.Invariant($"{result.Status} {result.Error}"),
        };
        var audited = await AuditAsync(view, action, target, clean!, detail, text, rid, cancel);
        if (result.Outcome != HubOutcome.Ok)
        {
            return new(AdminOutcome.Failed, default, result.Message ?? "The game server didn't do it.", rid);
        }
        await cache.EvictHubAsync(CancellationToken.None);       // round WB7b: the public pages show it at once
        return new(AdminOutcome.Ok, result.Value, audited ? null : NotAudited, rid);
    }

    /// <summary>A change to web.db (staff): <paramref name="change"/> gets the actor's account id. With
    /// <paramref name="account"/>, the account it acts on (the staff guard, as <see cref="RunAsync{T}"/>'s).</summary>
    public async Task<AdminResult<T>> RunLocalAsync<T>(ClaimsPrincipal user, AdminAction action, string target,
        string? reason, Func<long, CancellationToken, Task<T>> change, CancellationToken cancel, string detail = "",
        long? account = null)
    {
        var (view, clean, refused) = await CheckAsync<T>(user, action, target, reason, detail, cancel, account);
        if (refused is not null)
        {
            return refused;
        }
        var rid = NewRequestId();
        T value;
        try
        {
            value = await change(view.AccountId!.Value, cancel);
        }
        catch (Exception e) when (e is ArgumentException or Microsoft.Data.Sqlite.SqliteException)
        {
            await AuditAsync(view, action, target, clean!, detail, "failed", rid, cancel);
            return new(AdminOutcome.Failed, default, "The change wasn't saved: " + e.Message, rid);
        }
        var audited = await AuditAsync(view, action, target, clean!, detail, "ok", rid, cancel);
        // Round WB7b: a news change leaves the cached news pages; a deletion request's end, the rider's pages.
        if (action.Name.StartsWith("news.", StringComparison.Ordinal))
        {
            await cache.EvictByTagAsync(SiteCache.NewsTag, CancellationToken.None);
        }
        else if (action.Name.StartsWith("deletions.", StringComparison.Ordinal))
        {
            await cache.EvictHubAsync(CancellationToken.None);
        }
        return new(AdminOutcome.Ok, value, audited ? null : NotAudited, rid);
    }

    private const string NotAudited = "Done, but the audit log couldn't be written: check the website's log.";

    private async Task<(StaffView View, string? Reason, AdminResult<T>? Refused)> CheckAsync<T>(ClaimsPrincipal user,
        AdminAction action, string target, string? reason, string detail, CancellationToken cancel,
        long? account = null, string? discord = null)
    {
        var view = await access.GetAsync(user, cancel);
        var allowed = action.Permission is { } permission ? view.Can(permission) : view.CanManageStaff;
        if (!allowed)
        {
            if (view.AccountId is not null)
            {
                await AuditAsync(view, action, target, CleanReason(reason) ?? "", detail, "denied", NewRequestId(),
                    cancel);
            }
            return (view, null, new(AdminOutcome.Denied, default, "You don't have permission for that.", null));
        }
        if ((account is not null || discord is not null)
            && await GuardAsync(view, action, account, discord, cancel) is { } guard)
        {
            await AuditAsync(view, action, target, CleanReason(reason) ?? "", detail, "denied: " + guard.Audit,
                NewRequestId(), cancel);
            return (view, null, new(AdminOutcome.Denied, default, guard.Message, null));
        }
        if (action.Destructive && !IsFresh(user))
        {
            return (view, null, new(AdminOutcome.StepUp, default,
                "This needs a recent sign-in: confirm with Discord, then try again.", null));
        }
        var clean = CleanReason(reason);
        if (clean is null)
        {
            return (view, null, new(AdminOutcome.BadReason, default,
                "Give a reason of 1 to 200 characters.", null));
        }
        return (view, clean, null);
    }

    private async Task<bool> AuditAsync(StaffView view, AdminAction action, string target, string reason,
        string detail, string result, string rid, CancellationToken cancel)
    {
        try
        {
            await audit.AppendAsync(new AuditDraft(view.AccountId!.Value, view.Name, action.Name, target, reason,
                detail, result, rid), cancel);
            return true;
        }
        catch (Exception e) when (e is Microsoft.Data.Sqlite.SqliteException or IOException)
        {
            LogAuditFailed(e, action.Name, rid);
            return false;
        }
    }

    /// <summary>Why <paramref name="actor"/> may not do <paramref name="action"/> to account <paramref name="account"/>
    /// or Discord id <paramref name="discord"/> (its account, when it has one), or null. Fails closed: when the hub
    /// can't say whose account is whose, only the root admin acts.</summary>
    private async Task<(string Message, string Audit)?> GuardAsync(StaffView actor, AdminAction action, long? account,
        string? discord, CancellationToken cancel)
    {
        if (discord is not null)
        {
            if (discord == options.Value.RootAdminDiscordId)
            {
                return actor.IsRoot ? ("You can't do that to your own account here.", "own account")
                    : ("Only the root admin can do that to the root admin's account.", "root account");
            }
            var owner = await hub.GetByDiscordAsync(discord, cancel);
            if (owner.Outcome != HubOutcome.Ok)
            {
                return actor.IsRoot ? null
                    : ("The game server couldn't be asked whose account this is. Try again.", "unreachable");
            }
            account ??= owner.Value!.Id;
            if (account is null)
            {
                return null;
            }
        }
        var id = account!.Value;
        if (id == actor.AccountId && (action.Destructive || action.NeverOwn))
        {
            return ("You can't do that to your own account here.", "own account");
        }
        if (actor.IsRoot)
        {
            return null;
        }
        if (await staff.GetAsync(id, cancel) is not null)
        {
            return ("Only the root admin can do that to a staff member's account.", "staff account");
        }
        if (options.Value.RootAdminDiscordId is { } root)
        {
            var reply = await hub.GetByDiscordAsync(root, cancel);
            if (reply.Outcome != HubOutcome.Ok)
            {
                return ("The game server couldn't be asked whose account this is. Try again.", "unreachable");
            }
            if (reply.Value!.Id == id)
            {
                return ("Only the root admin can do that to the root admin's account.", "root account");
            }
        }
        return null;
    }

    private static string NewRequestId() => "web-" + Guid.NewGuid().ToString("N");

    [LoggerMessage(Level = LogLevel.Critical, Message = "audit: {Action} ({RequestId}) not written to web.db")]
    private partial void LogAuditFailed(Exception e, string action, string requestId);
}
