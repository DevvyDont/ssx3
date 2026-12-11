using System.Globalization;

namespace Ssx3Web.Data;

/// <summary>An account's downloads of one client build [web.db downloads].</summary>
public sealed record DownloadCount(string DownloadId, int Count, DateTimeOffset FirstAt, DateTimeOffset LastAt);

/// <summary>
/// Round WB6b (WEB.md 4 "/get", Q-WEB7): web.db's <c>downloads</c>: how many times each account downloaded each client
/// build from /get, and when first and last. The admin panel's account page shows them; nothing else is kept.
/// </summary>
public sealed class DownloadStore(WebDb db, TimeProvider time)
{
    /// <summary>Counts a download of <paramref name="downloadId"/> by <paramref name="accountId"/>.</summary>
    public async Task CountAsync(long accountId, string downloadId, CancellationToken cancel = default)
    {
        var now = DbTime.Write(time.GetUtcNow());
        await using var connection = await db.OpenAsync(cancel);
        await using var write = connection.CreateCommand();
        write.CommandText = """
            INSERT INTO downloads (account_id, download_id, count, first_at, last_at) VALUES ($account, $id, 1, $now, $now)
            ON CONFLICT (account_id, download_id) DO UPDATE SET count = count + 1, last_at = excluded.last_at;
            """;
        write.Parameters.AddWithValue("$account", accountId);
        write.Parameters.AddWithValue("$id", downloadId);
        write.Parameters.AddWithValue("$now", now);
        await write.ExecuteNonQueryAsync(cancel);
    }

    /// <summary><paramref name="accountId"/>'s downloads, the latest first.</summary>
    public async Task<IReadOnlyList<DownloadCount>> ForAccountAsync(long accountId, CancellationToken cancel = default)
    {
        await using var connection = await db.OpenAsync(cancel);
        await using var read = connection.CreateCommand();
        read.CommandText = """
            SELECT download_id, count, first_at, last_at FROM downloads WHERE account_id = $account ORDER BY last_at DESC;
            """;
        read.Parameters.AddWithValue("$account", accountId);
        var list = new List<DownloadCount>();
        await using var rows = await read.ExecuteReaderAsync(cancel);
        while (await rows.ReadAsync(cancel))
        {
            list.Add(new DownloadCount(rows.GetString(0), Convert.ToInt32(rows.GetInt64(1), CultureInfo.InvariantCulture),
                DbTime.Read(rows.GetString(2)), DbTime.Read(rows.GetString(3))));
        }
        return list;
    }

    /// <summary>How many accounts downloaded <paramref name="downloadId"/>.</summary>
    public async Task<int> RidersAsync(string downloadId, CancellationToken cancel = default)
    {
        await using var connection = await db.OpenAsync(cancel);
        await using var read = connection.CreateCommand();
        read.CommandText = "SELECT count(*) FROM downloads WHERE download_id = $id;";
        read.Parameters.AddWithValue("$id", downloadId);
        return Convert.ToInt32(await read.ExecuteScalarAsync(cancel), CultureInfo.InvariantCulture);
    }
}
