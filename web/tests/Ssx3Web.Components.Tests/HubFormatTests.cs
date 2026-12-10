using Ssx3Web.Components.Hub;
using Xunit;

namespace Ssx3Web.Components.Tests;

/// <summary>Round WB0 (WEB.md 5, 6.6): times, gaps and scores the hub's way.</summary>
public sealed class HubFormatTests
{
    [Theory]
    [InlineData(0, "0:00.00")]
    [InlineData(161080, "2:41.08")]
    [InlineData(159719, "2:39.71")]
    [InlineData(59999, "0:59.99")]
    [InlineData(3600000, "60:00.00")]
    public void Time_is_minutes_seconds_hundredths(long ms, string expected) =>
        Assert.Equal(expected, HubFormat.Time(ms));

    [Fact]
    public void Gap_has_a_plus() => Assert.Equal("+0:01.37", HubFormat.Gap(1370));

    [Fact]
    public void Score_has_thousands_and_pts() => Assert.Equal("48,210 pts", HubFormat.Score(48210));

    [Fact]
    public void Negative_time_throws() => Assert.Throws<ArgumentOutOfRangeException>(() => HubFormat.Time(-1));
}
