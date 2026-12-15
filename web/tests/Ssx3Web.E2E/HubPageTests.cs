using System.Net;
using System.Text.Json;
using Xunit;

namespace Ssx3Web.E2E;

/// <summary>
/// Round WB1 (WEB.md 3.9, 4, 5, 7): the site against the real hub on its fixture: the counts, maintenance and its
/// message, "Unreachable" with no hub, /healthz on loopback only, robots.txt, no cookies, and HSTS behind the proxy.
/// One class, so its maintenance switch never races another test's reading of the state.
/// </summary>
[Collection(SiteFixture.HubState)]
public sealed class HubPageTests(SiteFixture site)
{
    [Fact]
    public async Task Status_shows_the_hubs_state_and_counts()
    {
        var html = await GetTextAsync(site.ProdUrl, "/status");
        Assert.Contains("hub-chip--good\">Online</span>", html, StringComparison.Ordinal);
        Assert.Contains("<dt>Riders online</dt>", html, StringComparison.Ordinal);
        Assert.Contains("Game builds accepted", html, StringComparison.Ordinal);
    }

    [Fact]
    public async Task Maintenance_shows_its_message_until_cleared()
    {
        await site.SetMaintenanceAsync("Back at 20:00");
        try
        {
            var status = await GetTextAsync(site.ProdUrl, "/status");
            Assert.Contains("hub-chip--warn\">Maintenance</span>", status, StringComparison.Ordinal);
            Assert.Contains("<p class=\"site-notice\">Back at 20:00</p>", status, StringComparison.Ordinal);
            var home = await GetTextAsync(site.ProdUrl, "/");     // round WHB: home's Online section says it
            Assert.Contains("<p class=\"home-msg\" data-test=\"maintenance\">Back at 20:00</p>", home,
                StringComparison.Ordinal);
        }
        finally
        {
            await site.SetMaintenanceAsync(null);
        }
        Assert.DoesNotContain("site-notice", await GetTextAsync(site.ProdUrl, "/status"), StringComparison.Ordinal);
    }

    [Fact]
    public async Task A_page_that_says_the_hub_is_unreachable_is_never_cached()
    {
        // Round WB7c (the WB7 security review): the Development site has no hub, and the output cache on. Every page's
        // header says the hub is Unreachable, so no page is stored (PublicTests: with a hub, they are).
        using var http = new HttpClient(new HttpClientHandler { AllowAutoRedirect = false, UseCookies = false });
        var cancel = TestContext.Current.CancellationToken;
        async Task<HttpResponseMessage> TwiceAsync(string path)
        {
            (await http.GetAsync(new Uri(site.DevUrl, path), cancel)).Dispose();
            return await http.GetAsync(new Uri(site.DevUrl, path), cancel);
        }
        foreach (var path in new[] { "/legal/notices", "/status", "/" })
        {
            using var page = await TwiceAsync(path);
            Assert.Equal(HttpStatusCode.OK, page.StatusCode);
            Assert.Contains("Unreachable", await page.Content.ReadAsStringAsync(cancel), StringComparison.Ordinal);
            Assert.Null(page.Headers.Age);
        }
    }

    [Fact]
    public async Task Too_many_requests_from_one_address_get_the_429_page_and_others_dont()
    {
        // Round WB7c (ASVS V11.1.4): the Development site keeps the default limit (120 at once, then 3 a second).
        // The site trusts X-Forwarded-For from loopback, as from Caddy: this test's own address, its own bucket.
        using var http = new HttpClient(new HttpClientHandler { AllowAutoRedirect = false, UseCookies = false });
        var cancel = TestContext.Current.CancellationToken;
        var address = "203.0.113." + Random.Shared.Next(1, 200).ToString(System.Globalization.CultureInfo.InvariantCulture);
        async Task<(HttpStatusCode Status, string Body)> AskAsync(string from)
        {
            using var request = new HttpRequestMessage(HttpMethod.Get, new Uri(site.DevUrl, "/legal/terms"));
            request.Headers.Add("X-Forwarded-For", from);
            using var answer = await http.SendAsync(request, cancel);
            return (answer.StatusCode, await answer.Content.ReadAsStringAsync(cancel));
        }
        var answers = new List<(HttpStatusCode Status, string Body)>();
        for (var i = 0; i < 160; i++)
        {
            answers.Add(await AskAsync(address));
        }
        Assert.Equal(HttpStatusCode.OK, answers[0].Status);
        var limited = answers.FirstOrDefault(a => a.Status == HttpStatusCode.TooManyRequests);
        Assert.True(limited.Body is not null, "160 quick requests were never limited");
        Assert.Contains("Too many requests", limited.Body, StringComparison.Ordinal);
        Assert.Equal(HttpStatusCode.OK, (await AskAsync("203.0.113.250")).Status);
    }

