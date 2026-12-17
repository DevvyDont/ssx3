using System.Net;
using System.Text.RegularExpressions;
using Deque.AxeCore.Commons;
using Deque.AxeCore.Playwright;
using Microsoft.Playwright;
using Xunit;

namespace Ssx3Web.E2E;

/// <summary>
/// Round R4 (RANKED.md 6.5, 7.4; WEB.md 6.12): the rider profiles and the ranked ladders against the real hub on its
/// fixture (HUB.md 40.7: round R4's ranked matches on Slope01-Slope03, 1008-1010): a ranked rider's header, ladders,
/// records, courses (sorted by link), totals and recent races' rank points; a hidden rider to others and to
/// themselves; the Race ladder's podium, its seasons, the empty Freestyle ladder and the leaderboards' link; 404s and
/// the sign-in. Round UR (RANKED.md 19; WEB.md 6.13): Race and Freestyle, every fixture match of 2 or more humans rated
/// (a private lobby's too: Zephyr, no level gate), the points on every rated match with no "Ranked" tag, and
/// /ranked/showoff's and /ranked/trick's 301s to /ranked/freestyle (round LM). Axe clean at 1440 and 390, with a
/// snapshot of each state. It only reads, signed in as 1009 (Slope02) and 1003 (Nimbus, whose stats the fixture hides).
/// </summary>
[Collection(SiteFixture.HubState)]       // AdminTests' moderation takes a race-ara1 run off for a moment
public sealed class ProfileRankedTests(SiteFixture site)
{
    private static string Discord(int account) => (100000000000000000L + account).ToString(
        System.Globalization.CultureInfo.InvariantCulture);

    [Theory]
    [InlineData(1440, 900)]
    [InlineData(390, 844)]
    public async Task A_ranked_riders_profile_shows_level_ranks_records_courses_and_totals(int width, int height)
    {
        var page = await SignedInAsync(1009, width, height);
        var errors = SiteTests.WatchErrors(page);
        await page.GotoAsync(new Uri(site.ProdUrl, "/riders/Slope01").ToString());
        var head = page.Locator("[data-test=rider]");
        await Assertions.Expect(head.Locator("h2")).ToHaveTextAsync("Slope01");
        await Assertions.Expect(head.Locator(".hub-hex")).ToHaveAttributeAsync("aria-label", "Level 5");
        await Assertions.Expect(head.Locator("[data-test=title]")).ToHaveTextAsync("Rookie");
        await Assertions.Expect(head.Locator("[data-test=main]")).ToHaveTextAsync("Main rider: Psymon");
        await Assertions.Expect(head.Locator("[data-test=xp]")).ToHaveCountAsync(0);
        await Assertions.Expect(head.Locator("[data-test=head-ranks] li").First).ToContainTextAsync("Platinum III");
        await Assertions.Expect(head.Locator("[data-test=head-ranks] li").Nth(1)).ToContainTextAsync("Freestyle");

        var race = page.Locator("[data-test=ladder-race]");
        await Assertions.Expect(race.Locator("[data-test=rank]")).ToHaveTextAsync("Platinum III");
        await Assertions.Expect(race.Locator("[data-test=rp]")).ToHaveTextAsync("1,187 RP");
        await Assertions.Expect(race.Locator("[data-test=peak]")).ToHaveTextAsync("Diamond I (1,219 RP)");
        await Assertions.Expect(race.Locator("[data-test=few]")).ToHaveTextAsync("Alpha: ranks among 3 riders");
        await Assertions.Expect(page.Locator("[data-test=ladder-freestyle] [data-test=placement]"))
            .ToHaveTextAsync("Placement 2 / 5");

        await Assertions.Expect(page.Locator("[data-test=bests] .hub-row")).ToHaveCountAsync(5);
        await Assertions.Expect(page.Locator("[data-test=bests] .hub-row").First).ToContainTextAsync("Ruthless Ridge");
        var courses = page.Locator("[data-test=courses] tbody tr");
        await Assertions.Expect(courses).ToHaveCountAsync(5);
        await Assertions.Expect(courses.First.Locator(".prof-courses__name a")).ToHaveTextAsync("Launch Time");
        await Assertions.Expect(page.Locator("[data-test=totals] .prof-tile").First).ToContainTextAsync("9");
        var recent = page.Locator("[data-test=recent] .hub-row");
        await Assertions.Expect(recent.First.Locator("[data-test=ranked-change]"))
            .ToHaveTextAsync("Freestyle · Placement 2 / 5");
        await Assertions.Expect(page.Locator("[data-test=recent] [data-test=ranked-change]",
            new() { HasTextRegex = new Regex(@"^Race · [+-]?\d+ RP \(place [+-]?\d+, catch-up [+-]?\d+\)$") }).First)
            .ToBeVisibleAsync();
        await Assertions.Expect(page.Locator("[data-test=recent]")).Not.ToContainTextAsync("Ranked");
        await CheckAsync(page, errors, $"profile-ranked-{width}");

        await page.Locator("[data-test=sort]").GetByRole(AriaRole.Link, new() { Name = "Name" }).ClickAsync();
        await Assertions.Expect(page).ToHaveURLAsync(new Regex(@"/riders/Slope01\?sort=name#courses$"));
        await Assertions.Expect(courses.First.Locator(".prof-courses__name a")).ToHaveTextAsync("Gravitude");

        await page.GetByRole(AriaRole.Link, new() { Name = "The Race ladder" }).ClickAsync();
        await Assertions.Expect(page).ToHaveURLAsync(new Uri(site.ProdUrl, "/ranked").ToString());
        await page.Context.CloseAsync();
    }

