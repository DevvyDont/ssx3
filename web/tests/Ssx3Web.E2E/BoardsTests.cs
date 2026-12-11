using System.Net;
using Deque.AxeCore.Commons;
using Deque.AxeCore.Playwright;
using Microsoft.Playwright;
using Xunit;

namespace Ssx3Web.E2E;

/// <summary>
/// Round WB5a (WEB.md 4 "/leaderboards", 5 "Leaderboards", LEADERBOARDS.md 9): the boards against the real hub on its
/// fixture: the index and its filters, a board of 58 riders over 3 pages with "Around you", a tie, a removed run left
/// out, the epochs, a profile's bests, home's highlights, 404s, and signed-in only while the site isn't public. It only
/// reads, so it shares accounts 1044-1049 with PublicPagesTests.
/// </summary>
[Collection(SiteFixture.HubState)]       // AdminTests' moderation takes a race-ara1 run off for a moment
public sealed class BoardsTests(SiteFixture site)
{
    private static string Discord(int account) => (100000000000000000L + account).ToString(
        System.Globalization.CultureInfo.InvariantCulture);

    [Theory]
    [InlineData(1440, 900)]
    [InlineData(390, 844)]
    public async Task The_index_opens_a_board_with_your_place_and_its_pages(int width, int height)
    {
        var page = await SignedInAsync(1044, width, height);
        var errors = SiteTests.WatchErrors(page);
        await page.GotoAsync(site.ProdUrl.ToString());
        await page.Locator(".site-nav").GetByRole(AriaRole.Link, new() { Name = "Leaderboards" }).ClickAsync();
        var peak1 = page.Locator("[data-test=peak-1]");
        await Assertions.Expect(peak1).ToContainTextAsync("Snow Jam - Race");
        await Assertions.Expect(page.GetByRole(AriaRole.Navigation, new() { Name = "Season" })).ToBeVisibleAsync();
        await CheckAsync(page, errors, $"leaderboards-{width}");

        await peak1.GetByRole(AriaRole.Link, new() { Name = "Snow Jam - Race" }).ClickAsync();
        var rows = page.Locator("[data-test=board] .hub-row");
        await Assertions.Expect(rows).ToHaveCountAsync(25);
        await Assertions.Expect(rows.First).ToContainTextAsync("Zephyr");
        await Assertions.Expect(page.Locator(".site-pager")).ToContainTextAsync("Page 1 of 3");
        var around = page.Locator("[data-test=around]");
        await Assertions.Expect(around.Locator(".hub-row--you")).ToContainTextAsync("Slope37");
        await Assertions.Expect(around.Locator(".hub-row--you .hub-place")).ToContainTextAsync("42");
        await CheckAsync(page, errors, $"board-{width}");

        await page.Locator(".site-pager").GetByRole(AriaRole.Link, new() { Name = "Next" }).ClickAsync();
        await Assertions.Expect(page.Locator(".site-pager")).ToContainTextAsync("Page 2 of 3");
        await Assertions.Expect(page.Locator("[data-test=board] .hub-row--you")).ToContainTextAsync("Slope37");
        await Assertions.Expect(page.Locator("[data-test=around]")).ToHaveCountAsync(0);
        await page.Context.CloseAsync();
    }

    [Fact]
    public async Task A_tie_shares_its_rank_and_a_removed_run_is_left_out()
    {
        var page = await SignedInAsync(1045);
        await page.GotoAsync(new Uri(site.ProdUrl, "/leaderboards/race-bra2").ToString());
        var places = page.Locator("[data-test=board] .hub-place");
        await Assertions.Expect(places).ToHaveCountAsync(3);
        Assert.Equal(["Place 1", "Place 1", "Place 3"], (await places.AllTextContentsAsync()).Select(t => t.Trim()));

        await page.GotoAsync(new Uri(site.ProdUrl, "/leaderboards/race-ara1?page=3").ToString());
        await Assertions.Expect(page.Locator("[data-test=board] .hub-row")).ToHaveCountAsync(8);   // 58 riders (1061 has only the removed run): 25+25+8
        await Assertions.Expect(page.Locator("[data-test=board]")).Not.ToContainTextAsync("Slope54");   // 1061's run removed
        await page.Context.CloseAsync();
    }

