namespace Ssx3Web.Data;

/// <summary>An audit row to write: who, what, on what, why, what was set, how it ended, and the request id the hub
/// logged.</summary>
public sealed record AuditDraft(
    long ActorId,
    string ActorName,
    string Action,
    string Target,
    string Reason,
    string Detail,
    string Result,
    string RequestId);

/// <summary>An audit row as stored.</summary>
public sealed record AuditEntry(
    long Id,
    DateTimeOffset At,
    long ActorId,
    string ActorName,
    string Action,
    string Target,
    string Reason,
    string Detail,
    string Result,
    string RequestId);

/// <summary>Which audit rows: by actor, by action (an exact name, or a prefix ending in "."), by target, older than
/// <see cref="Before"/> (the previous page's last id), newest first.</summary>
public sealed record AuditQuery(long? ActorId = null, string? Action = null, string? Target = null, long? Before = null,
    int Limit = 50);

/// <summary>
/// Round WB3 (WEB.md 3.7): web.db's <c>audit_log</c>, append-only: this class only inserts and reads, and the
/// database's triggers refuse an UPDATE or a DELETE from anywhere. Every admin write is here and in the hub's log.
/// </summary>
public sealed class AuditStore(WebDb db, TimeProvider time)
{
    /// <summary>The longest text kept in a field (a reason is 200 at most; the rest are shorter).</summary>
    public const int MaxField = 400;

    /// <summary>Writes one row; returns its id.</summary>
    public async Task<long> AppendAsync(AuditDraft draft, CancellationToken cancel = default)
    {
        await using var connection = await db.OpenAsync(cancel);
        await using var command = connection.CreateCommand();
        command.CommandText = """
            INSERT INTO audit_log (at, actor_account_id, actor_name, action, target, reason, detail, result, request_id)
            VALUES ($at, $actor, $name, $action, $target, $reason, $detail, $result, $rid)
            RETURNING id;
            """;
        command.Parameters.AddWithValue("$at", DbTime.Write(time.GetUtcNow()));
        command.Parameters.AddWithValue("$actor", draft.ActorId);
        command.Parameters.AddWithValue("$name", Cap(draft.ActorName));
        command.Parameters.AddWithValue("$action", Cap(draft.Action));
        command.Parameters.AddWithValue("$target", Cap(draft.Target));
        command.Parameters.AddWithValue("$reason", Cap(draft.Reason));
        command.Parameters.AddWithValue("$detail", Cap(draft.Detail));
        command.Parameters.AddWithValue("$result", Cap(draft.Result));
        command.Parameters.AddWithValue("$rid", Cap(draft.RequestId));
        return (long)(await command.ExecuteScalarAsync(cancel))!;
    }

    /// <summary>The rows <paramref name="query"/> selects, newest first.</summary>
    public async Task<IReadOnlyList<AuditEntry>> QueryAsync(AuditQuery query, CancellationToken cancel = default)
    {
        await using var connection = await db.OpenAsync(cancel);
        await using var command = connection.CreateCommand();
        command.CommandText = """
            SELECT id, at, actor_account_id, actor_name, action, target, reason, detail, result, request_id
            FROM audit_log
            WHERE ($actor IS NULL OR actor_account_id = $actor)
              AND ($action IS NULL OR action = $action OR ($prefix IS NOT NULL AND substr(action, 1, length($prefix)) = $prefix))
              AND ($target IS NULL OR target = $target)
              AND ($before IS NULL OR id < $before)
            ORDER BY id DESC
            LIMIT $limit;
            """;
        var action = string.IsNullOrWhiteSpace(query.Action) ? null : query.Action.Trim();
        command.Parameters.AddWithValue("$actor", query.ActorId is { } a ? a : DBNull.Value);
        command.Parameters.AddWithValue("$action", action is null ? DBNull.Value : action);
        command.Parameters.AddWithValue("$prefix",
            action is not null && action.EndsWith('.') ? action : DBNull.Value);
        command.Parameters.AddWithValue("$target",
            string.IsNullOrWhiteSpace(query.Target) ? DBNull.Value : query.Target.Trim());
        command.Parameters.AddWithValue("$before", query.Before is { } b ? b : DBNull.Value);
        command.Parameters.AddWithValue("$limit", Math.Clamp(query.Limit, 1, 200));
        var rows = new List<AuditEntry>();
        await using var reader = await command.ExecuteReaderAsync(cancel);
        while (await reader.ReadAsync(cancel))
        {
            rows.Add(new AuditEntry(reader.GetInt64(0), DbTime.Read(reader.GetString(1)), reader.GetInt64(2),
                reader.GetString(3), reader.GetString(4), reader.GetString(5), reader.GetString(6),
                reader.GetString(7), reader.GetString(8), reader.GetString(9)));
        }
        return rows;
    }

    private static string Cap(string text) => text.Length <= MaxField ? text : text[..MaxField];
}
