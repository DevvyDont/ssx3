using System.Security.Cryptography;

namespace Ssx3Web.Data;

/// <summary>
/// Round WB7c (ASVS V3.3.1, V3.2.1): web.db's <c>web_sessions</c>. Each website sign-in gets a new random id, carried in
/// the session cookie's ticket; every signed-in request (and the admin panel's circuit, each minute) checks it is
/// still live; signing out ends it. Rows older than <see cref="Keep"/> go at the next sign-in.
/// </summary>
public sealed class SessionStore(WebDb db, TimeProvider time)
{
    /// <summary>How long a row is kept: past the cookie's 7-day limit.</summary>
    public static readonly TimeSpan Keep = TimeSpan.FromDays(8);

    /// <summary>A new session for <paramref name="accountId"/>; returns its id.</summary>
    public async Task<string> StartAsync(long accountId, CancellationToken cancel = default)
    {
        var id = Convert.ToHexStringLower(RandomNumberGenerator.GetBytes(16));
        var now = time.GetUtcNow();
        await using var connection = await db.OpenAsync(cancel);
        await using var command = connection.CreateCommand();
        command.CommandText = """
            DELETE FROM web_sessions WHERE created_at < $old;
            INSERT INTO web_sessions (id, account_id, created_at) VALUES ($id, $a, $now);
            """;
        command.Parameters.AddWithValue("$old", DbTime.Write(now - Keep));
        command.Parameters.AddWithValue("$id", id);
        command.Parameters.AddWithValue("$a", accountId);
        command.Parameters.AddWithValue("$now", DbTime.Write(now));
        await command.ExecuteNonQueryAsync(cancel);
        return id;
    }

    /// <summary>Whether session <paramref name="id"/> of <paramref name="accountId"/> is live.</summary>
    public async Task<bool> IsLiveAsync(string? id, long accountId, CancellationToken cancel = default)
    {
        if (id is not { Length: 32 })
        {
            return false;
        }
        await using var connection = await db.OpenAsync(cancel);
        await using var command = connection.CreateCommand();
        command.CommandText = """
            SELECT 1 FROM web_sessions WHERE id = $id AND account_id = $a AND ended_at IS NULL AND created_at >= $old;
            """;
        command.Parameters.AddWithValue("$id", id);
        command.Parameters.AddWithValue("$a", accountId);
        command.Parameters.AddWithValue("$old", DbTime.Write(time.GetUtcNow() - Keep));
        return await command.ExecuteScalarAsync(cancel) is not null;
    }

    /// <summary>Ends session <paramref name="id"/> (signed out).</summary>
    public async Task EndAsync(string id, CancellationToken cancel = default)
    {
        await using var connection = await db.OpenAsync(cancel);
        await using var command = connection.CreateCommand();
        command.CommandText = "UPDATE web_sessions SET ended_at = $now WHERE id = $id AND ended_at IS NULL;";
        command.Parameters.AddWithValue("$id", id);
        command.Parameters.AddWithValue("$now", DbTime.Write(time.GetUtcNow()));
        await command.ExecuteNonQueryAsync(cancel);
    }

    /// <summary><paramref name="accountId"/>'s sign-ins of the last <see cref="Keep"/>, the newest first (its export).
    /// </summary>
    public async Task<IReadOnlyList<(DateTimeOffset Started, DateTimeOffset? Ended)>> ForAccountAsync(long accountId,
        CancellationToken cancel = default)
    {
        await using var connection = await db.OpenAsync(cancel);
        await using var command = connection.CreateCommand();
        command.CommandText = "SELECT created_at, ended_at FROM web_sessions WHERE account_id = $a ORDER BY created_at DESC;";
        command.Parameters.AddWithValue("$a", accountId);
        var list = new List<(DateTimeOffset, DateTimeOffset?)>();
        await using var rows = await command.ExecuteReaderAsync(cancel);
        while (await rows.ReadAsync(cancel))
        {
            list.Add((DbTime.Read(rows.GetString(0)), rows.IsDBNull(1) ? null : DbTime.Read(rows.GetString(1))));
        }
        return list;
    }
}
