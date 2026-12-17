using System.Net;
using Microsoft.Playwright;
using Xunit;

namespace Ssx3Web.E2E;

/// <summary>
/// Round WB7b (WEB.md 4, Q-WEB2): the site with Site:Public and Site:Indexing on (the fixture's third site, on the
/// same hub): anyone reads the public pages; the account, /get and the admin panel still need a sign-in; nothing says
/// noindex, and robots.txt keeps crawlers off the signed-in paths; anonymous answers come from the output cache (made-up
/// query keys don't get past it), and a signed-in rider's never do.
/// </summary>
[Collection(SiteFixture.HubState)]
public sealed class PublicTests(SiteFixture site)
{
    private static CancellationToken Cancel => TestContext.Current.CancellationToken;

    private static HttpClient Anonymous() =>
        new(new HttpClientHandler { AllowAutoRedirect = false, UseCookies = false });

    [Theory]
    [InlineData("/")]
    [InlineData("/status")]
    [InlineData("/leaderboards")]
    [InlineData("/leaderboards/race-ara1")]
    [InlineData("/tracks")]
    [InlineData("/tracks/snow-jam")]
    [InlineData("/riders/Zephyr")]
    [InlineData("/races/race1_37401_20261201-130100")]
    [InlineData("/news")]
    [InlineData("/legal/privacy")]
    public async Task Anyone_reads_the_public_pages_with_nothing_saying_noindex(string path)
    {
        using var http = Anonymous();
        using var answer = await http.GetAsync(new Uri(site.PublicUrl, path), Cancel);
        Assert.Equal(HttpStatusCode.OK, answer.StatusCode);
        Assert.False(answer.Headers.Contains("X-Robots-Tag"));
        var html = await answer.Content.ReadAsStringAsync(Cancel);
        Assert.DoesNotContain("name=\"robots\"", html, StringComparison.Ordinal);
    }

    [Theory]
    [InlineData("/account")]
    [InlineData("/get/download/0.6.2-alpha%2Ba70a1d1c")]      // round WR: /get's page is public, its download not
    [InlineData("/admin")]
    [InlineData("/account/export")]
    public async Task The_signed_in_paths_still_need_a_sign_in(string path)
    {
        using var http = Anonymous();
        using var answer = await http.GetAsync(new Uri(site.PublicUrl, path), Cancel);
        Assert.Equal(HttpStatusCode.Redirect, answer.StatusCode);
        Assert.Equal("/signin", new Uri(site.PublicUrl, answer.Headers.Location!).AbsolutePath);
    }

    [Fact]
    public async Task Robots_txt_keeps_crawlers_off_the_signed_in_paths_only()
    {
        using var http = Anonymous();
        var robots = await http.GetStringAsync(new Uri(site.PublicUrl, "/robots.txt"), Cancel);
        Assert.Contains("Disallow: /admin\n", robots, StringComparison.Ordinal);
        Assert.Contains("Disallow: /account\n", robots, StringComparison.Ordinal);
        Assert.Contains("Disallow: /get/\n", robots, StringComparison.Ordinal);       // round WR: not /get's page
        Assert.DoesNotContain("Disallow: /get\n", robots, StringComparison.Ordinal);
        Assert.DoesNotContain("Disallow: /\n", robots, StringComparison.Ordinal);
        var closed = await http.GetStringAsync(new Uri(site.ProdUrl, "/robots.txt"), Cancel);
        Assert.Equal("User-agent: *\nDisallow: /\n", closed);                      // the private site's
    }

    [Fact]
    public async Task Anonymous_answers_come_from_the_cache_and_made_up_query_keys_dont_get_past_it()
    {
        using var http = Anonymous();
        var board = new Uri(site.PublicUrl, "/leaderboards/race-ara1?page=2");
        using (var first = await http.GetAsync(board, Cancel))
        {
            Assert.Equal(HttpStatusCode.OK, first.StatusCode);
        }
        using var second = await http.GetAsync(board, Cancel);
        Assert.True(second.Headers.Age is not null, "the second answer didn't come from the cache");
        using var junk = await http.GetAsync(new Uri(site.PublicUrl, "/leaderboards/race-ara1?page=2&x=" + Guid.NewGuid()),
            Cancel);
        Assert.True(junk.Headers.Age is not null, "a made-up query key got past the cache");
        using var other = await http.GetAsync(new Uri(site.PublicUrl, "/leaderboards/race-ara1?page=3"), Cancel);
        Assert.Null(other.Headers.Age);                                             // a real key: its own entry
    }

    [Fact]
    public async Task A_signed_in_rider_never_gets_a_cached_page()
    {
        using (var http = Anonymous())
        {
            await http.GetAsync(new Uri(site.PublicUrl, "/tracks"), Cancel);       // fill the cache
        }
        var context = await site.Browser.NewContextAsync();
        var page = await context.NewPageAsync();
        Assert.Equal("/account", await site.SignInAsync(page, (100000000000000000L + 1047).ToString(
            System.Globalization.CultureInfo.InvariantCulture), site.PublicUrl));
        var answer = await page.GotoAsync(new Uri(site.PublicUrl, "/tracks").ToString());
        Assert.Equal(200, answer!.Status);
        var headers = await answer.AllHeadersAsync();
        Assert.False(headers.ContainsKey("age"));
        Assert.Equal("no-store", headers["cache-control"]);
        await Assertions.Expect(page.GetByRole(AriaRole.Link, new() { Name = "Account", Exact = true })).ToBeVisibleAsync();
        await context.CloseAsync();
    }
}
