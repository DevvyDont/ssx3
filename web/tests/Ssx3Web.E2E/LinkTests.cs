using System.Net;
using System.Net.Http.Json;
using System.Text.Json;
using Deque.AxeCore.Commons;
using Deque.AxeCore.Playwright;
using Microsoft.Playwright;
using Xunit;

namespace Ssx3Web.E2E;

/// <summary>
/// Round LW (the launcher's DESIGN.md 2.4 items 3, 5, 8): the link flow on the Production site, the launcher's half
/// over HTTP and the rider's in the browser: a code pending, linked from /link (confirm, linked), declined, a code that
/// doesn't work; the account page's Linked PCs and Unlink; the admin account page's list. Every page through axe at
/// both widths, with snapshots; then no key, link code or user code anywhere in the site's own output.
/// </summary>
[Collection(SiteFixture.HubState)]       // with the admin tests: no extra browser running beside the timed checks
public sealed class LinkTests(SiteFixture site)
{
    private const string Rider = "1056";     // no other E2E test uses this account
    private static CancellationToken Cancel => TestContext.Current.CancellationToken;
    private static readonly List<string> Secrets = [];

    private async Task<(string LinkCode, string UserCode, string Verify)> StartAsync(HttpClient http)
    {
        using var response = await http.PostAsync(new Uri(site.ProdUrl, "/get/link/start"), null, Cancel);
        Assert.Equal(HttpStatusCode.OK, response.StatusCode);
        using var json = JsonDocument.Parse(await response.Content.ReadAsStringAsync(Cancel));
        var r = json.RootElement;
        var start = (r.GetProperty("link_code").GetString()!, r.GetProperty("user_code").GetString()!,
            r.GetProperty("verify_url_complete").GetString()!);
        lock (Secrets)
        {
            Secrets.Add(start.Item1);
            Secrets.Add(start.Item2);
        }
        return start;
    }

    private async Task<(HttpStatusCode, string)> PollAsync(HttpClient http, string linkCode)
    {
        using var response = await http.PostAsJsonAsync(new Uri(site.ProdUrl, "/get/link/token"),
            new Dictionary<string, string> { ["link_code"] = linkCode }, Cancel);
        return (response.StatusCode, await response.Content.ReadAsStringAsync(Cancel));
    }

