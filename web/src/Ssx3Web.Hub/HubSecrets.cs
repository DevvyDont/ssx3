using System.Text;

namespace Ssx3Web.Hub;

/// <summary>
/// Round WB1 (WEB.md 3.6, 7 "Secrets"; HUB.md 40.1): the secrets the site needs, read once at start from
/// NAME=value lines, the hub's format: blank lines and <c>#</c> comments skipped, one pair of quotes around the
/// value stripped. Only the names the site uses are kept; the rest of the stream is dropped. Round WB2 (WEB.md
/// 3.6): the Discord application's client id and secret come in the same stream (the hub's own discord.env).
/// </summary>
public sealed class HubSecrets
{
    /// <summary>The internal API's bearer secret's name (the hub's too).</summary>
    public const string InternalSecretName = "SSX3_INTERNAL_SECRET";

    /// <summary>The Discord application's client id's name (the hub's discord.env).</summary>
    public const string DiscordClientIdName = "DISCORD_CLIENT_ID";

    /// <summary>The Discord application's client secret's name (the hub's discord.env).</summary>
    public const string DiscordClientSecretName = "DISCORD_CLIENT_SECRET";

    /// <summary>The most a secrets stream may hold, as the hub reads it.</summary>
    public const int MaxBytes = 64 * 1024;

    /// <summary>The shortest bearer secret either side accepts.</summary>
    public const int MinSecretLength = 32;

    /// <summary>No secrets.</summary>
    public static readonly HubSecrets None = new(null, "no secret source");

    private HubSecrets(string? internalSecret, string? problem, string? discordId = null, string? discordSecret = null)
    {
        InternalSecret = internalSecret;
        Problem = problem;
        DiscordClientId = discordId;
        DiscordClientSecret = discordSecret;
    }

    /// <summary>The Discord application's client id (digits), or null: web sign-in is then unavailable.</summary>
    public string? DiscordClientId { get; }

    /// <summary>The Discord application's client secret, or null: web sign-in is then unavailable.</summary>
    public string? DiscordClientSecret { get; }

    /// <summary>Whether web sign-in can run: both Discord values are present.</summary>
    public bool HasDiscord => DiscordClientId is not null && DiscordClientSecret is not null;

    /// <summary>The internal API's bearer secret, or null when there is none (or it was refused).</summary>
    public string? InternalSecret { get; }

    /// <summary>Why there is no usable secret, for one log line; null when there is one.</summary>
    public string? Problem { get; }

    /// <summary>
    /// Reads the secrets named by <paramref name="source"/>: <c>stdin</c>, <c>file:PATH</c>, or empty / <c>none</c>.
    /// Standard input is read to its end once (at most <see cref="MaxBytes"/>, within 10 s).
    /// </summary>
    public static HubSecrets Load(string? source, Func<Stream>? stdin = null)
    {
        source = source?.Trim() ?? "";
        if (source.Length == 0 || source == "none")
        {
            return None;
        }
        try
        {
            if (source == "stdin")
            {
                using var stream = (stdin ?? Console.OpenStandardInput)();
                return Parse(ReadCapped(stream, TimeSpan.FromSeconds(10)));
            }
            if (source.StartsWith("file:", StringComparison.Ordinal))
            {
                using var stream = File.OpenRead(source["file:".Length..]);
                return Parse(ReadCapped(stream, TimeSpan.FromSeconds(10)));
            }
        }
        catch (Exception e) when (e is IOException or UnauthorizedAccessException or TimeoutException)
        {
            return new HubSecrets(null, "the secret source could not be read (" + e.GetType().Name + ")");
        }
        return new HubSecrets(null, "unknown secret source (stdin, file:PATH or none)");
    }

    /// <summary>
    /// Parses NAME=value lines and keeps the internal API's secret if it is usable, and the Discord pair if both are
    /// (the id digits, the secret printable ASCII); a later line wins.
    /// </summary>
    public static HubSecrets Parse(string text)
    {
        string? secret = null, discordId = null, discordSecret = null;
        foreach (var raw in text.Split('\n'))
        {
            var line = raw.Trim();
            if (line.Length == 0 || line[0] == '#')
            {
                continue;
            }
            var eq = line.IndexOf('=', StringComparison.Ordinal);
            if (eq <= 0)
            {
                continue;
            }
            var name = line[..eq].Trim();
            var value = line[(eq + 1)..].Trim();
            if (value.Length >= 2 && (value[0] == '"' || value[0] == '\'') && value[^1] == value[0])
            {
                value = value[1..^1];
            }
            switch (name)
            {
                case InternalSecretName: secret = value; break;
                case DiscordClientIdName: discordId = value; break;
                case DiscordClientSecretName: discordSecret = value; break;
            }
        }
        var idOk = discordId is { Length: > 0 and <= 20 } && discordId.All(char.IsAsciiDigit);
        var secretOk = discordSecret is { Length: > 0 and <= 256 } && discordSecret.All(c => c is >= '!' and <= '~');
        (discordId, discordSecret) = idOk && secretOk ? (discordId, discordSecret) : (null, null);
        if (secret is null)
        {
            return new HubSecrets(null, InternalSecretName + " is missing", discordId, discordSecret);
        }
        if (secret.Length < MinSecretLength || !secret.All(c => c is >= '!' and <= '~'))
        {
            return new HubSecrets(null, InternalSecretName + " is shorter than 32 characters or not printable ASCII",
                discordId, discordSecret);
        }
        return new HubSecrets(secret, null, discordId, discordSecret);
    }

    private static string ReadCapped(Stream stream, TimeSpan limit)
    {
        var buffer = new byte[MaxBytes];
        var task = Task.Run(() =>
        {
            var total = 0;
            int n;
            while (total < buffer.Length && (n = stream.Read(buffer, total, buffer.Length - total)) > 0)
            {
                total += n;
            }
            return total;
        });
        if (!task.Wait(limit))
        {
            throw new TimeoutException("the secret source did not end");
        }
        return Encoding.UTF8.GetString(buffer, 0, task.Result);
    }
}
