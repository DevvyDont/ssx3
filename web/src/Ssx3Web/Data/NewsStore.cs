using Microsoft.Data.Sqlite;

namespace Ssx3Web.Data;

/// <summary>One news post or patch note [web.db news_posts]. <see cref="PublishedAt"/> null: a draft (or taken down).
/// </summary>
public sealed record NewsPost(long Id, string Slug, string Kind, string? Version, string Title, string BodyMd,
    long AuthorAccountId, string AuthorName, DateTimeOffset CreatedAt, DateTimeOffset UpdatedAt,
    DateTimeOffset? PublishedAt, bool WasPublished)
{
    /// <summary>It shows on /news.</summary>
    public bool Published => PublishedAt is not null;
}

/// <summary>What the editor sends: the post's words and kind.</summary>
public sealed record NewsDraft(string Slug, string Kind, string? Version, string Title, string BodyMd);

/// <summary>
/// Round WB6a (WEB.md 3.7 "news_posts", Q-WEB11): web.db's news and patch notes. Only the admin panel writes them
/// (through AdminActions, audited); /news reads the published ones. A post once published keeps its slug, and is taken
/// down (unpublished) rather than deleted; only a post never published can be deleted.
/// </summary>
public sealed class NewsStore(WebDb db, TimeProvider time)
{
    /// <summary>The kinds.</summary>
    public const string News = "news", Patch = "patch";

    /// <summary>The longest title and body (the table's checks).</summary>
    public const int MaxTitle = 120, MaxBody = 20000, MaxSlug = 60;

    private const string Columns = "id, slug, kind, version, title, body_md, author_account_id, author_name, created_at, "
        + "updated_at, published_at, was_published";

    /// <summary>Published posts, newest first: <paramref name="limit"/> from <paramref name="offset"/>, of one kind or
    /// both; and how many there are.</summary>
    public async Task<(IReadOnlyList<NewsPost> Posts, int Total)> PublishedAsync(string? kind, int offset, int limit,
        CancellationToken cancel = default)
    {
        await using var connection = await db.OpenAsync(cancel);
        await using var read = connection.CreateCommand();
        read.CommandText = $"""
            SELECT {Columns} FROM news_posts WHERE published_at IS NOT NULL AND ($kind IS NULL OR kind = $kind)
            ORDER BY published_at DESC, id DESC LIMIT $limit OFFSET $offset;
            """;
        read.Parameters.AddWithValue("$kind", (object?)kind ?? DBNull.Value);
        read.Parameters.AddWithValue("$limit", Math.Clamp(limit, 1, 50));
        read.Parameters.AddWithValue("$offset", Math.Max(offset, 0));
        var posts = await ReadAllAsync(read, cancel);
        await using var count = connection.CreateCommand();
        count.CommandText = "SELECT count(*) FROM news_posts WHERE published_at IS NOT NULL AND ($kind IS NULL OR kind = $kind);";
        count.Parameters.AddWithValue("$kind", (object?)kind ?? DBNull.Value);
        return (posts, Convert.ToInt32(await count.ExecuteScalarAsync(cancel), System.Globalization.CultureInfo.InvariantCulture));
    }

    /// <summary>A published post by its slug, or null.</summary>
    public async Task<NewsPost?> PublishedBySlugAsync(string slug, CancellationToken cancel = default)
    {
        await using var connection = await db.OpenAsync(cancel);
        await using var read = connection.CreateCommand();
        read.CommandText = $"SELECT {Columns} FROM news_posts WHERE slug = $slug AND published_at IS NOT NULL;";
        read.Parameters.AddWithValue("$slug", slug);
        return (await ReadAllAsync(read, cancel)).FirstOrDefault();
    }

    /// <summary>Every post, drafts first, then newest first (the admin panel).</summary>
    public async Task<IReadOnlyList<NewsPost>> AllAsync(CancellationToken cancel = default)
    {
        await using var connection = await db.OpenAsync(cancel);
        await using var read = connection.CreateCommand();
        read.CommandText = $"""
            SELECT {Columns} FROM news_posts
            ORDER BY published_at IS NOT NULL, coalesce(published_at, updated_at) DESC, id DESC;
            """;
        return await ReadAllAsync(read, cancel);
    }

    /// <summary>One post by id, published or not, or null.</summary>
    public async Task<NewsPost?> GetAsync(long id, CancellationToken cancel = default)
    {
        await using var connection = await db.OpenAsync(cancel);
        await using var read = connection.CreateCommand();
        read.CommandText = $"SELECT {Columns} FROM news_posts WHERE id = $id;";
        read.Parameters.AddWithValue("$id", id);
        return (await ReadAllAsync(read, cancel)).FirstOrDefault();
    }

    /// <summary>The versions that have a patch note (published or not).</summary>
    public async Task<IReadOnlySet<string>> PatchVersionsAsync(CancellationToken cancel = default)
    {
        await using var connection = await db.OpenAsync(cancel);
        await using var read = connection.CreateCommand();
        read.CommandText = "SELECT version FROM news_posts WHERE kind = 'patch';";
        var set = new HashSet<string>(StringComparer.Ordinal);
        await using var rows = await read.ExecuteReaderAsync(cancel);
        while (await rows.ReadAsync(cancel))
        {
            set.Add(rows.GetString(0));
        }
        return set;
    }

