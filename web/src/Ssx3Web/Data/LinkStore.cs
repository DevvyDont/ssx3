using System.Globalization;
using System.Security.Cryptography;
using System.Text;
using Microsoft.Data.Sqlite;

namespace Ssx3Web.Data;

/// <summary>One PC's link: its key's hash (never the key), when it was linked, last used and ended, and why.</summary>
public sealed record DownloadLink(long Id, long AccountId, string KeyHash, DateTimeOffset CreatedAt,
    DateTimeOffset? LastUsedAt, DateTimeOffset? EndedAt, string? EndedWhy)
{
    /// <summary>The link still works.</summary>
    public bool Live => EndedAt is null;

    /// <summary>The first 8 hex digits of the key's SHA-256: how the account page and the launcher name a link.
    /// </summary>
    public string Short => KeyHash[..8];
}

/// <summary>Where a launcher's link request stands, as its poll sees it.</summary>
public enum LinkCodeState
{
    /// <summary>Waiting for the rider on /link.</summary>
    Pending,

    /// <summary>Approved: the next poll takes the key.</summary>
    Approved,

    /// <summary>The rider declined it.</summary>
    Declined,

    /// <summary>Unknown, expired, or its key already taken (a code links once).</summary>
    Gone,
}

/// <summary>A new link request: the launcher's secret for polling, the code the rider sees, and its end.</summary>
public sealed record LinkStart(string LinkCode, string UserCode, DateTimeOffset ExpiresAt);

/// <summary>
/// Round LW (the launcher's DESIGN.md 2.4, items 1-2): web.db's <c>download_links</c> and <c>link_codes</c>. A launcher
/// asks for a link (a link code, its secret, and a user code), the signed-in rider approves or declines the user code
/// on /link, and the launcher's next poll takes a new download key (<see cref="KeyPrefix"/> and 32 random bytes). Only
/// SHA-256 hashes of the key and the link code are kept, never them; nothing here logs them.
/// </summary>
public sealed class LinkStore(WebDb db, TimeProvider time)
{
    /// <summary>A download key's prefix (a scrubber can find one in any text).</summary>
    public const string KeyPrefix = "dk_";

    /// <summary>A link code's prefix.</summary>
    public const string LinkPrefix = "lc_";

    /// <summary>RFC 8628 section 6.1, as the hub's device sign-in: consonants only (no words), no look-alikes.</summary>
    public const string UserCodeChars = "BCDFGHJKLMNPQRSTVWXZ";

    /// <summary>The most link requests waiting at once (a flood of starts can't fill web.db).</summary>
    public const int MaxPending = 1000;

    /// <summary>How long a rider has to approve a code.</summary>
    public static readonly TimeSpan CodeLife = TimeSpan.FromMinutes(10);

    /// <summary>An approved code's key stays to be taken at least this long after the approval.</summary>
    public static readonly TimeSpan CollectGrace = TimeSpan.FromMinutes(2);

    /// <summary>Link requests are deleted this long after they were made.</summary>
    public static readonly TimeSpan CodeKeep = TimeSpan.FromHours(1);

    /// <summary>A link unused this long ends.</summary>
    public static readonly TimeSpan Unused = TimeSpan.FromDays(90);

    /// <summary>An ended link stays this long for the account page, then goes.</summary>
    public static readonly TimeSpan EndedKeep = TimeSpan.FromDays(30);

    /// <summary>SHA-256 of a secret (a key or a link code), lower-case hex: what web.db keeps.</summary>
    public static string Hash(string secret) => Convert.ToHexStringLower(SHA256.HashData(Encoding.UTF8.GetBytes(secret)));

    /// <summary>A key or link code's shape: its prefix and 43 base64url characters (32 bytes).</summary>
    public static bool IsSecret(string? text, string prefix) =>
        text is { Length: 46 } t && t.StartsWith(prefix, StringComparison.Ordinal)
        && t.AsSpan(3).IndexOfAnyExcept(Base64UrlChars) < 0;

