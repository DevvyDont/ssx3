using System.Text.RegularExpressions;
using Deque.AxeCore.Commons;
using Deque.AxeCore.Playwright;
using Microsoft.Playwright;
using Xunit;

namespace Ssx3Web.E2E;

/// <summary>
/// Round RP4 (REPLAYS.md 4, 7, 13; WEB.md 6.16): the replay codes against the real hub on its fixture (HUB.md 40.7:
/// every race has a replay; the 2-heat Big Air Jam's is removed by ops): a board's podium and rows carry their runs'
/// codes (a column at 1440, under the name at 390), Copy puts the code on the clipboard and says "Copied", the record's
/// race shows the same code, the removed one shows none; a profile's recent races carry theirs, and a rider who hides
/// their stats shows others none; the root admin restores the removed replay from the race's admin page (the public
/// page shows its code), removes it again (gone), and the moderation log names both. Axe clean at 1440 and 390, with
/// a snapshot of each state. Signed in as 1009 (Slope02) and 1003 (Nimbus, whose stats the fixture hides), read only.
/// </summary>
[Collection(SiteFixture.HubState)]       // the replay's restore and removal change what the other tests could see
public sealed partial class ReplayTests(SiteFixture site)
{
    private const string HeatsRace = "race14_37414_20261202-130600";      // the fixture's 2-heat Big Air Jam
    private const string RemovedCode = "J2SN-SGUB";                         // its replay, removed by ops

    private static string Discord(int account) => (100000000000000000L + account).ToString(
        System.Globalization.CultureInfo.InvariantCulture);

    [Theory]
    [InlineData(1440, 900)]
    [InlineData(390, 844)]
    public async Task A_boards_codes_copy_and_name_the_same_race(int width, int height)
    {
        var page = await SignedInAsync(1009, width, height);
        var errors = SiteTests.WatchErrors(page);
        await page.GotoAsync(new Uri(site.ProdUrl, "/leaderboards/race-ara1").ToString());

        var record = page.Locator("[data-test=podium-place]").First;
        var chip = record.Locator("[data-test=replay]");
        await Assertions.Expect(chip).ToBeVisibleAsync();
        var code = (await chip.Locator("[data-copy-code]").TextContentAsync())!;
        Assert.Matches(Code(), code);
        var rows = page.Locator("[data-test=places] tbody tr");
        await Assertions.Expect(rows.First.Locator("[data-test=replay]:visible")).ToHaveCountAsync(1);
        await Assertions.Expect(page.Locator("[data-test=places] th.bp-col-replay")).ToBeVisibleAsync(
            new() { Visible = width > 640 });
        await CheckAsync(page, errors, $"replay-board-{width}");

        var copy = chip.GetByRole(AriaRole.Button, new() { Name = $"Copy replay code {code}" });
        await copy.ClickAsync();
        await Assertions.Expect(chip.Locator("[data-copy-label]")).ToHaveTextAsync("Copied");
        await Assertions.Expect(chip.Locator("[data-copy-status]")).ToHaveTextAsync("Copied");
        Assert.Equal(code, await page.EvaluateAsync<string>("navigator.clipboard.readText()"));
        await Assertions.Expect(chip.Locator("[data-copy-label]")).ToHaveTextAsync("Copy", new() { Timeout = 5000 });
        await Assertions.Expect(chip.Locator("[data-copy-status]")).ToHaveTextAsync("");

        await record.Locator(".podium__value a").ClickAsync();
        await Assertions.Expect(page).ToHaveURLAsync(new Regex(@"/events/race\d+_"));
        var line = page.Locator("[data-test=race-replay]");
        await Assertions.Expect(line.Locator(".replay__label")).ToHaveTextAsync("Replay");
        await Assertions.Expect(line.Locator("[data-copy-code]")).ToHaveTextAsync(code);
        await CheckAsync(page, errors, $"replay-race-{width}");

        await page.GotoAsync(new Uri(site.ProdUrl, "/events/" + HeatsRace).ToString());
        await Assertions.Expect(page.Locator("[data-test=heats]")).ToBeVisibleAsync();
        await Assertions.Expect(page.Locator("[data-test=replay]")).ToHaveCountAsync(0);
        await page.Context.CloseAsync();
    }

