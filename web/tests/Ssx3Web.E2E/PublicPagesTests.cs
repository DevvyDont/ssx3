using System.Net;
using Deque.AxeCore.Commons;
using Deque.AxeCore.Playwright;
using Microsoft.Playwright;
using Xunit;

namespace Ssx3Web.E2E;

/// <summary>
/// Round WB4 (WEB.md 4 "/riders/{name}", "/races/{run_key}", Q-WEB9): the rider and race pages against the real hub on
/// its fixture: a profile's recent races to a result card and back, a match's heats, the gaps / times views, the
/// canonical name, 404s, signed-in only while the site isn't public, and the profile setting that hides a rider's stats
/// (round R4: the hub's "Hide my stats").
/// Fixture accounts 1044-1049 (race10's riders, Slope37-Slope42) are this class's alone. Round WB4 too: home's
/// "Your last race". Round WE (WEB.md 6.19): an event's page is /events/{run_key}; /races/ 301s to it.
/// </summary>
public sealed class PublicPagesTests(SiteFixture site)
{
    private static string Discord(int account) => (100000000000000000L + account).ToString(
        System.Globalization.CultureInfo.InvariantCulture);

    [Theory]
    [InlineData(1440, 900)]
    [InlineData(390, 844)]
    public async Task A_profiles_races_open_their_result_card_and_its_heats(int width, int height)
    {
        var page = await SignedInAsync(1044, width, height);
        var errors = SiteTests.WatchErrors(page);
        await page.GotoAsync(new Uri(site.ProdUrl, "/riders/Zephyr").ToString());
        await Assertions.Expect(page.Locator("[data-test=rider] h2")).ToHaveTextAsync("Zephyr");
        var races = page.Locator("[data-test=recent] .hub-row");
        await Assertions.Expect(races.First).ToBeVisibleAsync();
        await CheckAsync(page, errors, $"rider-{width}");

        var match = races.Filter(new() { HasText = "Crow's Nest" });
        await Assertions.Expect(match.Locator(".hub-row__detail")).ToHaveTextAsync("Big Air · Jam · 2 heats · 3 riders · 2 Dec 2026");
        await Assertions.Expect(match.Locator(".hub-place")).ToContainTextAsync("2");
        await Assertions.Expect(match.Locator(".hub-row__value")).ToHaveTextAsync("35,000 pts");
        await match.GetByRole(AriaRole.Link).ClickAsync();
        await Assertions.Expect(page).ToHaveURLAsync(new System.Text.RegularExpressions.Regex(@"/events/race\d+_"));

        var card = page.Locator("[data-test=result]");
        await Assertions.Expect(card.Locator(".hub-row")).ToHaveCountAsync(3);
        await Assertions.Expect(card.Locator(".hub-row").Last).ToContainTextAsync("DNF");
        await Assertions.Expect(card.Locator(".hub-row").First).ToContainTextAsync("Auto");
        await Assertions.Expect(page.Locator("[data-test=heats] tbody tr")).ToHaveCountAsync(3);
        await Assertions.Expect(page.Locator(".hub-tab")).ToHaveCountAsync(0);
        await CheckAsync(page, errors, $"race-{width}");

        await card.GetByRole(AriaRole.Link, new() { Name = "Zephyr" }).ClickAsync();
        await Assertions.Expect(page).ToHaveURLAsync(new Uri(site.ProdUrl, "/riders/Zephyr").ToString());
        await page.Context.CloseAsync();
    }

    [Fact]
    public async Task A_race_shows_gaps_or_times_and_marks_the_viewer()
    {
        var page = await SignedInAsync(1001);
        await page.GotoAsync(new Uri(site.ProdUrl, "/events/race1_37401_20261201-130100").ToString());
        var rows = page.Locator("[data-test=result] .hub-row");
        await Assertions.Expect(rows).ToHaveCountAsync(6);
        await Assertions.Expect(rows.First).ToContainTextAsync("Zephyr");
        await Assertions.Expect(rows.First).ToContainTextAsync("You");
        await Assertions.Expect(rows.Nth(1).Locator(".hub-gap")).ToHaveTextAsync(new System.Text.RegularExpressions.Regex(@"^\+\d+:\d\d\.\d\d$"));
        await Assertions.Expect(rows.Nth(2)).ToContainTextAsync("AI rider");
        await Assertions.Expect(rows.Nth(2).Locator("a")).ToHaveCountAsync(0);
        await Assertions.Expect(rows.Last).ToContainTextAsync("DNF");

        await page.GetByRole(AriaRole.Link, new() { Name = "Times" }).ClickAsync();
        await Assertions.Expect(page.GetByRole(AriaRole.Link, new() { Name = "Times" })).ToHaveAttributeAsync("aria-current", "page");
        await Assertions.Expect(rows.Nth(1).Locator(".hub-gap")).ToHaveCountAsync(0);
        await page.Context.CloseAsync();
    }