    /// <summary>A user code typed or followed: letters only, any case, spaces and dashes ignored; null when it can't
    /// be one (8 of <see cref="UserCodeChars"/>). Returns the shown form, <c>XXXX-XXXX</c>.</summary>
    public static string? NormalizeUserCode(string? text)
    {
        if (text is null || text.Length > 32)
        {
            return null;
        }
        var letters = new StringBuilder(8);
        foreach (var c in text)
        {
            if (c is ' ' or '-')
            {
                continue;
            }
            var upper = char.ToUpperInvariant(c);
            if (!UserCodeChars.Contains(upper, StringComparison.Ordinal) || letters.Length == 8)
            {
                return null;
            }
            letters.Append(upper);
        }
        return letters.Length == 8 ? letters.ToString(0, 4) + "-" + letters.ToString(4, 4) : null;
    }

    /// <summary>A new link request, or null when <see cref="MaxPending"/> are waiting.</summary>
    public async Task<LinkStart?> StartAsync(CancellationToken cancel = default)
    {
        var now = time.GetUtcNow();
        await using var connection = await db.OpenAsync(cancel);
        await using (var prune = connection.CreateCommand())
        {
            prune.CommandText = """
                DELETE FROM link_codes WHERE created_at < $old;
                SELECT count(*) FROM link_codes WHERE state = 'pending' AND expires_at > $now;
                """;
            prune.Parameters.AddWithValue("$old", DbTime.Write(now - CodeKeep));
            prune.Parameters.AddWithValue("$now", DbTime.Write(now));
            if (Convert.ToInt32(await prune.ExecuteScalarAsync(cancel), CultureInfo.InvariantCulture) >= MaxPending)
            {
                return null;
            }
        }
        var expires = now + CodeLife;
        for (var attempt = 0; ; attempt++)
        {
            var link = NewSecret(LinkPrefix);
            var user = NewUserCode();
            await using var insert = connection.CreateCommand();
            insert.CommandText = """
                INSERT INTO link_codes (link_code_hash, user_code, state, created_at, expires_at)
                VALUES ($h, $u, 'pending', $now, $exp);
                """;
            insert.Parameters.AddWithValue("$h", Hash(link));
            insert.Parameters.AddWithValue("$u", user);
            insert.Parameters.AddWithValue("$now", DbTime.Write(now));
            insert.Parameters.AddWithValue("$exp", DbTime.Write(expires));
            try
            {
                await insert.ExecuteNonQueryAsync(cancel);
                return new LinkStart(link, user, expires);
            }
            catch (SqliteException e) when (e.SqliteErrorCode == 19 && attempt < 4)
            {
                // A user code in use (1 in 25 billion per code waiting): draw again.
            }
        }
    }

    /// <summary>When the waiting code <paramref name="userCode"/> (shown form) expires, or null when it isn't
    /// waiting (unknown, decided, expired: /link says one thing for all).</summary>
    public async Task<DateTimeOffset?> PendingAsync(string userCode, CancellationToken cancel = default)
    {
        await using var connection = await db.OpenAsync(cancel);
        await using var read = connection.CreateCommand();
        read.CommandText = """
            SELECT expires_at FROM link_codes WHERE user_code = $u AND state = 'pending' AND expires_at > $now;
            """;
        read.Parameters.AddWithValue("$u", userCode);
        read.Parameters.AddWithValue("$now", DbTime.Write(time.GetUtcNow()));
        return await read.ExecuteScalarAsync(cancel) is string at ? DbTime.Read(at) : null;
    }

    /// <summary>The rider <paramref name="accountId"/> approves or declines the waiting code; false when it isn't
    /// waiting any more (a code is decided once).</summary>
    public async Task<bool> DecideAsync(string userCode, long accountId, bool approve, CancellationToken cancel = default)
    {
        var now = time.GetUtcNow();
        await using var connection = await db.OpenAsync(cancel);
        await using var write = connection.CreateCommand();
        write.CommandText = """
            UPDATE link_codes SET state = $state, account_id = $a, expires_at = max(expires_at, $grace)
            WHERE user_code = $u AND state = 'pending' AND expires_at > $now;
            """;
        write.Parameters.AddWithValue("$state", approve ? "approved" : "declined");
        write.Parameters.AddWithValue("$a", accountId);
        write.Parameters.AddWithValue("$u", userCode);
        write.Parameters.AddWithValue("$now", DbTime.Write(now));
        write.Parameters.AddWithValue("$grace", DbTime.Write(now + CollectGrace));
        return await write.ExecuteNonQueryAsync(cancel) == 1;
    }