    [Theory]
    [InlineData(1440, 900)]
    [InlineData(390, 844)]
    public async Task A_profiles_recent_races_carry_codes_and_a_hidden_rider_shows_none(int width, int height)
    {
        var page = await SignedInAsync(1009, width, height);
        var errors = SiteTests.WatchErrors(page);
        await page.GotoAsync(new Uri(site.ProdUrl, "/riders/Slope01").ToString());
        var row = page.Locator("[data-test=recent] .hub-row--after").First;
        var chip = row.Locator(".hub-row__after [data-test=replay]");
        await Assertions.Expect(chip).ToBeVisibleAsync();
        Assert.Matches(Code(), (await chip.Locator("[data-copy-code]").TextContentAsync())!);
        await Assertions.Expect(row.Locator("a.hub-row__link"))
            .ToHaveAttributeAsync("href", new Regex(@"^events/race\d+_"));
        await Assertions.Expect(row.Locator("a button, a [data-test=replay]")).ToHaveCountAsync(0);
        await CheckAsync(page, errors, $"replay-profile-{width}");

        await page.GotoAsync(new Uri(site.ProdUrl, "/riders/Nimbus").ToString());
        await Assertions.Expect(page.Locator("[data-test=private]"))
            .ToContainTextAsync("Nimbus keeps their stats private.");
        await Assertions.Expect(page.Locator("[data-test=replay]")).ToHaveCountAsync(0);
        await page.Context.CloseAsync();

        var own = await SignedInAsync(1003, width, height);
        await own.GotoAsync(new Uri(site.ProdUrl, "/riders/Nimbus").ToString());
        await Assertions.Expect(own.Locator("[data-test=only-you]")).ToBeVisibleAsync();
        await Assertions.Expect(own.Locator("[data-test=recent] [data-test=replay]").First).ToBeVisibleAsync();
        await own.Context.CloseAsync();
    }

    [Fact]
    public async Task The_root_admin_restores_and_removes_a_replay_from_the_races_admin_page()
    {
        var admin = await SignedInAsync(SiteFixture.RootAdminDiscordId);
        await GotoLiveAsync(admin, "/admin/events/" + HeatsRace);
        var panel = admin.Locator("[data-test=replay-admin]");
        await Assertions.Expect(panel.Locator(".hub-chip")).ToHaveTextAsync("Removed");
        await Assertions.Expect(panel).ToContainTextAsync("by ops: fixture: a removed replay");
        await Assertions.Expect(panel.Locator("code")).ToHaveTextAsync(RemovedCode);
        await CheckAsync(admin, [], "replay-admin-removed-1440");

        var viewer = await SignedInAsync(1009);
        await viewer.GotoAsync(new Uri(site.ProdUrl, "/events/" + HeatsRace).ToString());
        await Assertions.Expect(viewer.Locator("[data-test=result]")).ToBeVisibleAsync();
        await Assertions.Expect(viewer.Locator("[data-test=replay]")).ToHaveCountAsync(0);

        await panel.GetByRole(AriaRole.Button, new() { Name = "Restore replay" }).ClickAsync();
        await ConfirmAsync(admin, "Restore the replay?", "e2e: restored for the check");
        await Assertions.Expect(admin.Locator(".hub-toast")).ToHaveTextAsync("Replay restored");
        await Assertions.Expect(panel.Locator(".hub-chip")).ToHaveTextAsync("Ready");
        await Assertions.Expect(panel.Locator("[data-copy-code]")).ToHaveTextAsync(RemovedCode);
        await CheckAsync(admin, [], "replay-admin-ready-1440");
        await viewer.ReloadAsync();
        await Assertions.Expect(viewer.Locator("[data-test=race-replay] [data-copy-code]"))
            .ToHaveTextAsync(RemovedCode);

        var phone = await SignedInAsync(SiteFixture.RootAdminDiscordId, 390, 844);
        await GotoLiveAsync(phone, "/admin/events/" + HeatsRace);
        await Assertions.Expect(phone.Locator("[data-test=replay-admin] .hub-chip")).ToHaveTextAsync("Ready");
        await CheckAsync(phone, [], "replay-admin-ready-390");
        await phone.Context.CloseAsync();

        await panel.GetByRole(AriaRole.Button, new() { Name = "Remove replay" }).ClickAsync();
        await ConfirmAsync(admin, "Remove the replay?", "e2e: removed again after the check");
        await Assertions.Expect(admin.Locator(".hub-toast")).ToHaveTextAsync("Replay removed");
        await Assertions.Expect(panel.Locator(".hub-chip")).ToHaveTextAsync("Removed");
        await Assertions.Expect(panel).ToContainTextAsync("e2e: removed again after the check");
        await viewer.ReloadAsync();
        await Assertions.Expect(viewer.Locator("[data-test=result]")).ToBeVisibleAsync();
        await Assertions.Expect(viewer.Locator("[data-test=replay]")).ToHaveCountAsync(0);
        await viewer.Context.CloseAsync();

        await GotoLiveAsync(admin, "/admin/boards");
        var log = admin.Locator("[data-test=modlog] tbody tr");
        await Assertions.Expect(log.First).ToContainTextAsync("Removed replay " + RemovedCode);
        await Assertions.Expect(log.Nth(1)).ToContainTextAsync("Restored replay " + RemovedCode);
        await Assertions.Expect(log.Nth(1)).ToContainTextAsync("e2e: restored for the check");
        await admin.Context.CloseAsync();
    }

