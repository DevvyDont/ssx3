// The values the launcher's files carry, checked before any of them becomes part of a path or a process's start.
using System.Text.RegularExpressions;

namespace SSX3Plus.Core;

/// <summary>Checks on ids, versions and channels.</summary>
public static partial class Names
{
    /// <summary>A game build id that is also a safe folder name under game\ (DESIGN.md 3.1): "0.8.0-alpha+3f2a91c0",
    /// "0.7.3-alpha.dev+2fd4882f.local", alpha 1's "a1-579dd0a6-713e6c8d". ASCII letters, digits, '.', '+', '-';
    /// starts and ends with a letter or digit; no ".."; not a Windows device name.</summary>
    public static bool IsGameId(string s) =>
        GameIdRe().IsMatch(s) && !s.Contains("..", StringComparison.Ordinal) && !IsDeviceName(s);

    /// <summary>The launcher's version, launcher/VERSION: MAJOR.MINOR.PATCH.</summary>
    public static bool IsLauncherVersion(string s) => VersionRe().IsMatch(s);

    /// <summary>An update channel ("alpha").</summary>
    public static bool IsChannel(string s) => ChannelRe().IsMatch(s);

    /// <summary>The converter's version: 64 lower-case hex digits, the BLAKE2b-256 of its sources (converter/VERSION,
    /// tools/tracks/convert_pack.py --version; notes show its first 16).</summary>
    public static bool IsConverter(string s) => ConverterRe().IsMatch(s);

    /// <summary>A label as the game's corner shows it ("ALPHA 0.8.0 (3f2a91c0)"): 1 to 64 printable ASCII.</summary>
    public static bool IsLabel(string s) => s.Length is > 0 and <= 64 && s.All(c => c is >= ' ' and <= '~');

    /// <summary>A sequence number: decimal, no sign, no leading zero, below 10^18.</summary>
    public static bool TryParseSeq(string s, out long seq)
    {
        seq = 0;
        return SeqRe().IsMatch(s) && long.TryParse(s, System.Globalization.NumberStyles.None,
                                                   System.Globalization.CultureInfo.InvariantCulture, out seq);
    }

    static bool IsDeviceName(string s)
    {
        var stem = s.Split('.')[0].ToUpperInvariant();
        return stem is "CON" or "PRN" or "AUX" or "NUL" || (stem.Length == 4 && (stem.StartsWith("COM")
               || stem.StartsWith("LPT")) && stem[3] is >= '0' and <= '9');
    }

    [GeneratedRegex(@"^[0-9A-Za-z](?:[0-9A-Za-z.+\-]{0,62}[0-9A-Za-z])?$")] private static partial Regex GameIdRe();
    [GeneratedRegex(@"^(?:0|[1-9][0-9]{0,3})\.(?:0|[1-9][0-9]{0,3})\.(?:0|[1-9][0-9]{0,3})$")]
    private static partial Regex VersionRe();
    [GeneratedRegex(@"^[a-z][a-z0-9\-]{0,31}$")] private static partial Regex ChannelRe();
    [GeneratedRegex(@"^[0-9a-f]{64}\z")] private static partial Regex ConverterRe();
    [GeneratedRegex(@"^(?:0|[1-9][0-9]{0,17})$")] private static partial Regex SeqRe();
}