    [Theory]
    [InlineData(1440, 900)]
    [InlineData(390, 844)]
    public async Task A_lobby_riders_matches_are_rated_and_a_hidden_rider(int width, int height)
    {
        var page = await SignedInAsync(1009, width, height);
        var errors = SiteTests.WatchErrors(page);
        await page.GotoAsync(new Uri(site.ProdUrl, "/riders/Zephyr").ToString());
        await Assertions.Expect(page.Locator("[data-test=placement]"))
            .ToHaveTextAsync(["Placement 2 / 5", "Placement 2 / 5"]);
        await Assertions.Expect(page.Locator("[data-test=ranked]")).Not.ToContainTextAsync("level 5");
        await Assertions.Expect(page.Locator("[data-test=rider] .hub-hex")).ToHaveAttributeAsync("aria-label", "Level 4");
        await Assertions.Expect(page.Locator("[data-test=recent] .hub-row").First.Locator("[data-test=ranked-change]"))
            .ToHaveTextAsync("Freestyle · Placement 2 / 5");          // a private lobby's Big Air Jam of 3
        await CheckAsync(page, errors, $"profile-lobby-{width}");

        await page.GotoAsync(new Uri(site.ProdUrl, "/riders/Nimbus").ToString());
        await Assertions.Expect(page.Locator("[data-test=private]")).ToContainTextAsync("Nimbus keeps their stats private.");
        await Assertions.Expect(page.Locator("[data-test=recent]")).ToHaveCountAsync(0);
        await Assertions.Expect(page.Locator("[data-test=totals]")).ToHaveCountAsync(0);
        await Assertions.Expect(page.Locator("[data-test=courses]")).ToHaveCountAsync(0);
        await Assertions.Expect(page.Locator("[data-test=ranked]")).ToBeVisibleAsync();
        await CheckAsync(page, errors, $"profile-hidden-{width}");
        await page.Context.CloseAsync();
    }

    [Theory]
    [InlineData(1440, 900)]
    [InlineData(390, 844)]
    public async Task A_hidden_rider_sees_their_own_stats_marked(int width, int height)
    {
        var page = await SignedInAsync(1003, width, height);
        var errors = SiteTests.WatchErrors(page);
        await page.GotoAsync(new Uri(site.ProdUrl, "/riders/Nimbus").ToString());
        await Assertions.Expect(page.Locator("[data-test=only-you]")).ToContainTextAsync("Only you see your totals");
        await Assertions.Expect(page.Locator("[data-test=private]")).ToHaveCountAsync(0);
        await Assertions.Expect(page.Locator("[data-test=xp]")).ToContainTextAsync("XP to level 3");
        await Assertions.Expect(page.Locator("[data-test=only-you] a")).ToHaveAttributeAsync("href", "account#profile");
        await CheckAsync(page, errors, $"profile-own-hidden-{width}");
        await page.Context.CloseAsync();
    }

