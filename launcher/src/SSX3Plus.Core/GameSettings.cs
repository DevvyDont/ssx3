// Round LC1: the one setting of the game's the launcher reads, never writes: button_prompts in settings.ini of the
// game's save folder (host/plat/settings.c; docs/port/SETTINGS.md), the button pictures the player chose for the game,
// so the launcher's controller prompts are the same ones.
using System.Text;

namespace SSX3Plus.Core;

/// <summary>The game's settings.ini, read only.</summary>
public static class GameSettings
{
    const int MaxBytes = 1 << 20;

    /// <summary>settings.ini's <paramref name="key"/>: the value without its "; comment", or null (no file, no
    /// line, an unreadable file).</summary>
    public static string? Read(string saveRoot, string key)
    {
        try {
            var path = Path.Combine(saveRoot, "settings.ini");
            if (new FileInfo(path) is not { Exists: true, Length: <= MaxBytes })
                return null;
            using var f = new FileStream(path, FileMode.Open, FileAccess.Read, FileShare.ReadWrite | FileShare.Delete);
            using var r = new StreamReader(f, Encoding.UTF8);
            return Value(r.ReadToEnd(), key);
        } catch (Exception e) when (e is IOException or UnauthorizedAccessException) {
            return null;
        }
    }

    /// <summary><paramref name="text"/>'s line "key = value ; comment" (the last one wins, as in the game).</summary>
    public static string? Value(string text, string key)
    {
        string? v = null;
        foreach (var raw in text.Split('\n')) {
            var line = raw;
            int c = line.IndexOf(';', StringComparison.Ordinal);
            if (c >= 0)
                line = line[..c];
            int eq = line.IndexOf('=', StringComparison.Ordinal);
            if (eq > 0 && line[..eq].Trim() == key)
                v = line[(eq + 1)..].Trim();
        }
        return v;
    }
}
