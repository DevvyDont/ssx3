using System.Net;
using System.Text.Json;
using Deque.AxeCore.Commons;
using Deque.AxeCore.Playwright;
using Microsoft.Playwright;
using Xunit;

namespace Ssx3Web.E2E;

/// <summary>
/// Round WB2 (WEB.md 3.6, 4 "/account"): web sign-in against the fake Discord and the real hub on its fixture: who
/// may sign in (ok, banned, none, deleted, cancelled), the session cookie's shape, the account page (rename, devices,
/// export), signing out, a ban ending the session, the root admin, and forged cross-site POSTs refused. Each test signs
/// in its own fixture account in its own browser context, so tests don't share state.
/// </summary>
public sealed class AccountTests(SiteFixture site)
{
    private static string Discord(int account) => (100000000000000000L + account).ToString(
        System.Globalization.CultureInfo.InvariantCulture);

    [Fact]
    public async Task Signing_in_shows_the_account_with_a_host_only_session_cookie()
    {
        var page = await NewPageAsync();
        var verified = site.Discord.PkceVerified;

        Assert.Equal("/account", await site.SignInAsync(page, Discord(1001)));

        await Assertions.Expect(page.Locator("dd").First).ToHaveTextAsync("Zephyr");
        Assert.Equal(2, await page.Locator(".site-device").CountAsync());
        Assert.True(site.Discord.PkceVerified > verified, string.Join("\n", site.Discord.Problems));
        var cookies = await page.Context.CookiesAsync();
        var session = Assert.Single(cookies, c => c.Name == "__Host-ssx3web");
        Assert.True(session.HttpOnly);
        Assert.True(session.Secure);
        Assert.Equal(SameSiteAttribute.Lax, session.SameSite);
        Assert.Equal("/", session.Path);
        Assert.DoesNotContain(cookies, c => c.Name.Contains("Antiforgery", StringComparison.OrdinalIgnoreCase));
        var html = await page.ContentAsync();
        Assert.DoesNotContain(Discord(1001), html, StringComparison.Ordinal);
        var reload = await page.ReloadAsync();
        Assert.Equal("no-store", await reload!.HeaderValueAsync("cache-control"));
        await Assertions.Expect(page.GetByRole(AriaRole.Link, new() { Name = "Account" })).ToBeVisibleAsync();
        await page.Context.CloseAsync();
    }

    [Theory]
    [InlineData("100000000000001005", "/signin/denied/banned")]   // 1005 Hailstorm, banned
    [InlineData("100000000000009999", "/signin/denied/banned")]   // a banned Discord id with no account
    [InlineData("100000000000005555", "/redeem")]                 // no account: round WR's redeem page
    [InlineData("100000000000001006", "/redeem")]                 // 1006 Gone_Rider, deleted
    [InlineData(null, "/signin/denied/cancelled")]                // refused at Discord
    public async Task Only_the_hubs_ok_signs_in(string? discordId, string page)
    {
        var browser = await NewPageAsync();
        Assert.Equal(page, await site.SignInAsync(browser, discordId));
        Assert.DoesNotContain(await browser.Context.CookiesAsync(), c => c.Name == "__Host-ssx3web");
        await browser.GotoAsync(new Uri(site.ProdUrl, "/account").ToString());
        Assert.StartsWith("/signin", new Uri(browser.Url).AbsolutePath, StringComparison.Ordinal);
        await browser.Context.CloseAsync();
    }

    [Fact]
    public async Task Rename_checks_the_name_with_the_hub_then_changes_it()
    {
        var page = await NewPageAsync();
        Assert.Equal("/account", await site.SignInAsync(page, Discord(1030)));

        await page.GetByLabel("New rider name").FillAsync("Zephyr");
        await page.GetByRole(AriaRole.Button, new() { Name = "Change name" }).ClickAsync();
        await Assertions.Expect(page.Locator("#rider-name-error")).ToBeVisibleAsync();
        Assert.Contains("Free names:", await page.ContentAsync(), StringComparison.Ordinal);

        await page.GetByLabel("New rider name").FillAsync("E2E_Racer");
        await page.GetByRole(AriaRole.Button, new() { Name = "Change name" }).ClickAsync();
        await Assertions.Expect(page.GetByRole(AriaRole.Status)).ToContainTextAsync("Your rider name is changed");
        await Assertions.Expect(page.Locator("dd").First).ToHaveTextAsync("E2E_Racer");
        await page.Context.CloseAsync();
    }