    /// <summary>A signed-in page whose clipboard the tests may read.</summary>
    private Task<IPage> SignedInAsync(int account, int width = 1440, int height = 900) =>
        SignedInAsync(Discord(account), width, height);

    private async Task<IPage> SignedInAsync(string discordId, int width = 1440, int height = 900)
    {
        var context = await site.Browser.NewContextAsync(new BrowserNewContextOptions
        {
            ViewportSize = new ViewportSize { Width = width, Height = height },
            Permissions = ["clipboard-read", "clipboard-write"],
        });
        var page = await context.NewPageAsync();
        Assert.Equal("/account", await site.SignInAsync(page, discordId));
        return page;
    }

    private async Task GotoLiveAsync(IPage page, string path)
    {
        await page.GotoAsync(new Uri(site.ProdUrl, path).ToString());
        await page.Locator(".admin[data-live=ready]").WaitForAsync();
    }

    /// <summary>Fills the reason in the open confirm dialog titled <paramref name="title"/> and confirms.</summary>
    private static async Task ConfirmAsync(IPage page, string title, string reason)
    {
        var dialog = page.GetByRole(AriaRole.Dialog, new() { Name = title });
        await Assertions.Expect(dialog).ToBeVisibleAsync();
        await dialog.GetByLabel("Reason").FillAsync(reason);
        await dialog.Locator("[data-test=confirm]").ClickAsync();
        await Assertions.Expect(dialog).ToBeHiddenAsync();
    }

    /// <summary>axe, no console errors, nothing wider than the viewport, and a snapshot named <paramref name="shot"/>.
    /// </summary>
    private async Task CheckAsync(IPage page, List<string> errors, string shot)
    {
        await page.EvaluateAsync("document.fonts.ready");
        var result = await page.RunAxe(new AxeRunOptions { RunOnly = RunOnlyOptions.Tags(SiteTests.AxeTags) });
        Assert.True(result.Violations.Length == 0, SiteTests.Describe(result.Violations));
        Assert.True(errors.Count == 0, string.Join("\n", errors));
        var wide = await page.EvaluateAsync<string[]>(SiteTests.OverflowScript);
        Assert.True(wide.Length == 0, "Wider than the viewport:\n" + string.Join("\n", wide));
        Directory.CreateDirectory(site.SnapshotDir);
        await page.ScreenshotAsync(new PageScreenshotOptions
        {
            Path = Path.Combine(site.SnapshotDir, $"{shot}-hub.png"),
            FullPage = true,
            Animations = ScreenshotAnimations.Disabled,
        });
    }

    [GeneratedRegex("^[A-HJKMNP-Z2-9]{4}-[A-HJKMNP-Z2-9]{4}$")]
    private static partial Regex Code();
}
