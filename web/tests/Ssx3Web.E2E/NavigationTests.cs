using System.Net;
using Microsoft.Playwright;
using Xunit;

namespace Ssx3Web.E2E;

/// <summary>
/// Round WN (WEB.md 6.17): enhanced navigation to a page the output cache answers. A cached page came back with
/// <c>blazor-enhanced-nav: Allow</c> (the cache changed the value's case) where blazor.web.js wants exactly "allow",
/// so every enhanced navigation to it fell back to a full load; when the link had a fragment (a board's "All
/// leaderboards" goes to its course's tile) that fallback looped: blazor.web.js's "?" trick lands inside the fragment,
/// its full load becomes a same-document jump, and the pop of that jump starts the navigation again, request after
/// request, until the site's rate limit answers. These run on the public site (anonymous answers are cached), with the
/// cache cold and warm.
/// </summary>
[Collection(SiteFixture.HubState)]       // AdminTests' moderation takes a race-ara1 run off for a moment
public sealed class NavigationTests(SiteFixture site)
{
    private static CancellationToken Cancel => TestContext.Current.CancellationToken;

    /// <summary>How long a click is watched for more requests: the loop made hundreds a second.</summary>
    private const int Settle = 1500;

    [Theory]
    [InlineData("leaderboards/race-ara1", "leaderboards#tile-ssx3-snow-jam")]
    [InlineData("leaderboards/race-ara1?peak=1&type=race", "leaderboards?peak=1&type=race#tile-ssx3-snow-jam")]
    [InlineData("leaderboards/race-ara1?game=tricky", "leaderboards?game=tricky")]      // another game: no tile
    public async Task All_leaderboards_goes_back_in_one_request_with_the_cache_cold_and_warm(string board, string back)
    {
        var context = await site.Browser.NewContextAsync();
        var page = await context.NewPageAsync();
        var watch = Watch(page, "/leaderboards");
        var target = new Uri(site.PublicUrl, back).ToString();
        // The first round may fill the index's cache entry (or find it filled by another test); the later ones hit it.
        for (var round = 1; round <= 3; round++)
        {
            await page.GotoAsync(new Uri(site.PublicUrl, board).ToString());
            watch.Clear();
            await page.GetByRole(AriaRole.Link, new() { Name = "All leaderboards" }).ClickAsync();
            await page.WaitForTimeoutAsync(Settle);
            // One fetch, patched into the page: no second, full load, and no loop.
            Assert.True(watch.Requests.Count == 1 && watch.Requests[0].StartsWith("fetch ", StringComparison.Ordinal),
                $"round {round}: {watch}");
            Assert.True(watch.Fallbacks.Count == 0, $"round {round}: {watch}");
            Assert.Equal(target, page.Url);
            await Assertions.Expect(page.Locator("[data-test=filters]")).ToBeVisibleAsync();
        }
        if (back.Contains('#', StringComparison.Ordinal))
        {
            await Assertions.Expect(page.Locator("#tile-ssx3-snow-jam")).ToBeInViewportAsync();
        }
        await context.CloseAsync();
    }

    [Fact]
    public async Task The_site_menu_reaches_a_cached_page_by_enhanced_navigation()
    {
        using (var http = Anonymous())
        {
            for (var i = 0; i < 2; i++)
            {
                using var fill = await http.GetAsync(new Uri(site.PublicUrl, "/leaderboards"), Cancel);
                Assert.Equal(HttpStatusCode.OK, fill.StatusCode);
            }
        }
        var context = await site.Browser.NewContextAsync();
        var page = await context.NewPageAsync();
        var watch = Watch(page, "/leaderboards");
        await page.GotoAsync(site.PublicUrl.ToString());
        watch.Clear();
        await page.Locator(".site-nav").GetByRole(AriaRole.Link, new() { Name = "Leaderboards" }).ClickAsync();
        await page.WaitForTimeoutAsync(Settle);
        // One fetch, patched into the page: no second, full load of the same page.
        Assert.True(watch.Requests.Count == 1 && watch.Requests[0].StartsWith("fetch ", StringComparison.Ordinal),
            watch.ToString());
        Assert.True(watch.Fallbacks.Count == 0, watch.ToString());
        Assert.Equal(new Uri(site.PublicUrl, "/leaderboards").ToString(), page.Url);
        await context.CloseAsync();
    }

    [Theory]
    [InlineData("/")]
    [InlineData("/leaderboards")]
    [InlineData("/leaderboards?peak=2")]
    [InlineData("/leaderboards/race-ara1")]
    [InlineData("/riders/Zephyr")]
    [InlineData("/ranked")]
    [InlineData("/news")]
    [InlineData("/legal/privacy")]
    public async Task A_cached_answer_still_allows_enhanced_navigation_in_its_exact_words(string path)
    {
        using var http = Anonymous();
        var url = new Uri(site.PublicUrl, path);
        for (var i = 0; i < 2; i++)
        {
            // Plain, then as blazor.web.js asks; the second always comes from the cache.
            using var request = new HttpRequestMessage(HttpMethod.Get, url);
            if (i == 1)
            {
                request.Headers.TryAddWithoutValidation("Accept", "text/html; blazor-enhanced-nav=on");
            }
            using var answer = await http.SendAsync(request, Cancel);
            Assert.Equal(HttpStatusCode.OK, answer.StatusCode);
            Assert.Equal("allow", string.Join(",", answer.Headers.GetValues("blazor-enhanced-nav")));
            if (i == 1)
            {
                Assert.True(answer.Headers.Age is not null, "the second answer didn't come from the cache");
            }
        }
    }

    private static HttpClient Anonymous() =>
        new(new HttpClientHandler { AllowAutoRedirect = false, UseCookies = false });

    /// <summary>Records a page's requests for <paramref name="path"/> (any query), its main frame's navigations
    /// and blazor.web.js's warnings that it fell back to a full load.</summary>
    private static Recorder Watch(IPage page, string path)
    {
        var recorder = new Recorder();
        page.Request += (_, request) =>
        {
            if (new Uri(request.Url).AbsolutePath == path)
            {
                lock (recorder.Gate)
                {
                    recorder.Requests.Add(request.ResourceType + " " + request.Url);
                }
            }
        };
        page.FrameNavigated += (_, frame) =>
        {
            if (frame == page.MainFrame)
            {
                lock (recorder.Gate)
                {
                    recorder.Navigations.Add(frame.Url);
                }
            }
        };
        page.Console += (_, message) =>
        {
            if (message.Text.Contains("Enhanced navigation failed", StringComparison.Ordinal))
            {
                lock (recorder.Gate)
                {
                    recorder.Fallbacks.Add(message.Text);
                }
            }
        };
        return recorder;
    }

    /// <summary>What <see cref="Watch"/> saw since the last <see cref="Clear"/>.</summary>
    private sealed class Recorder
    {
        public Lock Gate { get; } = new();

        public List<string> Requests { get; } = [];

        public List<string> Navigations { get; } = [];

        public List<string> Fallbacks { get; } = [];

        public void Clear()
        {
            lock (Gate)
            {
                Requests.Clear();
                Navigations.Clear();
                Fallbacks.Clear();
            }
        }

        public override string ToString()
        {
            lock (Gate)
            {
                return $"{Requests.Count} requests ({string.Join(", ", Requests.Take(6))}"
                    + (Requests.Count > 6 ? ", ..." : "") + $"), {Navigations.Count} navigations ("
                    + string.Join(" -> ", Navigations.Take(6)) + (Navigations.Count > 6 ? " -> ..." : "")
                    + $"), {Fallbacks.Count} fallbacks to a full load";
            }
        }
    }
}
