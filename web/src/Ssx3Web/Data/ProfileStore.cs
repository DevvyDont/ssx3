namespace Ssx3Web.Data;

/// <summary>
/// Round WB4 (WEB.md 4 "/riders/{name}", Q-WEB9): web.db's <c>profile_prefs</c>: whether a rider's recent races show
/// on their public profile (yes unless they turned it off in <c>/account</c>). Only the rider changes it.
/// </summary>
public sealed class ProfileStore(WebDb db, TimeProvider time)
{
    /// <summary>Whether <paramref name="accountId"/>'s recent races are public (the default: yes).</summary>
    public async Task<bool> RacesPublicAsync(long accountId, CancellationToken cancel = default)
    {
        await using var connection = await db.OpenAsync(cancel);
        await using var read = connection.CreateCommand();
        read.CommandText = "SELECT races_public FROM profile_prefs WHERE account_id = $id;";
        read.Parameters.AddWithValue("$id", accountId);
        return await read.ExecuteScalarAsync(cancel) is not long value || value != 0;
    }

    /// <summary>Sets whether <paramref name="accountId"/>'s recent races are public.</summary>
    public async Task SetRacesPublicAsync(long accountId, bool shown, CancellationToken cancel = default)
    {
        await using var connection = await db.OpenAsync(cancel);
        await using var write = connection.CreateCommand();
        write.CommandText = """
            INSERT INTO profile_prefs (account_id, races_public, updated_at) VALUES ($id, $shown, $now)
            ON CONFLICT (account_id) DO UPDATE SET races_public = excluded.races_public, updated_at = excluded.updated_at;
            """;
        write.Parameters.AddWithValue("$id", accountId);
        write.Parameters.AddWithValue("$shown", shown ? 1 : 0);
        write.Parameters.AddWithValue("$now", DbTime.Write(time.GetUtcNow()));
        await write.ExecuteNonQueryAsync(cancel);
    }
}
