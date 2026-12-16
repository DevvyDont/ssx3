using System.Text.Json.Nodes;

namespace Ssx3Web.Data;

/// <summary>
/// Round WB7a (WEB.md 4 "/account", 5): what web.db keeps about one account, for its data export: the profile setting,
/// download counts, deletion requests, and, for staff, the role, its permissions and what they did in the admin panel
/// (the audit log's rows with them as the actor; the newest <see cref="MaxAudit"/>; their own actions, so nothing they
/// didn't already see). Round LW: the linked PCs (the launcher's DESIGN.md 2.4 item 1: dates only, no key).
/// Round R4: the profile setting is the hub's since 0.9.0 ("Hide my stats", in the hub's part as <c>prefs</c>); the
/// website part lists its old row while web.db still holds one (<c>profile: null</c> once it is gone).
/// </summary>
public sealed class WebExport(ProfileStore profiles, DownloadStore downloads, DeletionStore deletions, StaffStore staff,
    AuditStore audit, SessionStore sessions, LinkStore links, TimeProvider time)
{
    /// <summary>The most audit rows in one export.</summary>
    public const int MaxAudit = 1000;

    /// <summary>The website part of <paramref name="accountId"/>'s export.</summary>
    public async Task<JsonObject> ForAccountAsync(long accountId, CancellationToken cancel = default)
    {
        var role = await staff.GetAsync(accountId, cancel);
        var actions = new JsonArray();
        if (role is not null)
        {
            long? before = null;
            while (actions.Count < MaxAudit)
            {
                var page = await audit.QueryAsync(new AuditQuery(ActorId: accountId, Before: before, Limit: 200), cancel);
                foreach (var row in page)
                {
                    actions.Add(new JsonObject
                    {
                        ["at"] = DbTime.Write(row.At),
                        ["action"] = row.Action,
                        ["target"] = row.Target,
                        ["reason"] = row.Reason,
                        ["detail"] = row.Detail,
                        ["result"] = row.Result,
                    });
                }
                if (page.Count < 200)
                {
                    break;
                }
                before = page[^1].Id;
            }
        }
        return new JsonObject
        {
            ["generated_at"] = DbTime.Write(time.GetUtcNow()),
            ["profile"] = await profiles.OldChoiceAsync(accountId, cancel) is { } old
                ? new JsonObject { ["races_public"] = old } : null,
            ["downloads"] = new JsonArray([.. (await downloads.ForAccountAsync(accountId, cancel)).Select(d =>
                (JsonNode)new JsonObject
                {
                    ["build"] = d.DownloadId,
                    ["count"] = d.Count,
                    ["first_at"] = DbTime.Write(d.FirstAt),
                    ["last_at"] = DbTime.Write(d.LastAt),
                })]),
            ["website_sign_ins"] = new JsonArray([.. (await sessions.ForAccountAsync(accountId, cancel)).Select(x =>
                (JsonNode)new JsonObject
                {
                    ["started_at"] = DbTime.Write(x.Started),
                    ["ended_at"] = x.Ended is { } ended ? DbTime.Write(ended) : null,
                })]),
            ["linked_pcs"] = new JsonArray([.. (await links.ForAccountAsync(accountId, cancel)).Select(l =>
                (JsonNode)new JsonObject
                {
                    ["linked_at"] = DbTime.Write(l.CreatedAt),
                    ["last_used_at"] = l.LastUsedAt is { } used ? DbTime.Write(used) : null,
                    ["ended_at"] = l.EndedAt is { } ended ? DbTime.Write(ended) : null,
                    ["ended_why"] = l.EndedWhy,
                })]),
            ["deletion_requests"] = new JsonArray([.. (await deletions.ForAccountAsync(accountId, cancel)).Select(r =>
                (JsonNode)new JsonObject
                {
                    ["requested_at"] = DbTime.Write(r.RequestedAt),
                    ["state"] = r.State,
                    ["handled_at"] = r.HandledAt is { } at ? DbTime.Write(at) : null,
                    ["note"] = r.Note,
                })]),
            ["staff"] = role is null ? null : new JsonObject
            {
                ["preset"] = role.Preset,
                ["permissions"] = new JsonArray([.. role.Permissions.Order(StringComparer.Ordinal).Select(p => (JsonNode)p)]),
                ["granted_at"] = DbTime.Write(role.GrantedAt),
                ["admin_actions"] = actions,
            },
        };
    }
}
