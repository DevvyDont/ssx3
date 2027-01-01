using System.Diagnostics;
using Ssx3Web.Hub;
using Ssx3Web.TestSupport;
using Xunit;

namespace Ssx3Web.Contract.Tests;

/// <summary>Round ACWEB: the site's list of achievements (AchievementList.g.cs) is the hub's (achievements.json), and
/// the site's client reads the hub's replies for riders who have some.</summary>
public sealed class AchievementTests
{
    [Fact]
    public async Task The_generated_list_agrees_with_the_hubs()
    {
        var info = new ProcessStartInfo("python3") { RedirectStandardOutput = true, UseShellExecute = false };
        info.ArgumentList.Add(Path.Combine(Repo.Root, "tools", "online", "gen_achievements.py"));
        info.ArgumentList.Add("--check");
        using var process = Process.Start(info)!;
        var said = await process.StandardOutput.ReadToEndAsync(TestContext.Current.CancellationToken);
        await process.WaitForExitAsync(TestContext.Current.CancellationToken);
        Assert.True(process.ExitCode == 0, said);
        Assert.Contains("AchievementList.g.cs", said, StringComparison.Ordinal);    // (it looked at the site's)
    }

    [Fact]
    public async Task Client_reads_what_a_rider_wears_and_has_achieved()
    {
        var cancel = TestContext.Current.CancellationToken;
        await using var hub = await HubProcess.StartAsync(writes: false, cancel, achievements: true);
        var client = new HubClient(new HttpClient(HubConnection.CreateHandler(hub.SocketPath, TimeSpan.FromSeconds(5)))
            {
                BaseAddress = HubConnection.BaseAddress,
            },
            HubSecrets.Parse($"{HubSecrets.InternalSecretName}={hub.Secret}"),
            Microsoft.Extensions.Logging.Abstractions.NullLogger<HubClient>.Instance);

        var all = (await client.GetProfileAsync(1060, 1060, null, cancel)).Value!;
        Assert.Equal((49, 49, 98), (all.Achievements!.Bars.Main.Done, all.Achievements.Bars.Main.Of,
            all.Achievements.Bars.Main.Steps));
        Assert.Equal(("rope", "two-up", "snowfall", "last-chair"), (all.Rider.Look!.Nameplate, all.Rider.Look.Mark,
            all.Rider.Look.Banner, all.Rider.Look.Frame));
        Assert.True(all.Achievements.Special["last-chair"] > 0);
        Assert.Equal(54, all.Achievements.List.Count);
        Assert.Equal(["last-chair", "field-guide", "whole-mountain"], all.Achievements.Shown);
        Assert.Contains(all.Private!.XpLines!, l => l is { Reason: "achievement", RunKey: null, Achievement: not null });

        var half = (await client.GetProfileAsync(1061, null, null, cancel)).Value!.Achievements!;
        Assert.InRange(half.Bars.Main.Done, 15, 35);
        Assert.Equal((361, 2), (half.List["regular-business"].N, half.List["podium-regular"].At.Count));

        var hidden = (await client.GetProfileAsync(1059, 1061, null, cancel)).Value!.Achievements!;
        Assert.NotEmpty(hidden.List);
        Assert.All(hidden.List.Values, x => Assert.True(x.Step > 0 && x.At.Count == 0));
    }
}
