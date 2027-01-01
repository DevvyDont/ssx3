using Deque.AxeCore.Commons;
using Deque.AxeCore.Playwright;
using Microsoft.Playwright;
using Xunit;

namespace Ssx3Web.E2E;

/// <summary>
/// Round ACWEB (HUB.md 96, 97): the achievements against a real hub whose riders have some
/// (tests/Shared/seed_achievements.py): a rider half way (twelve wide letters, 1061), one with everything (1060), a new
/// one (1058), and one who hides their stats (1059), as themselves and as others see them, and the page of all. Axe clean
/// at 1440 and 390, nothing wider than the page, with a snapshot of each. It only reads.
/// </summary>
public sealed class AchievementsTests(SiteFixture site)
{
    [Theory]
    [InlineData(1440, 900)]
    [InlineData(390, 844)]
    public async Task A_rider_half_way_sees_the_nearest(int width, int height)
    {
        var page = await SignedInAsync(1061, width, height);
        var errors = SiteTests.WatchErrors(page);
        await GoAsync(page, "/riders/WWWWMMMMWWWW");
        await Assertions.Expect(page.Locator("[data-test=ach-chosen] li")).ToHaveCountAsync(3);
        await Assertions.Expect(page.Locator("[data-test=achievements] .ach-row")).ToHaveCountAsync(3);
        await Assertions.Expect(page.Locator("[data-test=xp-lines] tbody tr")).ToHaveCountAsync(10);
        await CheckAsync(page, errors, $"ach-half-profile-{width}");
        await page.Locator("[data-test=achievements]").GetByRole(AriaRole.Link, new() { Name = "All of them" }).ClickAsync();
        await Assertions.Expect(page.Locator(".ach-row")).ToHaveCountAsync(49);
        await CheckAsync(page, errors, $"ach-half-{width}");
        await page.Locator("[data-test=ach-groups]").GetByRole(AriaRole.Link, new() { Name = "Track Packs" }).ClickAsync();
        await Assertions.Expect(page.Locator("[data-test=ach-pack]")).ToHaveCountAsync(1);
        await CheckAsync(page, errors, $"ach-half-packs-{width}");
        await page.Context.CloseAsync();
    }

    [Theory]
    [InlineData(1440, 900)]
    [InlineData(390, 844)]
    public async Task Everything_a_new_rider_and_a_hidden_one(int width, int height)
    {
        var page = await SignedInAsync(1058, width, height);
        var errors = SiteTests.WatchErrors(page);
        await GoAsync(page, "/riders/Everything");
        await Assertions.Expect(page.Locator("[data-test=crest]")).ToBeVisibleAsync();
        await CheckAsync(page, errors, $"ach-full-profile-{width}");
        await GoAsync(page, "/riders/Everything/achievements?group=special");
        await Assertions.Expect(page.Locator("[data-test=ach-last-chair]")).ToContainTextAsync("Perfectionist");
        await CheckAsync(page, errors, $"ach-full-special-{width}");
        await GoAsync(page, "/riders/Slope51/achievements");
        await Assertions.Expect(page.Locator(".ach-row")).ToHaveCountAsync(49);
        await CheckAsync(page, errors, $"ach-new-{width}");
        await GoAsync(page, "/riders/Keeps_Quiet/achievements");
        await Assertions.Expect(page.Locator(".ach-row--done").First).ToContainTextAsync("Done");
        await Assertions.Expect(page.Locator(".ach-row:not(.ach-row--done)")).ToHaveCountAsync(0);
        await CheckAsync(page, errors, $"ach-hidden-{width}");
        await page.Context.CloseAsync();
    }

    [Theory]
    [InlineData(1440, 900)]
    [InlineData(390, 844)]
    public async Task The_page_of_all_is_for_everyone(int width, int height)
    {
        var page = await NewPageAsync(width, height);
        var errors = SiteTests.WatchErrors(page);
        await GoAsync(page, "/achievements");
        await Assertions.Expect(page.Locator("[data-test=ach-postcards]")).ToContainTextAsync("Coming later");
        await CheckAsync(page, errors, $"ach-all-{width}");
        await page.Context.CloseAsync();
    }

    private Task GoAsync(IPage page, string path) => page.GotoAsync(new Uri(site.AchievementsUrl, path).ToString());

    private async Task<IPage> NewPageAsync(int width, int height) => await (await site.Browser.NewContextAsync(
        new BrowserNewContextOptions { ViewportSize = new ViewportSize { Width = width, Height = height } })).NewPageAsync();

    private async Task<IPage> SignedInAsync(int account, int width, int height)
    {
        var page = await NewPageAsync(width, height);
        Assert.Equal("/account", await site.SignInAsync(page, FormattableString.Invariant($"{100000000000000000L + account}"),
            site.AchievementsUrl));
        return page;
    }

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
            Path = Path.Combine(site.SnapshotDir, $"{shot}.png"), FullPage = true, Animations = ScreenshotAnimations.Disabled,
        });
    }
}
