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
public sealed record AdminAction(string Name, string? Permission, bool Destructive);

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
}

/// <summary>
/// Round WB3 (WEB.md 3.7): the one path for every admin write. In order: the permission, read from web.db now; for a
/// destructive action, a sign-in younger than the step-up window; a reason of 1-200 characters; then the write, with
/// the actor, the reason and a fresh request id; then the audit row with how it ended and the same request id. A
/// refusal for a missing permission is audited too (the panel never offers it, so one means a stale page or a
/// forged call).
/// </summary>
public sealed partial class AdminActions(StaffAccess access, AuditStore audit, TimeProvider time,
    IOptions<AdminOptions> options, ILogger<AdminActions> log)
{
    /// <summary>The longest reason (the hub's limit for X-Reason).</summary>
    public const int MaxReason = 200;

    /// <summary>The user's sign-in is fresh enough for a destructive action.</summary>
    public bool IsFresh(ClaimsPrincipal user) =>
        user.SignedInAt() is { } at && time.GetUtcNow() - at <= options.Value.StepUpWindow;

    /// <summary>A reason the hub takes: 1-200 characters once trimmed, no control characters; else null.</summary>
    public static string? CleanReason(string? reason) =>
        reason?.Trim() is { Length: > 0 and <= MaxReason } r && !r.Any(char.IsControl) ? r : null;

    /// <summary>A write to the hub: <paramref name="write"/> gets the headers to send.</summary>
    public async Task<AdminResult<T>> RunAsync<T>(ClaimsPrincipal user, AdminAction action, string target,
        string? reason, Func<HubWrite, CancellationToken, Task<HubResult<T>>> write, CancellationToken cancel,
        string detail = "")
    {
        var (view, clean, refused) = await CheckAsync<T>(user, action, target, reason, detail, cancel);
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
        return new(AdminOutcome.Ok, result.Value, audited ? null : NotAudited, rid);
    }

    /// <summary>A change to web.db (staff): <paramref name="change"/> gets the actor's account id.</summary>
    public async Task<AdminResult<T>> RunLocalAsync<T>(ClaimsPrincipal user, AdminAction action, string target,
        string? reason, Func<long, CancellationToken, Task<T>> change, CancellationToken cancel, string detail = "")
    {
        var (view, clean, refused) = await CheckAsync<T>(user, action, target, reason, detail, cancel);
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
        return new(AdminOutcome.Ok, value, audited ? null : NotAudited, rid);
    }

    private const string NotAudited = "Done, but the audit log couldn't be written: check the website's log.";

    private async Task<(StaffView View, string? Reason, AdminResult<T>? Refused)> CheckAsync<T>(ClaimsPrincipal user,
        AdminAction action, string target, string? reason, string detail, CancellationToken cancel)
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

    private static string NewRequestId() => "web-" + Guid.NewGuid().ToString("N");

    [LoggerMessage(Level = LogLevel.Critical, Message = "audit: {Action} ({RequestId}) not written to web.db")]
    private partial void LogAuditFailed(Exception e, string action, string requestId);
}
