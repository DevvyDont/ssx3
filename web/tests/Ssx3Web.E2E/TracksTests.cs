using System.Net;
using Deque.AxeCore.Commons;
using Deque.AxeCore.Playwright;
using Microsoft.Playwright;
using Xunit;

namespace Ssx3Web.E2E;

/// <summary>
/// Round WB5b (WEB.md 4 "/tracks/{track}", 6.8): the tracks against the real hub on its fixture: the index's cards, a
/// track's illustration, top 5 and its 10 latest races, the links between a track, its board and a race, a match's
/// winner, 404s, and signed-in only while the site isn't public. Also round RD's Riders list on a profile. It only
/// reads, so it shares accounts 1044-1049 with PublicPagesTests and BoardsTests.
/// </summary>
[Collection(SiteFixture.HubState)]       // AdminTests' moderation takes a race-ara1 run off for a moment
public sealed class TracksTests(SiteFixture site)
{
    private static string Discord(int account) => (100000000000000000L + account).ToString(
        System.Globalization.CultureInfo.InvariantCulture);

    [Theory]
    [InlineData(1440, 900)]
    [InlineData(390, 844)]
    public async Task The_tracks_open_a_track_with_its_top_5_races_and_board(int width, int height)
    {
        var page = await SignedInAsync(1049, width, height);
        var errors = SiteTests.WatchErrors(page);
        await page.GotoAsync(new Uri(site.ProdUrl, "/leaderboards").ToString());
        await page.GetByRole(AriaRole.Link, new() { Name = "All tracks" }).ClickAsync();
        await Assertions.Expect(page.Locator(".hub-trackcard")).ToHaveCountAsync(20);
        await CheckAsync(page, errors, $"tracks-{width}");

        await page.Locator("[data-test=type-race]").GetByRole(AriaRole.Link, new() { Name = "Snow Jam" }).ClickAsync();
        await Assertions.Expect(page.Locator("[data-test=track] h2")).ToHaveTextAsync("Snow Jam");
        await Assertions.Expect(page.Locator("[data-test=track] img")).ToHaveAttributeAsync("src",
            new System.Text.RegularExpressions.Regex(@"art/tracks/snow-jam(\.[a-z0-9]+)?\.svg$"));
        var top = page.Locator("[data-test=top-race-ara1] .hub-row");
        await Assertions.Expect(top).ToHaveCountAsync(5);
        await Assertions.Expect(top.First).ToContainTextAsync("Zephyr");
        var recent = page.Locator("[data-test=recent] .hub-row");
        await Assertions.Expect(recent).ToHaveCountAsync(10);
        await Assertions.Expect(recent.First.Locator("a")).ToHaveAttributeAsync("href", "races/race15_37415_20261202-131600");
        await CheckAsync(page, errors, $"track-{width}");

        await page.GetByRole(AriaRole.Link, new() { Name = "The whole board" }).ClickAsync();
        await Assertions.Expect(page.Locator("[data-test=board-head] .hero__track")).ToHaveTextAsync("Snow Jam");
        await Assertions.Expect(page.Locator("[data-test=board-head] .hero__type")).ToContainTextAsync("Race");
        await page.GetByRole(AriaRole.Link, new() { Name = "The track: Snow Jam" }).ClickAsync();
        await Assertions.Expect(page).ToHaveURLAsync(new Uri(site.ProdUrl, "/tracks/snow-jam").ToString());
        await page.Context.CloseAsync();
    }

    [Fact]
    public async Task A_matchs_winner_is_on_its_track_and_its_result_links_back()
    {
        var page = await SignedInAsync(1047);
        await page.GotoAsync(new Uri(site.ProdUrl, "/tracks/crows-nest").ToString());
        var race = page.Locator("[data-test=recent] .hub-row");
        await Assertions.Expect(race).ToHaveCountAsync(1);
        await Assertions.Expect(race.Locator(".hub-row__name")).ToContainTextAsync("Kestrel");
        await Assertions.Expect(race).ToContainTextAsync("2 heats");
        await race.Locator("a").ClickAsync();
        await Assertions.Expect(page.Locator("[data-test=result]")).ToBeVisibleAsync();
        await page.GetByRole(AriaRole.Link, new() { Name = "More on Crow's Nest" }).ClickAsync();
        await Assertions.Expect(page).ToHaveURLAsync(new Uri(site.ProdUrl, "/tracks/crows-nest").ToString());

        foreach (var path in new[] { "/tracks/no-such-track", "/tracks/Snow%20Jam" })
        {
            var response = await page.GotoAsync(new Uri(site.ProdUrl, path).ToString());
            Assert.True(response!.Status == 404, $"{path}: {response.Status}\n{site.Logs()}");
        }
        await page.Context.CloseAsync();
    }

    [Fact]
    public async Task A_profile_shows_the_riders_list()
    {
        var page = await SignedInAsync(1046);
        await page.GotoAsync(new Uri(site.ProdUrl, "/riders/Zephyr").ToString());
        var riders = await page.Locator("[data-test=riders]").TextContentAsync();
        Assert.StartsWith("Riders: ", riders, StringComparison.Ordinal);
        Assert.Equal(6, riders!["Riders: ".Length..].Split(" · ").Length);
        await page.Context.CloseAsync();
    }

    [Fact]
    public async Task The_tracks_need_a_sign_in_while_the_site_isnt_public()
    {
        using var http = new HttpClient(new HttpClientHandler { AllowAutoRedirect = false, UseCookies = false });
        foreach (var path in new[] { "/tracks", "/tracks/snow-jam" })
        {
            using var answer = await http.GetAsync(new Uri(site.ProdUrl, path), TestContext.Current.CancellationToken);
            Assert.Equal(HttpStatusCode.Redirect, answer.StatusCode);
            Assert.Equal("/signin", new Uri(site.ProdUrl, answer.Headers.Location!).AbsolutePath);
        }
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
