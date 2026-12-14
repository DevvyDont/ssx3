using Microsoft.Data.Sqlite;

namespace Ssx3Web.Data;

/// <summary>A rider's request to delete their account [web.db deletion_requests].</summary>
public sealed record DeletionRequest(long Id, long AccountId, string Name, DateTimeOffset RequestedAt, string State,
    DateTimeOffset? HandledAt, long? HandledBy, string Note)
{
    /// <summary>Still waiting for an admin.</summary>
    public bool Open => State == DeletionStore.Open;
}

/// <summary>
/// Round WB7a (WEB.md 4 "/account", Q-WEB8, admin-executed during the alpha): web.db's <c>deletion_requests</c>. The
/// rider asks on /account (or withdraws while it is open); an admin deletes the account on the game server (then
/// <see cref="AccountDeletedAsync"/> erases the site's own data about it) or closes the request with a reason.
/// </summary>
public sealed class DeletionStore(WebDb db, TimeProvider time)
{
    /// <summary>The states.</summary>
    public const string Open = "open", Withdrawn = "withdrawn", Done = "done", Closed = "closed";

    private const string Columns = "id, account_id, name, requested_at, state, handled_at, handled_by, note";

    /// <summary><paramref name="accountId"/>'s open request, or null.</summary>
    public async Task<DeletionRequest?> OpenForAsync(long accountId, CancellationToken cancel = default) =>
        (await ReadAsync($"SELECT {Columns} FROM deletion_requests WHERE account_id = $a AND state = 'open';",
            cancel, ("$a", accountId))).FirstOrDefault();

    /// <summary>Every request of <paramref name="accountId"/>'s, the newest first (its data export).</summary>
    public Task<List<DeletionRequest>> ForAccountAsync(long accountId, CancellationToken cancel = default) =>
        ReadAsync($"SELECT {Columns} FROM deletion_requests WHERE account_id = $a ORDER BY id DESC;", cancel,
            ("$a", accountId));

    /// <summary>The open requests, the oldest first.</summary>
    public Task<List<DeletionRequest>> OpenListAsync(CancellationToken cancel = default) =>
        ReadAsync($"SELECT {Columns} FROM deletion_requests WHERE state = 'open' ORDER BY id;", cancel);

    /// <summary>The latest <paramref name="limit"/> handled requests (done, closed or withdrawn), the newest first.</summary>
    public Task<List<DeletionRequest>> HandledAsync(int limit, CancellationToken cancel = default) =>
        ReadAsync($"SELECT {Columns} FROM deletion_requests WHERE state <> 'open' ORDER BY handled_at DESC, id DESC LIMIT $n;",
            cancel, ("$n", Math.Clamp(limit, 1, 200)));

    /// <summary>One request, or null.</summary>
    public async Task<DeletionRequest?> GetAsync(long id, CancellationToken cancel = default) =>
        (await ReadAsync($"SELECT {Columns} FROM deletion_requests WHERE id = $id;", cancel, ("$id", id))).FirstOrDefault();

    /// <summary><paramref name="accountId"/> asks to be deleted; an open request already there is returned as is.</summary>
    public async Task<DeletionRequest> RequestAsync(long accountId, string name, CancellationToken cancel = default)
    {
        await using var connection = await db.OpenAsync(cancel);
        await using (var insert = connection.CreateCommand())
        {
            insert.CommandText = """
                INSERT INTO deletion_requests (account_id, name, requested_at, state) VALUES ($a, $name, $now, 'open')
                ON CONFLICT (account_id) WHERE state = 'open' DO NOTHING;
                """;
            insert.Parameters.AddWithValue("$a", accountId);
            insert.Parameters.AddWithValue("$name", name.Length > 40 ? name[..40] : name);
            insert.Parameters.AddWithValue("$now", DbTime.Write(time.GetUtcNow()));
            await insert.ExecuteNonQueryAsync(cancel);
        }
        return (await OpenForAsync(accountId, cancel))!;
    }

    /// <summary>The rider withdraws their open request; false when there was none.</summary>
    public async Task<bool> WithdrawAsync(long accountId, CancellationToken cancel = default) =>
        await ExecuteAsync("""
            UPDATE deletion_requests SET state = 'withdrawn', handled_at = $now
            WHERE account_id = $a AND state = 'open';
            """, cancel, ("$a", accountId), ("$now", DbTime.Write(time.GetUtcNow()))) > 0;

