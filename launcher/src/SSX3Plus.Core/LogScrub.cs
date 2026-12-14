// The log scrub (DESIGN.md 1.1 rule 4, 5.4): host/plat/logfile.c's rule, which tests/scrub/scrub_vectors.txt pins
// for both (SSX3Plus.Tests and tests/scrub/scrub_check.c). Needles are texts replaced by a placeholder: the profile
// folder by "%USERPROFILE%" (Windows) or "~" (Linux), a disc image's path by "<disc>". A needle loses its trailing
// slashes, counts only at 3 characters or more (and under 520), is kept once, and the longer needles are tried first
// (a disc image inside the profile folder is <disc>); at most 8. On Windows ASCII letters match in either case and
// '/' matches '\'; on Linux the match is exact.
using System.Text;

namespace SSX3Plus.Core;

/// <summary>Replaces private texts (the user's profile folder, disc paths) in log lines.</summary>
public sealed class LogScrub(bool windowsRule)
{
    /// <summary>logfile.c's kNeedles and kNeedleLen.</summary>
    public const int MaxNeedles = 8, MaxNeedleLength = 520;

    readonly List<(string Text, string As)> _needles = [];
    readonly Lock _lock = new();

    /// <summary>The rule of this platform, with the profile folder as its first needle (logfile.c's
    /// PlatLogFileStart).</summary>
    public static LogScrub ForThisPlatform()
    {
        var s = new LogScrub(OperatingSystem.IsWindows());
        if (OperatingSystem.IsWindows())
            s.Add(Environment.GetEnvironmentVariable("USERPROFILE"), "%USERPROFILE%");
        else
            s.Add(Environment.GetEnvironmentVariable("HOME"), "~");
        return s;
    }

    /// <summary>logfile.c's AddNeedle.</summary>
    public void Add(string? text, string replacement)
    {
        if (text is null)
            return;
        int n = text.Length;
        while (n > 1 && (text[n - 1] == '\\' || text[n - 1] == '/'))
            n--;                                    // (a folder: its slash is the line's own)
        if (n < 3 || n >= MaxNeedleLength)
            return;
        var t = text[..n];
        lock (_lock) {
            if (_needles.Any(x => x.Text == t) || _needles.Count >= MaxNeedles)
                return;
            int i = _needles.Count;
            _needles.Add((t, replacement));
            for (; i > 0 && _needles[i - 1].Text.Length < _needles[i].Text.Length; i--)
                (_needles[i - 1], _needles[i]) = (_needles[i], _needles[i - 1]);
        }
    }

    /// <summary>logfile.c's PlatLogScrub.</summary>
    public string Apply(string line)
    {
        var sb = new StringBuilder(line.Length);
        lock (_lock) {
            for (int i = 0; i < line.Length;) {
                int k = 0;
                for (; k < _needles.Count; k++) {
                    var t = _needles[k].Text;
                    int j = 0;
                    while (j < t.Length && i + j < line.Length && Same(line[i + j], t[j]))
                        j++;
                    if (j == t.Length)
                        break;
                }
                if (k < _needles.Count) {
                    sb.Append(_needles[k].As);
                    i += _needles[k].Text.Length;
                } else {
                    sb.Append(line[i++]);
                }
            }
        }
        return sb.ToString();
    }

    bool Same(char a, char b)
    {
        if (windowsRule) {
            if (a is >= 'A' and <= 'Z') a = (char)(a - 'A' + 'a');
            if (b is >= 'A' and <= 'Z') b = (char)(b - 'A' + 'a');
            if (a == '/') a = '\\';
            if (b == '/') b = '\\';
        }
        return a == b;
    }
}