    /// <summary>Where the request of link code <paramref name="linkCode"/> stands, and who approved it.</summary>
    public async Task<(LinkCodeState State, long? AccountId)> PollAsync(string linkCode, CancellationToken cancel = default)
    {
        await using var connection = await db.OpenAsync(cancel);
        await using var read = connection.CreateCommand();
        read.CommandText = "SELECT state, account_id, expires_at FROM link_codes WHERE link_code_hash = $h;";
        read.Parameters.AddWithValue("$h", Hash(linkCode));
        await using var row = await read.ExecuteReaderAsync(cancel);
        if (!await row.ReadAsync(cancel))
        {
            return (LinkCodeState.Gone, null);
        }
        var state = row.GetString(0);
        long? account = row.IsDBNull(1) ? null : row.GetInt64(1);
        var live = DbTime.Read(row.GetString(2)) > time.GetUtcNow();
        return state switch
        {
            "declined" => (LinkCodeState.Declined, account),
            "pending" when live => (LinkCodeState.Pending, null),
            "approved" when live => (LinkCodeState.Approved, account),
            _ => (LinkCodeState.Gone, null),
        };
    }

    /// <summary>
    /// The approved request's key, once: the code becomes 'linked' and a new link row holds the key's hash, in one
    /// transaction. Null when it was taken meanwhile or expired. The key is returned to the launcher and never kept.
    /// </summary>
    public async Task<string?> CollectAsync(string linkCode, long accountId, CancellationToken cancel = default)
    {
        var now = time.GetUtcNow();
        var key = NewSecret(KeyPrefix);
        await using var connection = await db.OpenAsync(cancel);
        await using var transaction = (SqliteTransaction)await connection.BeginTransactionAsync(cancel);
        await using (var take = connection.CreateCommand())
        {
            take.Transaction = transaction;
            take.CommandText = """
                UPDATE link_codes SET state = 'linked'
                WHERE link_code_hash = $h AND state = 'approved' AND account_id = $a AND expires_at > $now;
                """;
            take.Parameters.AddWithValue("$h", Hash(linkCode));
            take.Parameters.AddWithValue("$a", accountId);
            take.Parameters.AddWithValue("$now", DbTime.Write(now));
            if (await take.ExecuteNonQueryAsync(cancel) != 1)
            {
                return null;
            }
        }
        await using (var insert = connection.CreateCommand())
        {
            insert.Transaction = transaction;
            insert.CommandText = """
                INSERT INTO download_links (account_id, key_hash, created_at) VALUES ($a, $k, $now);
                """;
            insert.Parameters.AddWithValue("$a", accountId);
            insert.Parameters.AddWithValue("$k", Hash(key));
            insert.Parameters.AddWithValue("$now", DbTime.Write(now));
            await insert.ExecuteNonQueryAsync(cancel);
        }
        await transaction.CommitAsync(cancel);
        return key;
    }

