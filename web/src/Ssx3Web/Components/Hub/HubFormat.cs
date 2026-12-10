using System.Globalization;

namespace Ssx3Web.Components.Hub;

/// <summary>
/// Round WB0 (WEB.md 5, 6.6 "Copy"): numbers the hub's way. Times are <c>m:ss.cc</c> from <c>time_ms</c> (the game
/// clock, 60 ticks a second), hundredths truncated as the game's clock shows them; gaps are <c>+m:ss.cc</c>; scores
/// are "1,234 pts".
/// </summary>
public static class HubFormat
{
    /// <summary>A time: 161080 ms is "2:41.08".</summary>
    public static string Time(long ms)
    {
        ArgumentOutOfRangeException.ThrowIfNegative(ms);
        var hundredths = ms / 10;
        var minutes = hundredths / 6000;
        var seconds = hundredths / 100 % 60;
        return string.Create(CultureInfo.InvariantCulture, $"{minutes}:{seconds:00}.{hundredths % 100:00}");
    }

    /// <summary>A gap behind the leader: 1370 ms is "+0:01.37".</summary>
    public static string Gap(long ms) => "+" + Time(ms);

    /// <summary>A score: 48210 is "48,210 pts".</summary>
    public static string Score(long points) =>
        points.ToString("N0", CultureInfo.InvariantCulture) + " pts";
}
