// The launcher's small text files (state.txt, release.txt, launcher.ini; DESIGN.md 2.2, 3.1): "key=value" lines in
// UTF-8, '#' comments and blank lines skipped, CRLF or LF. Strict: a line with no '=', a key that isn't lower-case
// ASCII, a key given twice, a control character or a file over 64 KB makes the whole file malformed. Keys the
// reader doesn't know are kept and ignored (a newer launcher may add some).
using System.Text;

namespace SSX3Plus.Core;

/// <summary>A file that could not be read as "key=value" lines; <see cref="Exception.Message"/> says why.</summary>
public sealed class MalformedFileException(string message) : Exception(message);

/// <summary>Parses and formats the launcher's "key=value" text files.</summary>
public static class KeyValueText
{
    /// <summary>The largest file read (the launcher's own files are a few hundred bytes).</summary>
    public const int MaxBytes = 64 * 1024;

    /// <summary>Parses <paramref name="bytes"/>; throws <see cref="MalformedFileException"/>.</summary>
    public static IReadOnlyDictionary<string, string> Parse(ReadOnlySpan<byte> bytes)
    {
        if (bytes.Length > MaxBytes)
            throw new MalformedFileException($"larger than {MaxBytes} bytes");
        if (bytes.StartsWith("\uFEFF"u8))
            bytes = bytes[3..];                     // Notepad's BOM, in a launcher.ini edited by hand
        string text;
        try {
            text = new UTF8Encoding(false, true).GetString(bytes);
        } catch (DecoderFallbackException) {
            throw new MalformedFileException("not UTF-8");
        }
        var map = new Dictionary<string, string>(StringComparer.Ordinal);
        int lineNo = 0;
        foreach (var raw in text.Split('\n')) {
            lineNo++;
            var line = raw.EndsWith('\r') ? raw[..^1] : raw;
            if (line.Trim().Length == 0 || line.TrimStart().StartsWith('#'))
                continue;
            int eq = line.IndexOf('=');
            if (eq < 0)
                throw new MalformedFileException($"line {lineNo}: no '='");
            var key = line[..eq].Trim();
            var value = line[(eq + 1)..].Trim(' ', '\t');
            if (!IsKey(key))
                throw new MalformedFileException($"line {lineNo}: the key '{key}' is not [a-z][a-z0-9_]*");
            if (value.Any(char.IsControl))
                throw new MalformedFileException($"line {lineNo}: a control character in {key}'s value");
            if (!map.TryAdd(key, value))
                throw new MalformedFileException($"line {lineNo}: {key} given twice");
        }
        return map;
    }

    /// <summary>The lines "key=value" in order, after the comment lines of <paramref name="header"/>.</summary>
    public static byte[] Format(string header, IEnumerable<KeyValuePair<string, string>> pairs)
    {
        var sb = new StringBuilder();
        foreach (var h in header.Split('\n'))
            sb.Append("# ").Append(h).Append('\n');
        foreach (var (k, v) in pairs) {
            if (!IsKey(k) || v.Any(char.IsControl) || v != v.Trim(' ', '\t'))
                throw new ArgumentException($"not writable: {k}");
            sb.Append(k).Append('=').Append(v).Append('\n');
        }
        return new UTF8Encoding(false).GetBytes(sb.ToString());
    }

    /// <summary>The value of <paramref name="key"/>, or a <see cref="MalformedFileException"/> naming it.</summary>
    public static string Require(IReadOnlyDictionary<string, string> map, string key) =>
        map.TryGetValue(key, out var v) ? v : throw new MalformedFileException($"{key} is missing");

    static bool IsKey(string k) =>
        k.Length is > 0 and <= 64 && k[0] is >= 'a' and <= 'z'
        && k.All(c => c is >= 'a' and <= 'z' or >= '0' and <= '9' or '_');
}
