// Round L1B (DESIGN.md 1.2): %APPDATA%\SSX3\disc.ini, the disc images the game reads (iso_path: SSX 3's; tricky_path,
// ssx_path: the Track Packs' discs). The launcher reads it and writes it as host/plat/discini.c does, so either
// program's file reads the same in the other:
//   - a line sets a key when it reads, after optional spaces or tabs, the key, optional spaces or tabs, '=', then the
//     value (spaces, tabs and a CR trimmed); the first such line with a value wins;
//   - setting a key rewrites the file: the first line of that key becomes "key = value", later ones go, every other
//     line stays (its CR dropped) and each line ends in LF; a missing file starts with the game's two comment lines;
//   - written atomically (a flushed temporary file, then a replacing rename).
// The launcher never writes it while a game runs (R-18): the caller checks.
using System.Text;

namespace SSX3Plus.Core;

/// <summary>disc.ini's keys and its rules.</summary>
public static class DiscIni
{
    public const string IsoKey = "iso_path";

    /// <summary>The game's first lines for a new file (discini.c PlatDiscIniSet).</summary>
    public const string NewHeader = "; SSX 3: the disc images the game reads (iso_path: SSX 3; tricky_path, ssx_path: "
                                    + "the Track Packs' discs).\n; Change a path here, or delete this file to be "
                                    + "asked again.\n";

    /// <summary>The value <paramref name="key"/> has in <paramref name="text"/>, or null.</summary>
    public static string? Get(string? text, string key)
    {
        if (text is null)
            return null;
        foreach (var line in text.Split('\n'))
            if (ValueOf(line, key) is { Length: > 0 } v)
                return v;
        return null;
    }

    /// <summary><paramref name="text"/> (null: no file) with <paramref name="key"/> set to <paramref name="value"/>,
    /// as discini.c writes it.</summary>
    public static string Set(string? text, string key, string value)
    {
        if (value.Contains('\n') || value.Contains('\r'))
            throw new ArgumentException("a path with a line break");
        var sb = new StringBuilder();
        if (text is null)
            sb.Append(NewHeader);
        bool done = false;
        if (text is not null) {
            var lines = text.Split('\n');
            int count = text.EndsWith('\n') ? lines.Length - 1 : lines.Length;     // C's loop stops at the final ""
            for (int i = 0; i < count; i++) {
                var s = lines[i];
                if (ValueOf(s, key) is not null) {
                    if (!done)
                        sb.Append(key).Append(" = ").Append(value).Append('\n');
                    done = true;
                } else {
                    sb.Append(s.TrimEnd('\r')).Append('\n');
                }
            }
        }
        if (!done)
            sb.Append(key).Append(" = ").Append(value).Append('\n');
        return sb.ToString();
    }

    /// <summary>The file's text, or null when it is missing.</summary>
    public static string? Read(string path)
    {
        try {
            return new UTF8Encoding(false, false).GetString(File.ReadAllBytes(path));
        } catch (FileNotFoundException) {
            return null;
        } catch (DirectoryNotFoundException) {
            return null;
        }
    }

    /// <summary>Sets <paramref name="key"/> in the file at <paramref name="path"/>, atomically.</summary>
    public static void Write(string path, string key, string value) =>
        AtomicFile.Write(path, new UTF8Encoding(false).GetBytes(Set(Read(path), key, value)));

    // discini.c ValueOf: the value when line s sets key, else null
    static string? ValueOf(string s, string key)
    {
        int i = 0;
        while (i < s.Length && s[i] is ' ' or '\t')
            i++;
        if (string.CompareOrdinal(s, i, key, 0, key.Length) != 0 || s.Length - i < key.Length)
            return null;
        i += key.Length;
        while (i < s.Length && s[i] is ' ' or '\t')
            i++;
        if (i >= s.Length || s[i] != '=')
            return null;
        i++;
        while (i < s.Length && s[i] is ' ' or '\t')
            i++;
        return s[i..].TrimEnd('\r', ' ', '\t');
    }
}