    [Fact]
    public async Task A_device_signs_out_from_the_account_page()
    {
        var page = await NewPageAsync();
        Assert.Equal("/account", await site.SignInAsync(page, Discord(1040)));
        await Assertions.Expect(page.Locator(".site-device")).ToHaveCountAsync(1);

        await page.Locator(".site-device").First.GetByRole(AriaRole.Button).ClickAsync();

        await Assertions.Expect(page.GetByRole(AriaRole.Status)).ToContainTextAsync("That device is signed out");
        await Assertions.Expect(page.Locator(".site-device")).ToHaveCountAsync(0);
        await page.Context.CloseAsync();
    }

    [Fact]
    public async Task The_export_downloads_the_hubs_json()
    {
        var page = await NewPageAsync();
        Assert.Equal("/account", await site.SignInAsync(page, Discord(1003)));

        var download = await page.RunAndWaitForDownloadAsync(() =>
            page.GetByRole(AriaRole.Link, new() { Name = "Download my data" }).ClickAsync());

        Assert.Equal("ssx3-online-account.json", download.SuggestedFilename);
        using var json = JsonDocument.Parse(await File.ReadAllTextAsync((await download.PathAsync())!,
            TestContext.Current.CancellationToken));
        var game = json.RootElement.GetProperty("game_server");
        Assert.Equal(1003, game.GetProperty("export").GetProperty("account").GetProperty("id").GetInt64());
        var web = json.RootElement.GetProperty("website");                 // round WB7a: web.db's part
        Assert.Equal(JsonValueKind.Null, web.GetProperty("profile").ValueKind);   // round R4: the choice is the hub's
        Assert.Equal("anyone", game.GetProperty("export").GetProperty("social").GetProperty("prefs")
            .GetProperty("requests").GetString());                         // round S1's social part, passed through
        Assert.Equal(JsonValueKind.Array, web.GetProperty("deletion_requests").ValueKind);
        Assert.Equal(JsonValueKind.Null, web.GetProperty("staff").ValueKind);

        // The answer itself: an attachment, never cached; and nothing without the session.
        var cookie = (await page.Context.CookiesAsync()).Single(c => c.Name == "__Host-ssx3web");
        using var http = new HttpClient(new HttpClientHandler { AllowAutoRedirect = false, UseCookies = false });
        using var signedIn = new HttpRequestMessage(HttpMethod.Get, new Uri(site.ProdUrl, "/account/export"));
        signedIn.Headers.Add("Cookie", $"{cookie.Name}={cookie.Value}");
        using var answer = await http.SendAsync(signedIn, TestContext.Current.CancellationToken);
        Assert.Equal(HttpStatusCode.OK, answer.StatusCode);
        Assert.Equal("attachment", answer.Content.Headers.ContentDisposition?.DispositionType);
        Assert.True(answer.Headers.CacheControl?.NoStore, answer.Headers.CacheControl?.ToString());
        using var anonymous = await http.GetAsync(new Uri(site.ProdUrl, "/account/export"),
            TestContext.Current.CancellationToken);
        Assert.Equal(HttpStatusCode.Redirect, anonymous.StatusCode);
        Assert.Equal("/signin", new Uri(site.ProdUrl, anonymous.Headers.Location!).AbsolutePath);
        await page.Context.CloseAsync();
    }

