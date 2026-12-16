namespace Ssx3Web.Data;

/// <summary>
/// Round WB4 (WEB.md 4 "/riders/{name}", Q-WEB9): web.db's <c>profile_prefs</c>: whether a rider's recent races show
/// on their public profile (yes unless they turned it off in <c>/account</c>). Only the rider changes it.
/// Round R4 (RANKED.md 6.5, 7.4): the choice moved to the hub ("Hide my stats", the game's too). 0.9.0's deployment
/// imports these rows once (<c>hub_stub.py --import-profile-prefs</c>, any hide wins: web/deploy/README.md); the site
/// no longer writes them, reads one only for the account's export, and drops a rider's row when they choose on the
/// site, so the hub's answer is the only one left.
/// </summary>
public sealed class ProfileStore(WebDb db)
{
    /// <summary>The choice <paramref name="accountId"/> made on the website before 0.9.0: true (races shown), false
    /// (hidden), or null when there is no row (never chosen, or already moved to the hub).</summary>
    public async Task<bool?> OldChoiceAsync(long accountId, CancellationToken cancel = default)
    {
        await using var connection = await db.OpenAsync(cancel);
        await using var read = connection.CreateCommand();
        read.CommandText = "SELECT races_public FROM profile_prefs WHERE account_id = $id;";
        read.Parameters.AddWithValue("$id", accountId);
        return await read.ExecuteScalarAsync(cancel) is long value ? value != 0 : null;
    }

    /// <summary>Drops <paramref name="accountId"/>'s old row, once their choice is the hub's. @return whether there
    /// was one.</summary>
    public async Task<bool> ForgetAsync(long accountId, CancellationToken cancel = default)
    {
        await using var connection = await db.OpenAsync(cancel);
        await using var write = connection.CreateCommand();
        write.CommandText = "DELETE FROM profile_prefs WHERE account_id = $id;";
        write.Parameters.AddWithValue("$id", accountId);
        return await write.ExecuteNonQueryAsync(cancel) > 0;
    }
}