    [Fact]
    public async Task Names_go_to_their_spelling_and_unknown_riders_and_races_are_404()
    {
        var page = await SignedInAsync(1047);
        await page.GotoAsync(new Uri(site.ProdUrl, "/riders/zEPHYR").ToString());
        await Assertions.Expect(page).ToHaveURLAsync(new Uri(site.ProdUrl, "/riders/Zephyr").ToString());
        foreach (var path in new[] { "/riders/Gone_Rider", "/riders/Nobody_Here", "/events/race99_1_20261201-000000" })
        {
            var response = await page.GotoAsync(new Uri(site.ProdUrl, path).ToString());
            Assert.True(response!.Status == 404, $"{path}: {response.Status}\n{site.Logs()}");
        }
        var banned = await page.GotoAsync(new Uri(site.ProdUrl, "/riders/Hailstorm").ToString());
        Assert.Equal(200, banned!.Status);
        await page.Context.CloseAsync();
    }

    [Theory]
    [InlineData(1440, 900)]
    [InlineData(390, 844)]
    public async Task Home_shows_a_signed_in_riders_last_race(int width, int height)
    {
        var page = await SignedInAsync(1048, width, height);
        var errors = SiteTests.WatchErrors(page);
        await page.GotoAsync(site.ProdUrl.ToString());
        // Round WHB: home's "Your last race" card (the fixture's placeholder picture), the hero's profile button, and
        // the header's rider chip beside the server's (on a phone only the server's, for the room).
        var tile = page.Locator("[data-test=last-race]");
        await Assertions.Expect(tile.Locator("h3")).ToHaveTextAsync("Snow Jam");
        await Assertions.Expect(tile.Locator(".home-mine__n")).ToContainTextAsync("5");
        await Assertions.Expect(tile.Locator(".home-mine__img")).ToHaveAttributeAsync("data-shot", "photo");
        await Assertions.Expect(page.Locator(".home-actions").GetByRole(AriaRole.Link, new() { Name = "Your profile" }))
            .ToHaveAttributeAsync("href", "riders/Slope41");
        var chip = page.Locator("[data-test=rider-chip]");
        if (width > 640)
            await Assertions.Expect(chip).ToContainTextAsync("Slope41");
        else
            await Assertions.Expect(chip).Not.ToBeVisibleAsync();
        await Assertions.Expect(page.Locator(".site-header__state")).ToBeVisibleAsync();
        // The hero turns the courses with pictures (the fixture's placeholders: Snow Jam and Peak 1), Snow Jam first.
        var hero = page.Locator(".home-stage__media");
        await Assertions.Expect(hero).ToHaveClassAsync(new System.Text.RegularExpressions.Regex("home-stage__media--n2"));
        await Assertions.Expect(hero.Locator(".home-slide")).ToHaveCountAsync(2);
        await Assertions.Expect(hero.Locator(".home-slide__pic").First).ToHaveAttributeAsync("src",
            $"shots/{SiteFixture.ShotsSet}/ssx3-snow-jam-960.webp");
        await Assertions.Expect(hero.Locator(".home-slide__pic[data-shot=photo]")).ToHaveCountAsync(2);
        await CheckAsync(page, errors, $"home-signed-in-{width}");
        await tile.GetByRole(AriaRole.Link, new() { Name = "See the result" }).ClickAsync();
        await Assertions.Expect(page.Locator("[data-test=result] .hub-row--you")).ToContainTextAsync("Slope41");
        await page.Context.CloseAsync();
    }

    [Fact]
    public async Task The_pages_need_a_sign_in_while_the_site_isnt_public()
    {
        using var http = new HttpClient(new HttpClientHandler { AllowAutoRedirect = false, UseCookies = false });
        foreach (var path in new[] { "/riders/Zephyr", "/events/race1_37401_20261201-130100" })
        {
            using var answer = await http.GetAsync(new Uri(site.ProdUrl, path), TestContext.Current.CancellationToken);
            Assert.Equal(HttpStatusCode.Redirect, answer.StatusCode);
            Assert.Equal("/signin", new Uri(site.ProdUrl, answer.Headers.Location!).AbsolutePath);
        }
    }

