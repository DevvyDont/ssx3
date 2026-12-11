using Microsoft.Data.Sqlite;
using Ssx3Web.Admin;

namespace Ssx3Web.Data;

/// <summary>One staff member: their preset and permissions, who made the last change and when.</summary>
public sealed record StaffEntry(
    long AccountId,
    string Preset,
    IReadOnlySet<string> Permissions,
    long GrantedBy,
    DateTimeOffset GrantedAt,
    DateTimeOffset UpdatedAt);

/// <summary>
/// Round WB3 (WEB.md 3.7): web.db's <c>staff</c> and <c>staff_permissions</c>. The root admin is never here (the box's
/// configuration names them), and callers make sure only the root admin changes these (AdminActions).
/// </summary>
public sealed class StaffStore(WebDb db, TimeProvider time)
{
    /// <summary>One account's entry, or null when it isn't staff.</summary>
    public async Task<StaffEntry?> GetAsync(long accountId, CancellationToken cancel = default)
    {
        await using var connection = await db.OpenAsync(cancel);
        var entries = await ReadAsync(connection, accountId, cancel);
        return entries.Count == 0 ? null : entries[0];
    }

    /// <summary>Every staff member, by account id.</summary>
    public async Task<IReadOnlyList<StaffEntry>> ListAsync(CancellationToken cancel = default)
    {
        await using var connection = await db.OpenAsync(cancel);
        return await ReadAsync(connection, null, cancel);
    }

    /// <summary>Makes <paramref name="accountId"/> staff with exactly <paramref name="permissions"/> (all known),
    /// or replaces their set; the preset is the one the set matches. Returns the entry as stored.</summary>
    public async Task<StaffEntry> SetAsync(long accountId, IEnumerable<string> permissions, long by,
        CancellationToken cancel = default)
    {
        var set = new HashSet<string>(permissions, StringComparer.Ordinal);
        if (set.Count == 0 || set.Any(p => !Admin.Permissions.IsKnown(p)))
        {
            throw new ArgumentException("A staff member needs one or more known permissions.", nameof(permissions));
        }
        var now = DbTime.Write(time.GetUtcNow());
        await using var connection = await db.OpenAsync(cancel);
        await using (var transaction = (SqliteTransaction)await connection.BeginTransactionAsync(cancel))
        {
            await using (var upsert = connection.CreateCommand())
            {
                upsert.Transaction = transaction;
                upsert.CommandText = """
                    INSERT INTO staff (account_id, preset, granted_by, granted_at, updated_at)
                    VALUES ($id, $preset, $by, $now, $now)
                    ON CONFLICT (account_id) DO UPDATE SET
                        preset = excluded.preset, granted_by = excluded.granted_by, updated_at = excluded.updated_at;
                    DELETE FROM staff_permissions WHERE account_id = $id;
                    """;
                upsert.Parameters.AddWithValue("$id", accountId);
                upsert.Parameters.AddWithValue("$preset", Admin.Permissions.PresetOf(set));
                upsert.Parameters.AddWithValue("$by", by);
                upsert.Parameters.AddWithValue("$now", now);
                await upsert.ExecuteNonQueryAsync(cancel);
            }
            foreach (var permission in set.Order(StringComparer.Ordinal))
            {
                await using var insert = connection.CreateCommand();
                insert.Transaction = transaction;
                insert.CommandText = "INSERT INTO staff_permissions (account_id, permission) VALUES ($id, $p);";
                insert.Parameters.AddWithValue("$id", accountId);
                insert.Parameters.AddWithValue("$p", permission);
                await insert.ExecuteNonQueryAsync(cancel);
            }
            await transaction.CommitAsync(cancel);
        }
        return (await ReadAsync(connection, accountId, cancel))[0];
    }

    /// <summary>Removes <paramref name="accountId"/> from staff; false when it wasn't.</summary>
    public async Task<bool> RemoveAsync(long accountId, CancellationToken cancel = default)
    {
        await using var connection = await db.OpenAsync(cancel);
        await using var command = connection.CreateCommand();
        command.CommandText = "DELETE FROM staff WHERE account_id = $id;";
        command.Parameters.AddWithValue("$id", accountId);
        return await command.ExecuteNonQueryAsync(cancel) > 0;
    }

    private static async Task<List<StaffEntry>> ReadAsync(SqliteConnection connection, long? only,
        CancellationToken cancel)
    {
        await using var command = connection.CreateCommand();
        command.CommandText = """
            SELECT s.account_id, s.preset, s.granted_by, s.granted_at, s.updated_at, p.permission
            FROM staff s LEFT JOIN staff_permissions p ON p.account_id = s.account_id
            WHERE $id IS NULL OR s.account_id = $id
            ORDER BY s.account_id, p.permission;
            """;
        command.Parameters.AddWithValue("$id", only is { } id ? id : DBNull.Value);
        var entries = new List<StaffEntry>();
        await using var reader = await command.ExecuteReaderAsync(cancel);
        HashSet<string>? permissions = null;
        while (await reader.ReadAsync(cancel))
        {
            var accountId = reader.GetInt64(0);
            if (entries.Count == 0 || entries[^1].AccountId != accountId)
            {
                permissions = new HashSet<string>(StringComparer.Ordinal);
                entries.Add(new StaffEntry(accountId, reader.GetString(1), permissions, reader.GetInt64(2),
                    DbTime.Read(reader.GetString(3)), DbTime.Read(reader.GetString(4))));
            }
            if (!reader.IsDBNull(5))
            {
                permissions!.Add(reader.GetString(5));
            }
        }
        return entries;
    }
}