    /// <summary>A new draft by <paramref name="author"/> (<paramref name="authorName"/>, their rider name now); its id.
    /// Throws <see cref="ArgumentException"/> when the slug is taken or a field breaks the rules.</summary>
    public async Task<long> CreateAsync(NewsDraft draft, long author, string authorName, CancellationToken cancel = default)
    {
        Check(draft);
        var now = DbTime.Write(time.GetUtcNow());
        await using var connection = await db.OpenAsync(cancel);
        await using var write = connection.CreateCommand();
        write.CommandText = """
            INSERT INTO news_posts (slug, kind, version, title, body_md, author_account_id, author_name, created_at,
                updated_at) VALUES ($slug, $kind, $version, $title, $body, $author, $name, $now, $now) RETURNING id;
            """;
        Bind(write, draft);
        write.Parameters.AddWithValue("$author", author);
        write.Parameters.AddWithValue("$name", authorName);
        write.Parameters.AddWithValue("$now", now);
        return (long)(await Taken(() => write.ExecuteScalarAsync(cancel)))!;
    }

    /// <summary>Saves <paramref name="draft"/> over post <paramref name="id"/> (its slug only while never published).
    /// False when there is no such post.</summary>
    public async Task<bool> UpdateAsync(long id, NewsDraft draft, CancellationToken cancel = default)
    {
        Check(draft);
        await using var connection = await db.OpenAsync(cancel);
        await using var write = connection.CreateCommand();
        write.CommandText = """
            UPDATE news_posts SET kind = $kind, version = $version, title = $title, body_md = $body, updated_at = $now,
                slug = CASE WHEN was_published = 0 THEN $slug ELSE slug END
            WHERE id = $id;
            """;
        Bind(write, draft);
        write.Parameters.AddWithValue("$id", id);
        write.Parameters.AddWithValue("$now", DbTime.Write(time.GetUtcNow()));
        return await Taken(() => write.ExecuteNonQueryAsync(cancel)) == 1;
    }

    /// <summary>Publishes post <paramref name="id"/> now, or takes it down (<paramref name="shown"/> false). False
    /// when there is no such post or it is already so.</summary>
    public async Task<bool> SetPublishedAsync(long id, bool shown, CancellationToken cancel = default)
    {
        await using var connection = await db.OpenAsync(cancel);
        await using var write = connection.CreateCommand();
        write.CommandText = shown
            ? "UPDATE news_posts SET published_at = $now, was_published = 1, updated_at = $now WHERE id = $id AND published_at IS NULL;"
            : "UPDATE news_posts SET published_at = NULL, updated_at = $now WHERE id = $id AND published_at IS NOT NULL;";
        write.Parameters.AddWithValue("$id", id);
        write.Parameters.AddWithValue("$now", DbTime.Write(time.GetUtcNow()));
        return await write.ExecuteNonQueryAsync(cancel) == 1;
    }

    /// <summary>Deletes post <paramref name="id"/> if it was never published. Throws <see cref="ArgumentException"/>
    /// for a post that was.</summary>
    public async Task<bool> DeleteAsync(long id, CancellationToken cancel = default)
    {
        await using var connection = await db.OpenAsync(cancel);
        await using var write = connection.CreateCommand();
        write.CommandText = "DELETE FROM news_posts WHERE id = $id AND was_published = 0;";
        write.Parameters.AddWithValue("$id", id);
        if (await write.ExecuteNonQueryAsync(cancel) == 1)
        {
            return true;
        }
        return await GetAsync(id, cancel) is null
            ? false
            : throw new ArgumentException("A post that was published is taken down, not deleted.");
    }

    private static void Check(NewsDraft d)
    {
        if (!System.Text.RegularExpressions.Regex.IsMatch(d.Slug, "^[a-z0-9-]{1,60}$"))
        {
            throw new ArgumentException("The address may hold a-z, 0-9 and dashes, 60 at most.");
        }
        if (d.Kind is not (News or Patch) || (d.Kind == Patch) != (d.Version is { Length: > 0 }))
        {
            throw new ArgumentException("A patch note needs its version; news has none.");
        }
        if (d.Title.Trim().Length is 0 or > MaxTitle)
        {
            throw new ArgumentException($"The title needs 1 to {MaxTitle} characters.");
        }
        if (d.BodyMd.Length > MaxBody)
        {
            throw new ArgumentException($"The text may be {MaxBody:N0} characters at most.");
        }
    }

    private static void Bind(SqliteCommand command, NewsDraft d)
    {
        command.Parameters.AddWithValue("$slug", d.Slug);
        command.Parameters.AddWithValue("$kind", d.Kind);
        command.Parameters.AddWithValue("$version", d.Kind == Patch ? d.Version! : DBNull.Value);
        command.Parameters.AddWithValue("$title", d.Title.Trim());
        command.Parameters.AddWithValue("$body", d.BodyMd);
    }

    /// <summary>Runs a write, turning a taken slug into words.</summary>
    private static async Task<T> Taken<T>(Func<Task<T>> write)
    {
        try
        {
            return await write();
        }
        catch (SqliteException e) when (e.SqliteErrorCode == 19 && e.Message.Contains("news_posts.slug", StringComparison.Ordinal))
        {
            throw new ArgumentException("Another post has that address.", e);
        }
    }

    private static async Task<IReadOnlyList<NewsPost>> ReadAllAsync(SqliteCommand read, CancellationToken cancel)
    {
        var list = new List<NewsPost>();
        await using var rows = await read.ExecuteReaderAsync(cancel);
        while (await rows.ReadAsync(cancel))
        {
            list.Add(new NewsPost(rows.GetInt64(0), rows.GetString(1), rows.GetString(2),
                rows.IsDBNull(3) ? null : rows.GetString(3), rows.GetString(4), rows.GetString(5), rows.GetInt64(6),
                rows.GetString(7), DbTime.Read(rows.GetString(8)), DbTime.Read(rows.GetString(9)),
                rows.IsDBNull(10) ? null : DbTime.Read(rows.GetString(10)), rows.GetInt64(11) != 0));
        }
        return list;
    }
}
