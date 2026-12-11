using System.Globalization;
using System.Reflection;
using Microsoft.Data.Sqlite;

namespace Ssx3Web.Data;

/// <summary>
/// Round WB3 (WEB.md 3.7): web.db, the website's own data (staff, the audit log; later news and deletion requests).
/// SQLite through Microsoft.Data.Sqlite, migrations as numbered SQL files embedded in the site and run in order at
/// start (<c>PRAGMA user_version</c> says how far a file has come). On the box the file is
/// <c>/srv/ssx3/web/data/web.db</c>, the site's only writable folder.
/// </summary>
public sealed class WebDb : IDisposable
{
    private readonly string connectionString;
    private readonly SqliteConnection? keepAlive;

    /// <summary>A database in the file <paramref name="path"/>, or, for null, a private in-memory one that lives as
    /// long as this object (a development machine without a path; the tests).</summary>
    public WebDb(string? path)
    {
        var builder = new SqliteConnectionStringBuilder
        {
            Mode = SqliteOpenMode.ReadWriteCreate,
            Pooling = true,
            DefaultTimeout = 5,
        };
        if (path is { Length: > 0 })
        {
            builder.DataSource = path;
            InMemory = false;
        }
        else
        {
            // A shared-cache memory database disappears with its last connection: one stays open.
            builder.DataSource = "ssx3web-" + Guid.NewGuid().ToString("N");
            builder.Mode = SqliteOpenMode.Memory;
            builder.Cache = SqliteCacheMode.Shared;
            InMemory = true;
        }
        connectionString = builder.ToString();
        if (InMemory)
        {
            keepAlive = new SqliteConnection(connectionString);
            keepAlive.Open();
        }
    }

    /// <summary>The data is kept in memory only (lost at a restart).</summary>
    public bool InMemory { get; }

    /// <summary>The newest migration this site knows.</summary>
    public static int LatestVersion => Migrations().Max(m => m.Version);

    /// <summary>An open connection, with foreign keys on.</summary>
    public async Task<SqliteConnection> OpenAsync(CancellationToken cancel = default)
    {
        var connection = new SqliteConnection(connectionString);
        await connection.OpenAsync(cancel);
        await using var pragma = connection.CreateCommand();
        pragma.CommandText = "PRAGMA foreign_keys = ON; PRAGMA busy_timeout = 5000;";
        await pragma.ExecuteNonQueryAsync(cancel);
        return connection;
    }

    /// <summary>Brings the database up to <see cref="LatestVersion"/>, one migration per transaction; returns the
    /// version it found. A database newer than this site is refused (an older release after a newer one ran).
    /// </summary>
    public async Task<int> MigrateAsync(CancellationToken cancel = default)
    {
        await using var connection = await OpenAsync(cancel);
        if (!InMemory)
        {
            await using var wal = connection.CreateCommand();
            wal.CommandText = "PRAGMA journal_mode = WAL;";
            await wal.ExecuteNonQueryAsync(cancel);
        }
        var found = await VersionAsync(connection, cancel);
        if (found > LatestVersion)
        {
            throw new InvalidOperationException(FormattableString.Invariant(
                $"web.db is at version {found}, newer than this site's {LatestVersion}: use a newer release."));
        }
        foreach (var (version, sql) in Migrations().Where(m => m.Version > found).OrderBy(m => m.Version))
        {
            await using var transaction = (SqliteTransaction)await connection.BeginTransactionAsync(cancel);
            await using var command = connection.CreateCommand();
            command.Transaction = transaction;
            // PRAGMA takes no parameters; the version is an integer from the file's name.
            command.CommandText = sql + "\nPRAGMA user_version = "
                + version.ToString(CultureInfo.InvariantCulture) + ";";
            await command.ExecuteNonQueryAsync(cancel);
            await transaction.CommitAsync(cancel);
        }
        return found;
    }

    /// <summary>The database's version (<c>PRAGMA user_version</c>).</summary>
    public async Task<int> VersionAsync(CancellationToken cancel = default)
    {
        await using var connection = await OpenAsync(cancel);
        return await VersionAsync(connection, cancel);
    }

    /// <inheritdoc />
    public void Dispose() => keepAlive?.Dispose();

    private static async Task<int> VersionAsync(SqliteConnection connection, CancellationToken cancel)
    {
        await using var command = connection.CreateCommand();
        command.CommandText = "PRAGMA user_version;";
        return Convert.ToInt32(await command.ExecuteScalarAsync(cancel), CultureInfo.InvariantCulture);
    }

    /// <summary>The embedded migrations: <c>migrations/NNNN_name.sql</c>, numbered from 1 without gaps.</summary>
    private static IReadOnlyList<(int Version, string Sql)> Migrations()
    {
        var assembly = typeof(WebDb).Assembly;
        var found = new List<(int, string)>();
        foreach (var name in assembly.GetManifestResourceNames().Where(n => n.StartsWith("migrations/",
                     StringComparison.Ordinal)))
        {
            var file = name["migrations/".Length..];
            if (!int.TryParse(file.AsSpan(0, file.IndexOf('_', StringComparison.Ordinal)), NumberStyles.None,
                    CultureInfo.InvariantCulture, out var version))
            {
                throw new InvalidOperationException("A migration's name must start with its number: " + file);
            }
            using var stream = assembly.GetManifestResourceStream(name)!;
            using var reader = new StreamReader(stream);
            found.Add((version, reader.ReadToEnd()));
        }
        found.Sort();
        for (var i = 0; i < found.Count; i++)
        {
            if (found[i].Item1 != i + 1)
            {
                throw new InvalidOperationException("The migrations must be numbered 1, 2, 3 ... without gaps.");
            }
        }
        return found;
    }
}

/// <summary>Round WB3: how web.db writes times (UTC, ISO 8601 to the second, as the hub does).</summary>
internal static class DbTime
{
    public static string Write(DateTimeOffset at) =>
        at.ToUniversalTime().ToString("yyyy-MM-dd'T'HH:mm:ss'Z'", CultureInfo.InvariantCulture);

    public static DateTimeOffset Read(string text) =>
        DateTimeOffset.ParseExact(text, "yyyy-MM-dd'T'HH:mm:ss'Z'", CultureInfo.InvariantCulture,
            DateTimeStyles.AssumeUniversal | DateTimeStyles.AdjustToUniversal);
}
