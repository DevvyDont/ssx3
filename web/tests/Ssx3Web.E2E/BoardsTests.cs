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
/// reads, so it shares accounts 1044-1049 with PublicPagesTests. Round WRP: the board page's header, podium and table,
/// the filters kept on the way back, and the switch between a course's two boards.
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
        // Round WLB: the courses as tiles; Snow Jam's record links its board. The hub's fixture sends the top 3 with
        // the list; Snow Jam and Crow's Nest have the fixture's placeholder pictures, the rest their art.
        var peak1 = page.Locator("[data-test=peak-1]");
        var snowJam = page.Locator("#tile-ssx3-snow-jam");
        await Assertions.Expect(snowJam.Locator(".tile__title")).ToHaveTextAsync("Snow Jam");
        await Assertions.Expect(snowJam.Locator(".rec__name").First).ToHaveTextAsync("Zephyr");
        await Assertions.Expect(snowJam.Locator(".rec__list li")).ToHaveCountAsync(2);
        await Assertions.Expect(page.Locator("[data-test=hero]")).ToBeVisibleAsync();
        await Assertions.Expect(page.GetByRole(AriaRole.Navigation, new() { Name = "Season" })).ToBeVisibleAsync();
        await Assertions.Expect(snowJam.Locator(".tile__pic")).ToHaveAttributeAsync("src",
            $"shots/{SiteFixture.ShotsSet}/ssx3-snow-jam-960.webp");
        await Assertions.Expect(page.Locator("#tile-ssx3-metro-city .tile__pic")).ToHaveAttributeAsync("data-shot", "art");
        await page.EvaluateAsync(           // every picture loaded now (they're lazy), a broken one fails below
            "() => Promise.all([...document.images].map(i => { i.loading = 'eager'; return i.decode().catch(() => 0); }))");
        var broken = await page.EvaluateAsync<string[]>(
            "[...document.images].filter(i => i.naturalWidth === 0).map(i => i.currentSrc || i.src)");
        Assert.True(broken.Length == 0, "Broken images:\n" + string.Join("\n", broken));
        await CheckAsync(page, errors, $"leaderboards-{width}");
        if (width > 1000)
        {
            // Hover (or keyboard focus) opens a tile's second and third.
            var more = snowJam.Locator(".rec__more").First;
            await page.Mouse.MoveAsync(0, 0);
            await Assertions.Expect(more).Not.ToBeVisibleAsync();
            await snowJam.HoverAsync();
            await Assertions.Expect(more).ToBeVisibleAsync();
            await page.Mouse.MoveAsync(0, 0);
            await snowJam.Locator(".rec__link").First.FocusAsync();
            await Assertions.Expect(more).ToBeVisibleAsync();
        }

        await peak1.GetByRole(AriaRole.Link, new() { Name = "Snow Jam, Race board:" }).ClickAsync();
        // Round WRP: the board's header with the course's picture and the record, the podium, the table from 4th.
        var head = page.Locator("[data-test=board-head]");
        await Assertions.Expect(head.Locator(".hero__pic")).ToHaveAttributeAsync("src",
            $"shots/{SiteFixture.ShotsSet}/ssx3-snow-jam-960.webp");
        await Assertions.Expect(head.Locator(".hero__name")).ToHaveTextAsync("Zephyr");
        await Assertions.Expect(page.Locator("[data-test=podium-place]")).ToHaveCountAsync(3);
        await Assertions.Expect(page.Locator("[data-test=podium-place]").First).ToContainTextAsync("Zephyr");
        var rows = page.Locator("[data-test=places] tbody tr");
        await Assertions.Expect(rows).ToHaveCountAsync(22);
        await Assertions.Expect(page.Locator("[data-test=pager]")).ToContainTextAsync("Page 1 of 3");
        var around = page.Locator("[data-test=around]");
        await Assertions.Expect(around.Locator(".bp-row--you")).ToContainTextAsync("Slope37");
        await Assertions.Expect(around.Locator(".bp-row--you .hub-place")).ToContainTextAsync("42");
        await CheckAsync(page, errors, $"board-{width}");

        await page.Locator("[data-test=pager]").GetByRole(AriaRole.Link, new() { Name = "Next" }).ClickAsync();
        await Assertions.Expect(page.Locator("[data-test=pager]")).ToContainTextAsync("Page 2 of 3");
        await Assertions.Expect(page.Locator("[data-test=places] .bp-row--you")).ToContainTextAsync("Slope37");
        await Assertions.Expect(page.Locator("[data-test=around]")).ToHaveCountAsync(0);
        await Assertions.Expect(page.Locator("[data-test=podium]")).ToHaveCountAsync(0);
        await Assertions.Expect(head.Locator("[data-test=record]")).ToHaveTextAsync("1:55.83");   // still the record

        // The way back lands on the course's tile.
        await page.GetByRole(AriaRole.Link, new() { Name = "All leaderboards" }).ClickAsync();
        await Assertions.Expect(page).ToHaveURLAsync(new Uri(site.ProdUrl, "/leaderboards#tile-ssx3-snow-jam").ToString());
        await page.Context.CloseAsync();
    }

    [Fact]
    public async Task A_tie_shares_its_rank_and_a_removed_run_is_left_out()
    {
        var page = await SignedInAsync(1045);
        await page.GotoAsync(new Uri(site.ProdUrl, "/leaderboards/race-bra2").ToString());
        var places = page.Locator("[data-test=podium] .hub-place");
        await Assertions.Expect(places).ToHaveCountAsync(3);
        Assert.Equal(["Place 1", "Place 1", "Place 3"], (await places.AllTextContentsAsync()).Select(t => t.Trim()));

        await page.GotoAsync(new Uri(site.ProdUrl, "/leaderboards/race-ara1?page=3").ToString());
        await Assertions.Expect(page.Locator("[data-test=places] tbody tr")).ToHaveCountAsync(8);   // 58 riders (1061 has only the removed run): 25+25+8
        await Assertions.Expect(page.Locator("[data-test=places]")).Not.ToContainTextAsync("Slope54");   // 1061's run removed
        await page.Context.CloseAsync();
    }

    [Fact]
    public async Task An_earlier_epoch_has_its_own_rows_and_unknown_boards_are_404()
    {
        var page = await SignedInAsync(1046);
        await page.GotoAsync(new Uri(site.ProdUrl, "/leaderboards?epoch=preview").ToString());
        await page.Locator("#tile-ssx3-snow-jam").GetByRole(AriaRole.Link, new() { Name = "Snow Jam, Race board:" })
            .ClickAsync();
        await Assertions.Expect(page).ToHaveURLAsync(new Uri(site.ProdUrl, "/leaderboards/race-ara1?epoch=preview").ToString());
        await Assertions.Expect(page.Locator("[data-test=podium-place]")).ToHaveCountAsync(2);
        await Assertions.Expect(page.Locator("[data-test=podium-open]")).ToHaveCountAsync(1);
        await Assertions.Expect(page.GetByRole(AriaRole.Navigation, new() { Name = "Season" })
            .GetByRole(AriaRole.Link, new() { Name = "Preview" })).ToHaveAttributeAsync("aria-current", "page");

        foreach (var path in new[] { "/leaderboards/no-such-board", "/leaderboards/race-ara1?epoch=nope", "/leaderboards?epoch=nope" })
        {
            var response = await page.GotoAsync(new Uri(site.ProdUrl, path).ToString());
            Assert.True(response!.Status == 404, $"{path}: {response.Status}\n{site.Logs()}");
        }
        await page.Context.CloseAsync();
    }

    [Theory]
    [InlineData(1440, 900)]
    [InlineData(390, 844)]
    public async Task A_board_keeps_the_filters_it_came_from_and_switches_to_its_courses_other_board(int width,
        int height)
    {
        // Round WRP: a filtered index's record carries the filters; the board's switch and its way back keep them.
        var page = await SignedInAsync(1049, width, height);
        var errors = SiteTests.WatchErrors(page);
        await page.GotoAsync(new Uri(site.ProdUrl, "/leaderboards?peak=1&type=backcountry").ToString());
        await page.Locator("#tile-ssx3-happiness").GetByRole(AriaRole.Link, new() { Name = "Happiness, Race board:" })
            .ClickAsync();
        await Assertions.Expect(page).ToHaveURLAsync(new Uri(site.ProdUrl,
            "/leaderboards/race-abc1?peak=1&type=backcountry").ToString());
        var head = page.Locator("[data-test=board-head]");
        await Assertions.Expect(head.Locator("[data-test=unclaimed]")).ToBeVisibleAsync();
        await Assertions.Expect(head.Locator(".hero__pic")).ToHaveAttributeAsync("data-shot", "art");
        await Assertions.Expect(page.Locator("[data-test=board]")).ToHaveCountAsync(0);
        await head.GetByRole(AriaRole.Link, new() { Name = "Freestyle" }).ClickAsync();     // round WT: the modes
        await Assertions.Expect(page).ToHaveURLAsync(new Uri(site.ProdUrl,
            "/leaderboards/bcjam-abc1?peak=1&type=backcountry").ToString());
        await Assertions.Expect(head.GetByRole(AriaRole.Link, new() { Name = "Freestyle" }))
            .ToHaveAttributeAsync("aria-current", "page");
        await Assertions.Expect(head.Locator(".hero__type")).ToContainTextAsync("High score");
        await CheckAsync(page, errors, $"board-two-{width}");
        await page.GetByRole(AriaRole.Link, new() { Name = "All leaderboards" }).ClickAsync();
        await Assertions.Expect(page).ToHaveURLAsync(new Uri(site.ProdUrl,
            "/leaderboards?peak=1&type=backcountry#tile-ssx3-happiness").ToString());
        await Assertions.Expect(page.Locator("#tile-ssx3-happiness")).ToBeVisibleAsync();
        await page.Context.CloseAsync();
    }

    [Fact]
    public async Task On_a_touch_screen_top_3_opens_a_tiles_podium()
    {
        // Round WLB: no hover on a phone, so each tile with a record has a real control: a <details> (no script).
        var context = await site.Browser.NewContextAsync(new BrowserNewContextOptions
        {
            ViewportSize = new ViewportSize { Width = 390, Height = 844 },
            HasTouch = true,
            IsMobile = true,
        });
        var page = await context.NewPageAsync();
        Assert.Equal("/account", await site.SignInAsync(page, Discord(1048)));
        var errors = SiteTests.WatchErrors(page);
        await page.GotoAsync(new Uri(site.ProdUrl, "/leaderboards").ToString());
        var tile = page.Locator("#tile-ssx3-snow-jam");
        var more = tile.Locator(".rec__more").First;
        await Assertions.Expect(page.Locator(".lb-hint--touch")).ToBeVisibleAsync();
        await Assertions.Expect(more).Not.ToBeVisibleAsync();
        await tile.GetByText("Top 3").TapAsync();
        await Assertions.Expect(more).ToBeVisibleAsync();
        await Assertions.Expect(tile.Locator("details")).ToHaveAttributeAsync("open", "");
        await CheckAsync(page, errors, "leaderboards-touch-390");
        await tile.GetByText("Top 3").TapAsync();
        await Assertions.Expect(more).Not.ToBeVisibleAsync();
        await context.CloseAsync();
    }

    [Fact]
    public async Task The_pictures_are_served_with_a_years_caching_and_nothing_else_is()
    {
        var page = await SignedInAsync(1048);
        var good = await page.APIRequest.GetAsync(
            new Uri(site.ProdUrl, $"/shots/{SiteFixture.ShotsSet}/ssx3-snow-jam-480.webp").ToString());
        Assert.Equal(200, good.Status);
        Assert.Equal("image/webp", good.Headers["content-type"]);
        Assert.Equal("public, max-age=31536000, immutable", good.Headers["cache-control"]);
        foreach (var path in new[] { $"/shots/{SiteFixture.ShotsSet}/ssx3-metro-city-480.webp",
                     $"/shots/{SiteFixture.ShotsSet}/ssx3-snow-jam-640.webp", "/shots/current/ssx3-snow-jam-480.webp",
                     $"/shots/{SiteFixture.ShotsSet}/SHA256SUMS", "/shots/x/..%2Fcurrent" })
        {
            var bad = await page.APIRequest.GetAsync(new Uri(site.ProdUrl, path).ToString());
            Assert.True(bad.Status == 404, $"{path}: {bad.Status}");
        }
        await page.Context.CloseAsync();

        using var http = new HttpClient(new HttpClientHandler { AllowAutoRedirect = false, UseCookies = false });
        using var anonymous = await http.GetAsync(new Uri(site.ProdUrl,
            $"/shots/{SiteFixture.ShotsSet}/ssx3-snow-jam-480.webp"), TestContext.Current.CancellationToken);
        Assert.Equal(HttpStatusCode.Redirect, anonymous.StatusCode);       // the site isn't public: signed-in only
        using var open = await http.GetAsync(new Uri(site.PublicUrl,
            $"/shots/{SiteFixture.ShotsSet}/ssx3-snow-jam-480.webp"), TestContext.Current.CancellationToken);
        Assert.Equal(HttpStatusCode.OK, open.StatusCode);
        Assert.False(open.Headers.Contains("Set-Cookie"));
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
        // Round WHB: home's three tiles, the boards changed last.
        await Assertions.Expect(page.Locator("[data-test=highlights] [data-test=tile]")).ToHaveCountAsync(3);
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