    [Fact]
    public async Task An_earlier_epoch_has_its_own_rows_and_unknown_boards_are_404()
    {
        var page = await SignedInAsync(1046);
        await page.GotoAsync(new Uri(site.ProdUrl, "/leaderboards?epoch=preview").ToString());
        await page.Locator("[data-test=peak-1]").GetByRole(AriaRole.Link, new() { Name = "Snow Jam - Race" }).ClickAsync();
        await Assertions.Expect(page).ToHaveURLAsync(new Uri(site.ProdUrl, "/leaderboards/race-ara1?epoch=preview").ToString());
        await Assertions.Expect(page.Locator("[data-test=board] .hub-row")).ToHaveCountAsync(2);

        foreach (var path in new[] { "/leaderboards/no-such-board", "/leaderboards/race-ara1?epoch=nope", "/leaderboards?epoch=nope" })
        {
            var response = await page.GotoAsync(new Uri(site.ProdUrl, path).ToString());
            Assert.True(response!.Status == 404, $"{path}: {response.Status}\n{site.Logs()}");
        }
        await page.Context.CloseAsync();
    }

    [Fact]
    public async Task A_profile_shows_its_bests_and_home_its_highlights()
    {
        var page = await SignedInAsync(1047);
        await page.GotoAsync(new Uri(site.ProdUrl, "/riders/Zephyr").ToString());
        var bests = page.Locator("[data-test=bests] .hub-row");
        await Assertions.Expect(bests.Filter(new() { HasText = "Snow Jam - Race" })).ToContainTextAsync("#1 of 58");
        await bests.Filter(new() { HasText = "Crow's Nest - Big Air" }).GetByRole(AriaRole.Link, new() { Name = "Crow's Nest - Big Air" }).ClickAsync();
        await Assertions.Expect(page).ToHaveURLAsync(new Uri(site.ProdUrl, "/leaderboards/bigair-aba1").ToString());

        await page.GotoAsync(site.ProdUrl.ToString());
        await Assertions.Expect(page.Locator("[data-test=highlights] h3")).ToHaveCountAsync(3);
        await page.Context.CloseAsync();
    }

    [Fact]
    public async Task The_boards_need_a_sign_in_while_the_site_isnt_public()
    {
        using var http = new HttpClient(new HttpClientHandler { AllowAutoRedirect = false, UseCookies = false });
        foreach (var path in new[] { "/leaderboards", "/leaderboards/race-ara1" })
        {
            using var answer = await http.GetAsync(new Uri(site.ProdUrl, path), TestContext.Current.CancellationToken);
            Assert.Equal(HttpStatusCode.Redirect, answer.StatusCode);
            Assert.Equal("/signin", new Uri(site.ProdUrl, answer.Headers.Location!).AbsolutePath);
        }
        using var home = await http.GetAsync(site.ProdUrl, TestContext.Current.CancellationToken);
        var html = await home.Content.ReadAsStringAsync(TestContext.Current.CancellationToken);
        Assert.DoesNotContain("leaderboards", html, StringComparison.Ordinal);
    }

    private async Task<IPage> SignedInAsync(int account, int width = 1440, int height = 900)
    {
        var context = await site.Browser.NewContextAsync(new BrowserNewContextOptions
        {
            ViewportSize = new ViewportSize { Width = width, Height = height },
        });
        var page = await context.NewPageAsync();
        Assert.Equal("/account", await site.SignInAsync(page, Discord(account)));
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
            Path = Path.Combine(site.SnapshotDir, $"{shot}-hub.png"),
            FullPage = true,
            Animations = ScreenshotAnimations.Disabled,
        });
    }
}