    [Fact]
    public async Task Signing_out_ends_the_session()
    {
        var page = await NewPageAsync();
        Assert.Equal("/account", await site.SignInAsync(page, Discord(1004)));
        var copy = (await page.Context.CookiesAsync()).Single(c => c.Name == "__Host-ssx3web");
        using var http = new HttpClient(new HttpClientHandler { AllowAutoRedirect = false, UseCookies = false });
        async Task<HttpStatusCode> WithCopyAsync()
        {
            using var request = new HttpRequestMessage(HttpMethod.Get, new Uri(site.ProdUrl, "/account"));
            request.Headers.Add("Cookie", $"{copy.Name}={copy.Value}");
            using var answer = await http.SendAsync(request, TestContext.Current.CancellationToken);
            return answer.StatusCode;
        }
        Assert.Equal(HttpStatusCode.OK, await WithCopyAsync());

        await page.GetByRole(AriaRole.Button, new() { Name = "Sign out of the website" }).ClickAsync();
        // The URL, then the footer: not the load event, which Playwright sometimes misses after a redirect (SiteFixture).
        await page.WaitForURLAsync(new Uri(site.ProdUrl, "/").ToString(), new() { WaitUntil = WaitUntilState.Commit });
        await page.Locator("footer.site-footer").WaitForAsync();

        Assert.DoesNotContain(await page.Context.CookiesAsync(), c => c.Name == "__Host-ssx3web");
        await page.GotoAsync(new Uri(site.ProdUrl, "/account").ToString());
        Assert.Equal("/signin", new Uri(page.Url).AbsolutePath);
        // Round WB7c (ASVS V3.3.1): a copy of the cookie taken before signing out works no more.
        Assert.Equal(HttpStatusCode.Redirect, await WithCopyAsync());
        await page.Context.CloseAsync();
    }

    [Fact]
    public async Task A_ban_on_the_hub_ends_the_session_at_the_next_check()
    {
        var page = await NewPageAsync();
        Assert.Equal("/account", await site.SignInAsync(page, Discord(1020)));

        await site.HubWriteAsync(HttpMethod.Post, "i/v1/accounts/1020/ban");
        await Task.Delay(TimeSpan.FromSeconds(3), TestContext.Current.CancellationToken);   // re-checked every 2 s

        await page.GotoAsync(new Uri(site.ProdUrl, "/account").ToString());
        Assert.True(new Uri(page.Url).AbsolutePath == "/signin", "Still at " + page.Url + "; the sites' log:\n"
            + string.Join("\n", site.Logs().Split('\n').Where(l => l.Contains("hub", StringComparison.Ordinal)
                || l.Contains("1020", StringComparison.Ordinal)).TakeLast(40)));
        Assert.DoesNotContain(await page.Context.CookiesAsync(), c => c.Name == "__Host-ssx3web");
        await page.Context.CloseAsync();
    }

    [Fact]
    public async Task The_configured_discord_id_is_the_root_admin()
    {
        var page = await NewPageAsync();
        Assert.Equal("/account", await site.SignInAsync(page, SiteFixture.RootAdminDiscordId));
        await Assertions.Expect(page.Locator("dl.site-pairs")).ToContainTextAsync("Root admin");
        await page.Context.CloseAsync();

        var player = await NewPageAsync();
        Assert.Equal("/account", await site.SignInAsync(player, Discord(1011)));
        await Assertions.Expect(player.Locator("dl.site-pairs")).Not.ToContainTextAsync("admin");
        await player.Context.CloseAsync();
    }

    [Fact]
    public async Task Forged_cross_site_posts_are_refused()
    {
        var page = await NewPageAsync();
        Assert.Equal("/account", await site.SignInAsync(page, Discord(1012)));
        var cookie = (await page.Context.CookiesAsync()).Single(c => c.Name == "__Host-ssx3web");
        using var http = new HttpClient(new HttpClientHandler { AllowAutoRedirect = false, UseCookies = false });

        foreach (var (path, body) in new[] { ("/signout", ""), ("/account", "_handler=rename&NewName=Forged1") })
        {
            using var request = new HttpRequestMessage(HttpMethod.Post, new Uri(site.ProdUrl, path))
            {
                Content = new StringContent(body, System.Text.Encoding.UTF8, "application/x-www-form-urlencoded"),
            };
            request.Headers.Add("Cookie", $"{cookie.Name}={cookie.Value}");
            request.Headers.Add("Origin", "https://evil.example");
            request.Headers.Add("Sec-Fetch-Site", "cross-site");
            using var response = await http.SendAsync(request, TestContext.Current.CancellationToken);
            Assert.True(response.StatusCode == HttpStatusCode.BadRequest,
                $"{path}: {(int)response.StatusCode}\n{site.Logs()}");
        }

        // Still signed in, and the name unchanged.
        await page.GotoAsync(new Uri(site.ProdUrl, "/account").ToString());
        Assert.Equal("/account", new Uri(page.Url).AbsolutePath);
        await Assertions.Expect(page.Locator("dd").First).Not.ToHaveTextAsync("Forged1");
        await page.Context.CloseAsync();
    }

