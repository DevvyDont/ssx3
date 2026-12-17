using System.Net;
using Deque.AxeCore.Commons;
using Deque.AxeCore.Playwright;
using Microsoft.Playwright;
using Xunit;

namespace Ssx3Web.E2E;

/// <summary>
/// Round WB6b (WEB.md 4 "/get", Q-WEB7): a signed-in rider downloads the build in use from /get (its facts and guide
/// on the page), the download is counted on their admin page, another build's id is 404, and nobody signed out gets
/// either. Uses account 1048 (shared with the other public page tests: it only reads, and its own count). Round WR:
/// the page is public (sign in, or redeem an invite); the download still needs a sign-in.
/// </summary>
[Collection(SiteFixture.HubState)]
public sealed class GetTests(SiteFixture site)
{
    [Theory]
    [InlineData(1440, 900)]
    [InlineData(390, 844)]
    public async Task A_rider_downloads_the_build_in_use_from_get(int width, int height)
    {
        var context = await site.Browser.NewContextAsync(new BrowserNewContextOptions
        {
            ViewportSize = new ViewportSize { Width = width, Height = height },
            AcceptDownloads = true,
        });
        var page = await context.NewPageAsync();
        Assert.Equal("/account", await site.SignInAsync(page, (100000000000000000L + 1048).ToString(
            System.Globalization.CultureInfo.InvariantCulture)));
        await page.GotoAsync(site.ProdUrl.ToString());
        await page.Locator("[data-test=hero]").GetByRole(AriaRole.Link, new() { Name = "Get SSX3+" })
            .ClickAsync();                                                                  // round WHB: the hero's
        await Assertions.Expect(page.Locator("[data-test=download] h2")).ToHaveTextAsync("The download: 0.6.2-alpha");
        await Assertions.Expect(page.Locator("[data-test=guide] pre")).ToContainTextAsync("the tester guide");
        await CheckAsync(page, $"get-{width}");

        var waiting = page.WaitForDownloadAsync();
        await page.Locator("[data-test=download-button]").ClickAsync();
        var download = await waiting;
        Assert.Equal($"ssx3-{SiteFixture.DownloadId}.zip", download.SuggestedFilename);
        var saved = Path.Combine(Path.GetTempPath(), "ssx3web-e2e-got-" + Guid.NewGuid().ToString("N"));
        await download.SaveAsAsync(saved);
        Assert.Equal(SiteFixture.DownloadSize, new FileInfo(saved).Length);
        File.Delete(saved);

        var other = await page.GotoAsync(new Uri(site.ProdUrl, "/get/download/0.6.1-alpha%2Baaa25bd6").ToString());
        Assert.Equal(404, other!.Status);
        await context.CloseAsync();

        if (width == 1440)
        {
            var admin = await site.Browser.NewContextAsync();
            var root = await admin.NewPageAsync();
            Assert.Equal("/account", await site.SignInAsync(root, SiteFixture.RootAdminDiscordId));
            await root.GotoAsync(new Uri(site.ProdUrl, "/admin/accounts/1048").ToString());
            await Assertions.Expect(root.Locator("[data-test=downloads]")).ToContainTextAsync(SiteFixture.DownloadId);
            await admin.CloseAsync();
        }
    }

    [Fact]
    public async Task Nobody_signed_out_gets_the_zip_but_the_page_is_public()
    {
        var cancel = TestContext.Current.CancellationToken;
        using var http = new HttpClient(new HttpClientHandler { AllowAutoRedirect = false, UseCookies = false });
        using (var zip = await http.GetAsync(new Uri(site.ProdUrl,
                   "/get/download/" + Uri.EscapeDataString(SiteFixture.DownloadId)), cancel))
        {
            Assert.Equal(HttpStatusCode.Redirect, zip.StatusCode);
            Assert.Equal("/signin", new Uri(site.ProdUrl, zip.Headers.Location!).AbsolutePath);
        }
        using var page = await http.GetAsync(new Uri(site.ProdUrl, "/get"), cancel);
        Assert.Equal(HttpStatusCode.OK, page.StatusCode);
        Assert.False(page.Headers.Contains("Set-Cookie"));
        var html = await page.Content.ReadAsStringAsync(cancel);
        Assert.Contains("href=\"redeem\"", html, StringComparison.Ordinal);
        Assert.DoesNotContain("get/download/", html, StringComparison.Ordinal);
        Assert.DoesNotContain(SiteFixture.DownloadId, html, StringComparison.Ordinal);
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
