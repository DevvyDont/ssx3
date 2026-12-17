using System.Net;
using System.Text.RegularExpressions;
using Deque.AxeCore.Commons;
using Deque.AxeCore.Playwright;
using Microsoft.Playwright;
using Xunit;

namespace Ssx3Web.E2E;

/// <summary>
/// Round WT (WEB.md 6.18): the track pages are gone, against the real hub on its fixture: their old addresses move for
/// good (301) to the course's tile on the leaderboards, for anyone; a profile's course opens its tile; a race links
/// its board only; a two-board course's captions are Race and Freestyle (the backcountry filter, axe at 1440 and 390,
/// with snapshots). Also round RD's Riders list on a profile. It only reads, so it shares accounts 1044-1049 with
/// PublicPagesTests and BoardsTests.
/// </summary>
[Collection(SiteFixture.HubState)]       // AdminTests' moderation takes a race-ara1 run off for a moment
public sealed class TracksTests(SiteFixture site)
{
    private static string Discord(int account) => (100000000000000000L + account).ToString(
        System.Globalization.CultureInfo.InvariantCulture);

    [Fact]
    public async Task The_old_track_addresses_move_for_good_to_the_courses_tile()
    {
        using var http = new HttpClient(new HttpClientHandler { AllowAutoRedirect = false, UseCookies = false });
        var moves = new (string From, string To)[]
        {
            ("/tracks", "/leaderboards"),
            ("/tracks/snow-jam", "/leaderboards#tile-ssx3-snow-jam"),
            ("/tracks/crows-nest", "/leaderboards#tile-ssx3-crows-nest"),
            ("/tracks/tricky/garibaldi", "/leaderboards?game=tricky#tile-tricky-garibaldi"),
            ("/tracks/ssx-2000/snow-dream", "/leaderboards?game=ssx#tile-ssx-snow-dream"),
            ("/tracks/no-such-track", "/leaderboards"),
            ("/tracks/Snow%20Jam", "/leaderboards"),
            ("/tracks/on-tour/garibaldi", "/leaderboards"),
        };
        // Signed out, on the private site (no sign-in first: the answer depends on the address only) and the public.
        foreach (var root in new[] { site.ProdUrl, site.PublicUrl })
        {
            foreach (var (from, to) in moves)
            {
                using var answer = await http.GetAsync(new Uri(root, from), TestContext.Current.CancellationToken);
                Assert.True(answer.StatusCode == HttpStatusCode.MovedPermanently, $"{root}{from}: {answer.StatusCode}");
                Assert.Equal(to, answer.Headers.Location!.OriginalString);
            }
        }
    }

    [Fact]
    public async Task An_old_track_address_lands_on_its_tile_and_a_profiles_course_opens_its_tile()
    {
        var page = await SignedInAsync(1049);
        await page.GotoAsync(new Uri(site.ProdUrl, "/tracks/snow-jam").ToString());
        await Assertions.Expect(page).ToHaveURLAsync(
            new Uri(site.ProdUrl, "/leaderboards#tile-ssx3-snow-jam").ToString());
        await Assertions.Expect(page.Locator("#tile-ssx3-snow-jam")).ToBeInViewportAsync();
        await Assertions.Expect(page.Locator("a[href^='tracks']")).ToHaveCountAsync(0);       // no "All tracks"

        await page.GotoAsync(new Uri(site.ProdUrl, "/riders/Slope01").ToString());
        var course = page.Locator("[data-test=courses] tbody tr").First.Locator(".prof-courses__name a");
        await Assertions.Expect(course).ToHaveTextAsync("Launch Time");
        await course.ClickAsync();
        await Assertions.Expect(page).ToHaveURLAsync(
            new Uri(site.ProdUrl, "/leaderboards#tile-ssx3-launch-time").ToString());
        await Assertions.Expect(page.Locator("#tile-ssx3-launch-time")).ToBeInViewportAsync();
        await page.Context.CloseAsync();
    }

    [Theory]
    [InlineData(1440, 900)]
    [InlineData(390, 844)]
    public async Task A_two_board_course_reads_race_and_freestyle_and_a_race_links_its_board(int width, int height)
    {
        var page = await SignedInAsync(1048, width, height);
        var errors = SiteTests.WatchErrors(page);
        await page.GotoAsync(new Uri(site.ProdUrl, "/leaderboards?type=backcountry").ToString());
        var happiness = page.Locator("#tile-ssx3-happiness");
        await Assertions.Expect(happiness.Locator(".tile__type")).ToHaveTextAsync("Backcountry");
        await Assertions.Expect(happiness.Locator("[data-test=record] .rec__event"))
            .ToHaveTextAsync([new Regex("^Race"), new Regex("^Freestyle")]);
        await CheckAsync(page, errors, $"lb-backcountry-{width}");

        await page.GotoAsync(new Uri(site.ProdUrl, "/events/race1_37401_20261201-130100").ToString());
        await Assertions.Expect(page.Locator("a[href^='tracks']")).ToHaveCountAsync(0);       // no "More on"
        await CheckAsync(page, errors, $"race-{width}");
        await page.Locator("[data-test=board-link]").ClickAsync();
        await Assertions.Expect(page).ToHaveURLAsync(new Regex(@"/leaderboards/race-ara1(\?epoch=[a-z0-9-]+)?$"));
        await Assertions.Expect(page.Locator("[data-test=board-head] .hero__track")).ToHaveTextAsync("Snow Jam");
        await Assertions.Expect(page.Locator(".bp-back a")).ToHaveCountAsync(1);              // no "The track"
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