    [Fact]
    public async Task Sign_in_is_rate_limited_per_caller()
    {
        // The Development site allows 5 sign-in requests a minute; nothing else uses its sign-in.
        using var http = new HttpClient();
        var codes = new List<HttpStatusCode>();
        for (var i = 0; i < 7; i++)
        {
            using var response = await http.GetAsync(new Uri(site.DevUrl, "/signin"),
                TestContext.Current.CancellationToken);
            codes.Add(response.StatusCode);
        }
        Assert.Equal(HttpStatusCode.OK, codes[0]);
        Assert.Equal(HttpStatusCode.TooManyRequests, codes[^1]);
        using var home = await http.GetAsync(site.DevUrl, TestContext.Current.CancellationToken);
        Assert.Equal(HttpStatusCode.OK, home.StatusCode);
    }

    [Fact]
    public async Task A_game_sign_in_sent_to_the_sites_callback_goes_on_to_the_hubs_once()
    {
        // Round DA: Discord's desktop app sends every sign-in to the first registered redirect, this site's
        // /signin-discord. A state that isn't this site's goes on to the hub's callback (the query kept, relay=web);
        // one the hub passed here (relay=hub) is the handler's, which refuses it: never passed back.
        using var http = new HttpClient(new HttpClientHandler { AllowAutoRedirect = false, UseCookies = false });
        var cancel = TestContext.Current.CancellationToken;
        var address = "203.0.113." + Random.Shared.Next(1, 200).ToString(
            System.Globalization.CultureInfo.InvariantCulture);
        async Task<string?> WhereAsync(string query)
        {
            using var request = new HttpRequestMessage(HttpMethod.Get,
                new Uri(site.ProdUrl, "/signin-discord" + query));
            request.Headers.Add("X-Forwarded-For", address);     // its own sign-in bucket (the rate limit)
            using var answer = await http.SendAsync(request, cancel);
            Assert.Equal(HttpStatusCode.Redirect, answer.StatusCode);
            return answer.Headers.Location?.OriginalString;
        }
        const string Query = "?code=c0de&state=Hb3_state-from-token_urlsafe24Ab&iss=https%3A%2F%2Fdiscord.com";

        Assert.Equal("/auth/discord/callback" + Query + "&relay=web", await WhereAsync(Query));
        Assert.Equal("/signin/denied/failed", await WhereAsync(Query + "&relay=hub"));
    }

    [Theory]
    [InlineData(1440, 900)]
    [InlineData(390, 844)]
    public async Task The_account_page_passes_axe(int width, int height)
    {
        var page = await NewPageAsync(width, height);
        var errors = SiteTests.WatchErrors(page);
        Assert.Equal("/account", await site.SignInAsync(page, Discord(width > 1000 ? 1013 : 1014)));
        await page.EvaluateAsync("document.fonts.ready");

        var result = await page.RunAxe(new AxeRunOptions { RunOnly = RunOnlyOptions.Tags(SiteTests.AxeTags) });

        Assert.True(result.Violations.Length == 0, SiteTests.Describe(result.Violations));
        Assert.True(errors.Count == 0, string.Join("\n", errors));
        var wide = await page.EvaluateAsync<string[]>(SiteTests.OverflowScript);
        Assert.True(wide.Length == 0, "Wider than the viewport:\n" + string.Join("\n", wide));
        Directory.CreateDirectory(site.SnapshotDir);
        await page.ScreenshotAsync(new PageScreenshotOptions
        {
            Path = Path.Combine(site.SnapshotDir, $"account-{width}-hub.png"),
            FullPage = true,
            Animations = ScreenshotAnimations.Disabled,
        });
        await page.Context.CloseAsync();
    }

    private async Task<IPage> NewPageAsync(int width = 1440, int height = 900)
    {
        var context = await site.Browser.NewContextAsync(new BrowserNewContextOptions
        {
            ViewportSize = new ViewportSize { Width = width, Height = height },
            AcceptDownloads = true,
        });
        return await context.NewPageAsync();
    }
}