    [Theory]
    [InlineData(1440, 900)]
    [InlineData(390, 844)]
    public async Task A_rider_links_a_launcher_on_link_and_sees_it_on_the_account_page(int width, int height)
    {
        using var http = new HttpClient();
        var context = await site.Browser.NewContextAsync(new BrowserNewContextOptions
        {
            ViewportSize = new ViewportSize { Width = width, Height = height },
        });
        var page = await context.NewPageAsync();
        Assert.Equal("/account", await site.SignInAsync(page, (100000000000000000L + long.Parse(Rider,
            System.Globalization.CultureInfo.InvariantCulture)).ToString(System.Globalization.CultureInfo.InvariantCulture)));

        // The launcher asks; until the rider decides, its poll is 428.
        var (linkCode, userCode, verify) = await StartAsync(http);
        Assert.Equal(HttpStatusCode.PreconditionRequired, (await PollAsync(http, linkCode)).Item1);

        // The launcher's link: the code and the rider's name, Link or Decline.
        await page.GotoAsync(verify);
        await Assertions.Expect(page.Locator("[data-test=confirm]")).ToContainTextAsync(userCode);
        await Assertions.Expect(page.Locator("[data-test=confirm]")).ToContainTextAsync(
            "It can only download SSX3+ releases.");
        await CheckAsync(page, $"link-confirm-{width}");
        await page.Locator("[data-test=link-button]").ClickAsync();
        await Assertions.Expect(page.Locator("[data-test=linked]")).ToBeVisibleAsync();
        Assert.DoesNotContain(userCode, page.Url, StringComparison.Ordinal);
        await CheckAsync(page, $"link-linked-{width}");

        var (status, body) = await PollAsync(http, linkCode);
        Assert.Equal(HttpStatusCode.OK, status);
        var key = JsonDocument.Parse(body).RootElement.GetProperty("key").GetString()!;
        lock (Secrets)
        {
            Secrets.Add(key);
        }
        Assert.Equal(HttpStatusCode.Gone, (await PollAsync(http, linkCode)).Item1);      // a code links once

        // Declined: the launcher's poll is 403.
        var declined = await StartAsync(http);
        await page.GotoAsync(declined.Verify);
        await page.GetByRole(AriaRole.Button, new() { Name = "Decline" }).ClickAsync();
        await Assertions.Expect(page.Locator("[data-test=declined]")).ToBeVisibleAsync();
        await CheckAsync(page, $"link-declined-{width}");
        Assert.Equal(HttpStatusCode.Forbidden, (await PollAsync(http, declined.LinkCode)).Item1);

        // A used code, and a code nobody asked for: one message for both.
        await page.GotoAsync(declined.Verify);
        await Assertions.Expect(page.Locator("[data-test=invalid]")).ToBeVisibleAsync();
        await page.GotoAsync(new Uri(site.ProdUrl, "/link?code=bcdf-ghjk").ToString());
        await Assertions.Expect(page.Locator("[data-test=invalid]")).ToBeVisibleAsync();
        await CheckAsync(page, $"link-invalid-{width}");

        // The account page lists the PC by its key hash's first 8 hex digits; Unlink ends it.
        var shortHash = Convert.ToHexStringLower(System.Security.Cryptography.SHA256.HashData(
            System.Text.Encoding.UTF8.GetBytes(key)))[..8];
        await page.GotoAsync(new Uri(site.ProdUrl, "/account").ToString());
        var panel = page.Locator("[data-test=linked-pcs]");
        await Assertions.Expect(panel).ToContainTextAsync("PC " + shortHash);
        await CheckAsync(page, $"account-linked-{width}");
        await panel.ScreenshotAsync(new LocatorScreenshotOptions
        {
            Path = Path.Combine(site.SnapshotDir, $"account-linked-pcs-{width}-hub.png"),
            Animations = ScreenshotAnimations.Disabled,
        });
        await page.GetByRole(AriaRole.Button, new() { Name = "Unlink PC " + shortHash, Exact = false }).ClickAsync();
        await Assertions.Expect(page.Locator(".site-notice--good")).ToContainTextAsync("unlinked");
        await Assertions.Expect(panel).ToContainTextAsync("unlinked on this website");

        // The ended key: the launcher's next update request is 401 (it deletes the key and offers to link again).
        using (var request = new HttpRequestMessage(HttpMethod.Get, new Uri(site.ProdUrl, "/get/update/alpha")))
        {
            request.Headers.Authorization = new System.Net.Http.Headers.AuthenticationHeaderValue("Bearer", key);
            using var refused = await http.SendAsync(request, Cancel);
            Assert.Equal(HttpStatusCode.Unauthorized, refused.StatusCode);
        }
        await context.CloseAsync();

        if (width == 1440)
        {
            var admin = await site.Browser.NewContextAsync(new BrowserNewContextOptions
            {
                ViewportSize = new ViewportSize { Width = 1440, Height = 900 },
            });
            var root = await admin.NewPageAsync();
            Assert.Equal("/account", await site.SignInAsync(root, SiteFixture.RootAdminDiscordId));
            await root.GotoAsync(new Uri(site.ProdUrl, "/admin/accounts/" + Rider).ToString());
            await root.Locator(".admin[data-live=ready]").WaitForAsync();     // the circuit's render, not prerender's
            await Assertions.Expect(root.Locator("[data-test=admin-links]")).ToContainTextAsync(shortHash);
            await root.Locator("[data-test=admin-links]").ScreenshotAsync(new LocatorScreenshotOptions
            {
                Path = Path.Combine(site.SnapshotDir, "admin-linked-pcs-1440-hub.png"),
                Animations = ScreenshotAnimations.Disabled,
            });
            await admin.CloseAsync();
        }

        // The privacy rule: nothing the launcher or the rider was given is in the site's output (its own log levels:
        // the box's).
        var logs = site.Logs();
        lock (Secrets)
        {
            foreach (var secret in Secrets)
            {
                Assert.DoesNotContain(secret, logs, StringComparison.Ordinal);
                Assert.DoesNotContain(secret[3..], logs, StringComparison.Ordinal);
            }
        }
        Assert.DoesNotContain("dk_", logs, StringComparison.Ordinal);
        Assert.DoesNotContain("lc_", logs, StringComparison.Ordinal);
    }

    [Fact]
    public async Task Link_needs_a_sign_in_and_keeps_the_code_through_it()
    {
        using var http = new HttpClient(new HttpClientHandler { AllowAutoRedirect = false, UseCookies = false });
        using var answer = await http.GetAsync(new Uri(site.ProdUrl, "/link?code=BCDF-GHJK"), Cancel);
        Assert.Equal(HttpStatusCode.Redirect, answer.StatusCode);
        var to = new Uri(site.ProdUrl, answer.Headers.Location!);
        Assert.Equal("/signin", to.AbsolutePath);
        Assert.Contains(Uri.EscapeDataString("/link?code=BCDF-GHJK"), to.Query, StringComparison.Ordinal);
    }

    private async Task CheckAsync(IPage page, string shot)
    {
        await page.EvaluateAsync("document.fonts.ready");
        var result = await page.RunAxe(new AxeRunOptions { RunOnly = RunOnlyOptions.Tags(SiteTests.AxeTags) });
        Assert.True(result.Violations.Length == 0, SiteTests.Describe(result.Violations));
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