    [Fact]
    public async Task Without_a_hub_the_site_says_unreachable_and_nothing_more()
    {
        var html = await GetTextAsync(site.DevUrl, "/status");
        Assert.Contains("hub-chip--bad\">Unreachable</span>", html, StringComparison.Ordinal);
        Assert.DoesNotContain("<dt>Riders online</dt>", html, StringComparison.Ordinal);
    }

    [Fact]
    public async Task Health_answers_on_loopback_only()
    {
        using var http = new HttpClient();
        var cancel = TestContext.Current.CancellationToken;
        using var prod = await http.GetAsync(new Uri(site.ProdUrl, "/healthz"), cancel);
        Assert.Equal(HttpStatusCode.OK, prod.StatusCode);
        using (var json = JsonDocument.Parse(await prod.Content.ReadAsStringAsync(cancel)))
        {
            Assert.Equal("ok", json.RootElement.GetProperty("web").GetString());
            Assert.Equal("online", json.RootElement.GetProperty("hub").GetString());
        }
        using var dev = await http.GetAsync(new Uri(site.DevUrl, "/healthz"), cancel);
        Assert.Contains("\"hub\": \"unreachable\"", await dev.Content.ReadAsStringAsync(cancel),
            StringComparison.Ordinal);
        // Through Caddy the Host is the site's name: then health is not there at all.
        using var named = new HttpRequestMessage(HttpMethod.Get, new Uri(site.ProdUrl, "/healthz"));
        named.Headers.Host = "example.invalid";
        using var refused = await http.SendAsync(named, cancel);
        Assert.Equal(HttpStatusCode.NotFound, refused.StatusCode);
    }

    [Fact]
    public async Task Robots_are_kept_out()
    {
        Assert.Equal("User-agent: *\nDisallow: /\n", await GetTextAsync(site.ProdUrl, "/robots.txt"));
    }

    [Theory]
    [InlineData("/")]
    [InlineData("/status")]
    [InlineData("/legal/privacy")]
    [InlineData("/legal/terms")]
    [InlineData("/legal/notices")]
    [InlineData("/not-found")]
    public async Task Public_pages_set_no_cookies(string path)
    {
        using var http = new HttpClient(new HttpClientHandler { UseCookies = false });
        using var response = await http.GetAsync(new Uri(site.ProdUrl, path), TestContext.Current.CancellationToken);
        Assert.False(response.Headers.Contains("Set-Cookie"), $"{path} set a cookie");
    }

    [Fact]
    public async Task Hsts_is_sent_over_https_behind_the_proxy()
    {
        using var http = new HttpClient();
        var cancel = TestContext.Current.CancellationToken;
        using var proxied = new HttpRequestMessage(HttpMethod.Get, site.ProdUrl);
        proxied.Headers.Host = "example.invalid";
        proxied.Headers.Add("X-Forwarded-Proto", "https");
        using var response = await http.SendAsync(proxied, cancel);
        Assert.Equal("max-age=15552000; includeSubDomains", response.Headers.GetValues("Strict-Transport-Security").Single());
        using var plain = await http.GetAsync(site.ProdUrl, cancel);
        Assert.False(plain.Headers.Contains("Strict-Transport-Security"));
    }

    private async Task<string> GetTextAsync(Uri url, string path)
    {
        using var http = new HttpClient();
        using var response = await http.GetAsync(new Uri(url, path), TestContext.Current.CancellationToken);
        Assert.True(response.StatusCode == HttpStatusCode.OK, $"{path}: {response.StatusCode}\n{site.Logs()}");
        return await response.Content.ReadAsStringAsync(TestContext.Current.CancellationToken);
    }
}