    /// <summary>The link of download key <paramref name="key"/>, live or ended; a live one unused for
    /// <see cref="Unused"/> is ended first ('unused'). Null for an unknown key.</summary>
    public async Task<DownloadLink?> FindKeyAsync(string key, CancellationToken cancel = default)
    {
        var hash = Hash(key);
        var now = time.GetUtcNow();
        await using var connection = await db.OpenAsync(cancel);
        await using (var sweep = connection.CreateCommand())
        {
            sweep.CommandText = """
                UPDATE download_links SET ended_at = $now, ended_why = 'unused'
                WHERE key_hash = $k AND ended_at IS NULL AND coalesce(last_used_at, created_at) < $old;
                """;
            sweep.Parameters.AddWithValue("$k", hash);
            sweep.Parameters.AddWithValue("$now", DbTime.Write(now));
            sweep.Parameters.AddWithValue("$old", DbTime.Write(now - Unused));
            await sweep.ExecuteNonQueryAsync(cancel);
        }
        await using var read = connection.CreateCommand();
        read.CommandText = Select + " WHERE key_hash = $k;";
        read.Parameters.AddWithValue("$k", hash);
        await using var row = await read.ExecuteReaderAsync(cancel);
        return await row.ReadAsync(cancel) ? Read(row) : null;
    }

    /// <summary>Ends link <paramref name="id"/> (only <paramref name="accountId"/>'s, when given) with
    /// <paramref name="why"/>; false when it was ended already or isn't theirs.</summary>
    public async Task<bool> EndAsync(long id, string why, long? accountId = null, CancellationToken cancel = default)
    {
        await using var connection = await db.OpenAsync(cancel);
        await using var write = connection.CreateCommand();
        write.CommandText = """
            UPDATE download_links SET ended_at = $now, ended_why = $why
            WHERE id = $id AND ended_at IS NULL AND ($a IS NULL OR account_id = $a);
            """;
        write.Parameters.AddWithValue("$id", id);
        write.Parameters.AddWithValue("$why", why);
        write.Parameters.AddWithValue("$a", (object?)accountId ?? DBNull.Value);
        write.Parameters.AddWithValue("$now", DbTime.Write(time.GetUtcNow()));
        return await write.ExecuteNonQueryAsync(cancel) == 1;
    }

    /// <summary>Ends every live link of <paramref name="accountId"/> (banned, or gone from the game server).</summary>
    public async Task<int> EndAccountAsync(long accountId, string why, CancellationToken cancel = default)
    {
        await using var connection = await db.OpenAsync(cancel);
        await using var write = connection.CreateCommand();
        write.CommandText = """
            UPDATE download_links SET ended_at = $now, ended_why = $why WHERE account_id = $a AND ended_at IS NULL;
            """;
        write.Parameters.AddWithValue("$a", accountId);
        write.Parameters.AddWithValue("$why", why);
        write.Parameters.AddWithValue("$now", DbTime.Write(time.GetUtcNow()));
        return await write.ExecuteNonQueryAsync(cancel);
    }

    /// <summary>Marks link <paramref name="id"/> used now (an update check with its key).</summary>
    public async Task TouchAsync(long id, CancellationToken cancel = default)
    {
        await using var connection = await db.OpenAsync(cancel);
        await using var write = connection.CreateCommand();
        write.CommandText = "UPDATE download_links SET last_used_at = $now WHERE id = $id AND ended_at IS NULL;";
        write.Parameters.AddWithValue("$id", id);
        write.Parameters.AddWithValue("$now", DbTime.Write(time.GetUtcNow()));
        await write.ExecuteNonQueryAsync(cancel);
    }

    /// <summary>
    /// The daily cap (UTC days): a download that starts from the first byte counts against <paramref name="cap"/>;
    /// a resumed one (a range past the start) against ten times it. True when this one is within it (then counted,
    /// and the link marked used); false over it, or when the link has ended.
    /// </summary>
    public async Task<bool> CountAsync(long id, bool resume, int cap, CancellationToken cancel = default)
    {
        var now = time.GetUtcNow();
        await using var connection = await db.OpenAsync(cancel);
        await using var write = connection.CreateCommand();
        write.CommandText = """
            UPDATE download_links SET
                day_starts = (CASE WHEN day = $day THEN day_starts ELSE 0 END) + $s,
                day_resumes = (CASE WHEN day = $day THEN day_resumes ELSE 0 END) + $r,
                day = $day, last_used_at = $now
            WHERE id = $id AND ended_at IS NULL
              AND (day <> $day OR (CASE WHEN $s = 1 THEN day_starts < $cap ELSE day_resumes < $cap * 10 END));
            """;
        write.Parameters.AddWithValue("$id", id);
        write.Parameters.AddWithValue("$day", now.UtcDateTime.ToString("yyyy-MM-dd", CultureInfo.InvariantCulture));
        write.Parameters.AddWithValue("$s", resume ? 0 : 1);
        write.Parameters.AddWithValue("$r", resume ? 1 : 0);
        write.Parameters.AddWithValue("$cap", cap);
        write.Parameters.AddWithValue("$now", DbTime.Write(now));
        return await write.ExecuteNonQueryAsync(cancel) == 1;
    }