    [Theory]
    [InlineData(1440, 900)]
    [InlineData(390, 844)]
    public async Task The_ladders_by_season(int width, int height)
    {
        var page = await SignedInAsync(1009, width, height);
        var errors = SiteTests.WatchErrors(page);
        await page.GotoAsync(new Uri(site.ProdUrl, "/leaderboards").ToString());
        await page.Locator("[data-test=ranked-link]").GetByRole(AriaRole.Link).ClickAsync();
        await Assertions.Expect(page).ToHaveURLAsync(new Uri(site.ProdUrl, "/ranked").ToString());
        var podium = page.Locator("[data-test=podium-place]");
        await Assertions.Expect(podium.Locator(".podium__name")).ToHaveTextAsync(["Slope01", "Slope02", "Slope03"]);
        await Assertions.Expect(podium.Nth(1)).ToHaveClassAsync(new Regex("podium__step--you"));
        await Assertions.Expect(podium.First.Locator("[data-test=rank]")).ToHaveTextAsync("Platinum III");
        await Assertions.Expect(page.Locator("[data-test=what]"))
            .ToContainTextAsync("every race with 2 or more human riders");
        await Assertions.Expect(page.Locator("[data-test=places]")).ToHaveCountAsync(0);   // three placed: the podium
        await Assertions.Expect(page.Locator("[data-test=few]")).ToContainTextAsync("Alpha: ranks among 3 riders.");
        await Assertions.Expect(page.Locator("[data-test=seasons] a")).ToHaveTextAsync(["Alpha", "Preview"]);
        await CheckAsync(page, errors, $"ranked-race-{width}");

        await page.Locator("[data-test=ladders]").GetByRole(AriaRole.Link, new() { Name = "Freestyle" }).ClickAsync();
        await Assertions.Expect(page).ToHaveURLAsync(new Uri(site.ProdUrl, "/ranked/freestyle").ToString());
        await Assertions.Expect(page.Locator("[data-test=empty]"))
            .ToContainTextAsync("No one is placed on the Freestyle ladder yet this season.");
        await CheckAsync(page, errors, $"ranked-freestyle-{width}");

        await page.Locator("[data-test=seasons]").GetByRole(AriaRole.Link, new() { Name = "Preview" }).ClickAsync();
        await Assertions.Expect(page)
            .ToHaveURLAsync(new Uri(site.ProdUrl, "/ranked/freestyle?season=preview").ToString());
        await Assertions.Expect(page.Locator("[data-test=season]")).ToHaveTextAsync("Preview (ended) · 0 riders placed");
        await Assertions.Expect(page.Locator("[data-test=empty]")).ToContainTextAsync("that season");
        await page.Context.CloseAsync();
    }

    [Fact]
    public async Task Unknown_ladders_and_seasons_are_404_and_the_pages_need_a_sign_in()
    {
        var page = await SignedInAsync(1009);
        foreach (var path in new[] { "/ranked/nope", "/ranked?season=nope", "/riders/Slope01?season=nope" })
        {
            var response = await page.GotoAsync(new Uri(site.ProdUrl, path).ToString());
            Assert.True(response!.Status == 404, $"{path}: {response.Status}\n{site.Logs()}");
        }
        await page.GotoAsync(new Uri(site.ProdUrl, "/ranked/race").ToString());
        await Assertions.Expect(page).ToHaveURLAsync(new Uri(site.ProdUrl, "/ranked").ToString());
        await page.GotoAsync(new Uri(site.ProdUrl, "/ranked/showoff?season=preview").ToString());      // round UR
        await Assertions.Expect(page)
            .ToHaveURLAsync(new Uri(site.ProdUrl, "/ranked/freestyle?season=preview").ToString());
        await page.Context.CloseAsync();

        using var http = new HttpClient(new HttpClientHandler { AllowAutoRedirect = false, UseCookies = false });
        foreach (var path in new[] { "/ranked", "/ranked/freestyle" })
        {
            using var answer = await http.GetAsync(new Uri(site.ProdUrl, path), TestContext.Current.CancellationToken);
            Assert.Equal(HttpStatusCode.Redirect, answer.StatusCode);
            Assert.Equal("/signin", new Uri(site.ProdUrl, answer.Headers.Location!).AbsolutePath);
        }
        // Round UR: v2's Showoff ladder moved for good (its season kept); round LM: 0.9.0's Trick ladder too.
        foreach (var old in new[] { "/ranked/showoff", "/ranked/trick" })
        {
            using var moved = await http.GetAsync(new Uri(site.ProdUrl, old + "?season=preview"),
                TestContext.Current.CancellationToken);
            Assert.Equal(HttpStatusCode.MovedPermanently, moved.StatusCode);
            Assert.Equal("/ranked/freestyle?season=preview", moved.Headers.Location!.OriginalString);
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