    /// <summary>An admin closes an open request without deleting the account, with <paramref name="note"/> (why).
    /// Throws when it isn't open (another admin handled it first).</summary>
    public async Task<DeletionRequest> CloseAsync(long id, long by, string note, CancellationToken cancel = default)
    {
        var changed = await ExecuteAsync("""
            UPDATE deletion_requests SET state = 'closed', handled_at = $now, handled_by = $by, note = $note
            WHERE id = $id AND state = 'open';
            """, cancel, ("$id", id), ("$by", by), ("$note", note.Length > 200 ? note[..200] : note),
            ("$now", DbTime.Write(time.GetUtcNow())));
        return changed > 0 ? (await GetAsync(id, cancel))!
            : throw new ArgumentException("that request isn't open any more.", nameof(id));
    }

    /// <summary>
    /// <paramref name="accountId"/> was deleted on the game server (by <paramref name="by"/>): its open request is done,
    /// and the site's own data about it goes: the name on its requests, its profile setting, its download counts, any
    /// staff role and its website sign-ins (round WB7c). The audit log keeps what staff did (append-only; the privacy page says so).
    /// Returns whether an open request was there.
    /// </summary>
    public async Task<bool> AccountDeletedAsync(long accountId, long by, CancellationToken cancel = default)
    {
        await using var connection = await db.OpenAsync(cancel);
        await using var transaction = (SqliteTransaction)await connection.BeginTransactionAsync(cancel);
        int done;
        await using (var update = connection.CreateCommand())
        {
            update.Transaction = transaction;
            update.CommandText = """
                UPDATE deletion_requests SET state = 'done', handled_at = $now, handled_by = $by
                WHERE account_id = $a AND state = 'open';
                """;
            update.Parameters.AddWithValue("$a", accountId);
            update.Parameters.AddWithValue("$by", by);
            update.Parameters.AddWithValue("$now", DbTime.Write(time.GetUtcNow()));
            done = await update.ExecuteNonQueryAsync(cancel);
        }
        await using (var erase = connection.CreateCommand())
        {
            erase.Transaction = transaction;
            erase.CommandText = """
                UPDATE deletion_requests SET name = '' WHERE account_id = $a;
                DELETE FROM profile_prefs WHERE account_id = $a;
                DELETE FROM downloads WHERE account_id = $a;
                DELETE FROM staff_permissions WHERE account_id = $a;
                DELETE FROM staff WHERE account_id = $a;
                DELETE FROM web_sessions WHERE account_id = $a;
                DELETE FROM download_links WHERE account_id = $a;
                DELETE FROM link_codes WHERE account_id = $a;
                """;
            erase.Parameters.AddWithValue("$a", accountId);
            await erase.ExecuteNonQueryAsync(cancel);
        }
        await transaction.CommitAsync(cancel);
        return done > 0;
    }

    private async Task<int> ExecuteAsync(string sql, CancellationToken cancel, params (string Name, object Value)[] args)
    {
        await using var connection = await db.OpenAsync(cancel);
        await using var command = connection.CreateCommand();
        command.CommandText = sql;
        foreach (var (name, value) in args)
        {
            command.Parameters.AddWithValue(name, value);
        }
        return await command.ExecuteNonQueryAsync(cancel);
    }

    private async Task<List<DeletionRequest>> ReadAsync(string sql, CancellationToken cancel,
        params (string Name, object Value)[] args)
    {
        await using var connection = await db.OpenAsync(cancel);
        await using var command = connection.CreateCommand();
        command.CommandText = sql;
        foreach (var (name, value) in args)
        {
            command.Parameters.AddWithValue(name, value);
        }
        var list = new List<DeletionRequest>();
        await using var rows = await command.ExecuteReaderAsync(cancel);
        while (await rows.ReadAsync(cancel))
        {
            list.Add(new DeletionRequest(rows.GetInt64(0), rows.GetInt64(1), rows.GetString(2),
                DbTime.Read(rows.GetString(3)), rows.GetString(4),
                rows.IsDBNull(5) ? null : DbTime.Read(rows.GetString(5)),
                rows.IsDBNull(6) ? null : rows.GetInt64(6), rows.GetString(7)));
        }
        return list;
    }
}
