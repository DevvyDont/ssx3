using System.Text;

namespace Ssx3Web.Hub;

/// <summary>
/// Round WB1 (WEB.md 3.6, 7 "Secrets"; HUB.md 40.1): the secrets the site needs, read once at start from
/// NAME=value lines, the hub's format: blank lines and <c>#</c> comments skipped, one pair of quotes around the
/// value stripped. Only the names the site uses are kept; the rest of the stream is dropped.
/// </summary>
public sealed class HubSecrets
{
    /// <summary>The internal API's bearer secret's name (the hub's too).</summary>
    public const string InternalSecretName = "SSX3_INTERNAL_SECRET";

    /// <summary>The most a secrets stream may hold, as the hub reads it.</summary>
    public const int MaxBytes = 64 * 1024;

    /// <summary>The shortest bearer secret either side accepts.</summary>
    public const int MinSecretLength = 32;

    /// <summary>No secrets.</summary>
    public static readonly HubSecrets None = new(null, "no secret source");

    private HubSecrets(string? internalSecret, string? problem)
    {
        InternalSecret = internalSecret;
        Problem = problem;
    }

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

    /// <summary>Parses NAME=value lines and keeps the internal API's secret if it is usable.</summary>
    public static HubSecrets Parse(string text)
    {
        string? secret = null;
        foreach (var raw in text.Split('\n'))
        {
            var line = raw.Trim();
            if (line.Length == 0 || line[0] == '#')
            {
                continue;
            }
            var eq = line.IndexOf('=', StringComparison.Ordinal);
            if (eq <= 0 || line[..eq].Trim() != InternalSecretName)
            {
                continue;
            }
            var value = line[(eq + 1)..].Trim();
            if (value.Length >= 2 && (value[0] == '"' || value[0] == '\'') && value[^1] == value[0])
            {
                value = value[1..^1];
            }
            secret = value;
        }
        if (secret is null)
        {
            return new HubSecrets(null, InternalSecretName + " is missing");
        }
        if (secret.Length < MinSecretLength || !secret.All(c => c is >= '!' and <= '~'))
        {
            return new HubSecrets(null, InternalSecretName + " is shorter than 32 characters or not printable ASCII");
        }
        return new HubSecrets(secret, null);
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