    [Fact]
    public async Task The_old_race_addresses_move_for_good_to_the_events_page()
    {
        // Round WE: "event" is the word for a match of any kind (a race is only the Race mode). An old /races/ link
        // moves for good to /events/, its query kept, for anyone (no sign-in first: the event page asks for it); the
        // admin's /admin/races pages to /admin/events the same way (their pages check staff access).
        using var http = new HttpClient(new HttpClientHandler { AllowAutoRedirect = false, UseCookies = false });
        var moves = new (string From, string To)[]
        {
            ("/races/race1_37401_20261201-130100", "/events/race1_37401_20261201-130100"),
            ("/races/race1_37401_20261201-130100?view=times", "/events/race1_37401_20261201-130100?view=times"),
            ("/races/race99_1_20261201-000000", "/events/race99_1_20261201-000000"),
            ("/races/a%20b%23c", "/events/a%20b%23c"),
            ("/admin/races", "/admin/events"),
            ("/admin/races?account=1001", "/admin/events?account=1001"),
            ("/admin/races/race1_37401_20261201-130100", "/admin/events/race1_37401_20261201-130100"),
        };
        foreach (var root in new[] { site.ProdUrl, site.PublicUrl })
        {
            foreach (var (from, to) in moves)
            {
                using var answer = await http.GetAsync(new Uri(root, from), TestContext.Current.CancellationToken);
                Assert.True(answer.StatusCode == HttpStatusCode.MovedPermanently, $"{root}{from}: {answer.StatusCode}");
                Assert.Equal(to, answer.Headers.Location!.OriginalString);
            }
        }

        var page = await SignedInAsync(1044);
        await page.GotoAsync(new Uri(site.ProdUrl, "/races/race1_37401_20261201-130100?view=times").ToString());
        await Assertions.Expect(page).ToHaveURLAsync(
            new Uri(site.ProdUrl, "/events/race1_37401_20261201-130100?view=times").ToString());
        await Assertions.Expect(page.Locator("[data-test=result] .hub-row")).ToHaveCountAsync(6);
        await Assertions.Expect(page.GetByRole(AriaRole.Link, new() { Name = "Times" }))
            .ToHaveAttributeAsync("aria-current", "page");
        await page.Context.CloseAsync();
    }

    [Fact]
    public async Task A_rider_hides_their_stats_from_others_and_shows_them_again()
    {
        // Round R4 (RANKED.md 6.5): "Hide my stats" is the hub's: saved through its prefs API, read back from it.
        var owner = await SignedInAsync(1045);
        await owner.GotoAsync(new Uri(site.ProdUrl, "/account").ToString());
        var setting = owner.GetByLabel("Hide my stats");
        await Assertions.Expect(setting).Not.ToBeCheckedAsync();
        await Assertions.Expect(owner.Locator("[data-test=my-races] .hub-row")).ToHaveCountAsync(1);
        await setting.CheckAsync();
        await owner.Locator("[data-test=profile]").GetByRole(AriaRole.Button, new() { Name = "Save" }).ClickAsync();
        await Assertions.Expect(owner.GetByRole(AriaRole.Status)).ToContainTextAsync("Your profile setting is saved.");
        await Assertions.Expect(setting).ToBeCheckedAsync();

        var other = await SignedInAsync(1046);
        await other.GotoAsync(new Uri(site.ProdUrl, "/riders/Slope38").ToString());
        await Assertions.Expect(other.Locator("[data-test=private]")).ToContainTextAsync("Slope38 keeps their stats private.");
        await Assertions.Expect(other.Locator("[data-test=recent]")).ToHaveCountAsync(0);

        await owner.Locator("[data-test=profile]").GetByRole(AriaRole.Link, new() { Name = "Slope38" }).ClickAsync();
        await Assertions.Expect(owner.Locator("[data-test=only-you]")).ToContainTextAsync("Only you see your totals");
        await Assertions.Expect(owner.Locator("[data-test=recent] .hub-row")).ToHaveCountAsync(1);

        await owner.GotoAsync(new Uri(site.ProdUrl, "/account").ToString());
        await setting.UncheckAsync();
        await owner.Locator("[data-test=profile]").GetByRole(AriaRole.Button, new() { Name = "Save" }).ClickAsync();
        await Assertions.Expect(owner.GetByRole(AriaRole.Status)).ToContainTextAsync("Your profile setting is saved.");
        await other.ReloadAsync();
        await Assertions.Expect(other.Locator("[data-test=recent] .hub-row")).ToHaveCountAsync(1);
        await owner.Context.CloseAsync();
        await other.Context.CloseAsync();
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
