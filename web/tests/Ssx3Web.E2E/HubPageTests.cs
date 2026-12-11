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
            var home = await GetTextAsync(site.ProdUrl, "/");
            Assert.Contains("<p class=\"site-notice\">Back at 20:00</p>", home, StringComparison.Ordinal);
        }
        finally
        {
            await site.SetMaintenanceAsync(null);
        }
        Assert.DoesNotContain("site-notice", await GetTextAsync(site.ProdUrl, "/status"), StringComparison.Ordinal);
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
        Assert.Equal("max-age=15552000", response.Headers.GetValues("Strict-Transport-Security").Single());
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