    /// <summary>
    /// <paramref name="accountId"/>'s links for the account pages and the export: the live ones and those ended in the
    /// last <see cref="EndedKeep"/>, the newest first. First the account's links unused for <see cref="Unused"/> end,
    /// and its links ended before that window go.
    /// </summary>
    public async Task<IReadOnlyList<DownloadLink>> ForAccountAsync(long accountId, CancellationToken cancel = default)
    {
        var now = time.GetUtcNow();
        await using var connection = await db.OpenAsync(cancel);
        await using (var sweep = connection.CreateCommand())
        {
            sweep.CommandText = """
                UPDATE download_links SET ended_at = $now, ended_why = 'unused'
                WHERE account_id = $a AND ended_at IS NULL AND coalesce(last_used_at, created_at) < $unused;
                DELETE FROM download_links WHERE account_id = $a AND ended_at < $gone;
                """;
            sweep.Parameters.AddWithValue("$a", accountId);
            sweep.Parameters.AddWithValue("$now", DbTime.Write(now));
            sweep.Parameters.AddWithValue("$unused", DbTime.Write(now - Unused));
            sweep.Parameters.AddWithValue("$gone", DbTime.Write(now - EndedKeep));
            await sweep.ExecuteNonQueryAsync(cancel);
        }
        await using var read = connection.CreateCommand();
        read.CommandText = Select + " WHERE account_id = $a ORDER BY ended_at IS NOT NULL, id DESC;";
        read.Parameters.AddWithValue("$a", accountId);
        var list = new List<DownloadLink>();
        await using var rows = await read.ExecuteReaderAsync(cancel);
        while (await rows.ReadAsync(cancel))
        {
            list.Add(Read(rows));
        }
        return list;
    }

    /// <summary>Every account's links ended before <see cref="EndedKeep"/> go (the next start does it).</summary>
    public async Task PruneAsync(CancellationToken cancel = default)
    {
        await using var connection = await db.OpenAsync(cancel);
        await using var write = connection.CreateCommand();
        write.CommandText = "DELETE FROM download_links WHERE ended_at < $gone;";
        write.Parameters.AddWithValue("$gone", DbTime.Write(time.GetUtcNow() - EndedKeep));
        await write.ExecuteNonQueryAsync(cancel);
    }

    private const string Select =
        "SELECT id, account_id, key_hash, created_at, last_used_at, ended_at, ended_why FROM download_links";

    private static DownloadLink Read(SqliteDataReader row) => new(row.GetInt64(0), row.GetInt64(1), row.GetString(2),
        DbTime.Read(row.GetString(3)), row.IsDBNull(4) ? null : DbTime.Read(row.GetString(4)),
        row.IsDBNull(5) ? null : DbTime.Read(row.GetString(5)), row.IsDBNull(6) ? null : row.GetString(6));

    private static readonly System.Buffers.SearchValues<char> Base64UrlChars = System.Buffers.SearchValues.Create(
        "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_");

    private static string NewSecret(string prefix) =>
        prefix + Convert.ToBase64String(RandomNumberGenerator.GetBytes(32)).TrimEnd('=').Replace('+', '-')
            .Replace('/', '_');

    private static string NewUserCode()
    {
        Span<char> code = stackalloc char[9];
        for (var i = 0; i < 9; i++)
        {
            code[i] = i == 4 ? '-' : UserCodeChars[RandomNumberGenerator.GetInt32(UserCodeChars.Length)];
        }
        return new string(code);
    }
}
