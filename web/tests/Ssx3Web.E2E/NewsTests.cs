using Deque.AxeCore.Commons;
using Deque.AxeCore.Playwright;
using Microsoft.Playwright;
using Xunit;

namespace Ssx3Web.E2E;

/// <summary>
/// Round WB6a (WEB.md 4 "/admin/news", "/news", Q-WEB11): the root admin writes a post in the admin panel (its
/// address from the title, the preview), publishes it, and a rider reads it on /news, on its page and on home; a draft
/// stays unseen. Reads accounts 1044-1049 like the other public page tests. Round PNV: a release only in the downloads
/// folder is in the patch-notes picker and on /news?kind=patch.
/// </summary>
[Collection(SiteFixture.HubState)]
public sealed class NewsTests(SiteFixture site)
{
    private static string Discord(int account) => (100000000000000000L + account).ToString(
        System.Globalization.CultureInfo.InvariantCulture);

    [Fact]
    public async Task A_post_written_and_published_in_admin_shows_on_news_and_home()
    {
        var admin = await NewPageAsync();
        Assert.Equal("/account", await site.SignInAsync(admin, SiteFixture.RootAdminDiscordId));
        await admin.GotoAsync(new Uri(site.ProdUrl, "/admin/news").ToString());
        await admin.Locator(".admin[data-live=ready]").WaitForAsync();
        await Assertions.Expect(admin.GetByRole(AriaRole.Link, new() { Name = "New post" })).ToHaveAttributeAsync("href", "admin/news/new");
        await admin.GotoAsync(new Uri(site.ProdUrl, "/admin/news/new").ToString());   // a fresh page: its circuit, then type
        await admin.Locator(".admin[data-live=ready]").WaitForAsync();
        await admin.GetByLabel("Title").FillAsync("Alpha build night");
        await Assertions.Expect(admin.GetByLabel("Address")).ToHaveValueAsync("alpha-build-night");
        await admin.GetByLabel("Text", new() { Exact = true }).FillAsync("We're **live** tonight.\n\n## What's new\n\n- Track pages\n- News");
        await admin.Locator("[data-test=preview-tab]").ClickAsync();
        await Assertions.Expect(admin.Locator("[data-test=preview] h3")).ToHaveTextAsync("What's new");
        await CheckAsync(admin, "admin-news-edit-1440");
        await admin.GetByRole(AriaRole.Button, new() { Name = "Save draft" }).ClickAsync();
        await Assertions.Expect(admin).ToHaveURLAsync(new System.Text.RegularExpressions.Regex("/admin/news/[0-9]+$"));
        await Assertions.Expect(admin.Locator("[data-test=editor] .hub-caption")).ToHaveTextAsync("Draft");

        var rider = await NewPageAsync(390, 844);
        Assert.Equal("/account", await site.SignInAsync(rider, Discord(1049)));
        var draft = await rider.GotoAsync(new Uri(site.ProdUrl, "/news/alpha-build-night").ToString());
        Assert.Equal(404, draft!.Status);

        await admin.GetByRole(AriaRole.Button, new() { Name = "Publish" }).ClickAsync();
        await Assertions.Expect(admin.Locator(".hub-toast")).ToContainTextAsync("Published");
        await Assertions.Expect(admin.Locator("[data-test=public-link]")).ToBeVisibleAsync();

        await rider.GotoAsync(new Uri(site.ProdUrl, "/news").ToString());
        await Assertions.Expect(rider.Locator("[data-test=posts]")).ToContainTextAsync("Alpha build night");
        await CheckAsync(rider, "news-390");
        await rider.GetByRole(AriaRole.Link, new() { Name = "Alpha build night" }).ClickAsync();
        await Assertions.Expect(rider.Locator("[data-test=post] strong")).ToHaveTextAsync("live");
        await CheckAsync(rider, "news-post-390");
        await rider.GotoAsync(site.ProdUrl.ToString());
        await Assertions.Expect(rider.Locator("[data-test=news]")).ToContainTextAsync("Alpha build night");

        await admin.Context.CloseAsync();
        await rider.Context.CloseAsync();
    }

    [Fact]
    public async Task Patch_notes_offer_a_release_made_after_the_site_s_build()
    {
        var later = SiteFixture.LaterId.Split('+')[0];
        var admin = await NewPageAsync();
        Assert.Equal("/account", await site.SignInAsync(admin, SiteFixture.RootAdminDiscordId));
        await admin.GotoAsync(new Uri(site.ProdUrl, "/admin/news/new").ToString());
        await admin.Locator(".admin[data-live=ready]").WaitForAsync();
        await admin.GetByLabel("Kind").SelectOptionAsync("patch");
        await Assertions.Expect(admin.GetByLabel("Version")).ToHaveValueAsync(later);   // the newest, without notes
        await Assertions.Expect(admin.GetByLabel("Address")).ToHaveValueAsync("patch-" + later.Replace('.', '-'));
        await CheckAsync(admin, "admin-news-patch-1440");

        var rider = await NewPageAsync(390, 844);
        Assert.Equal("/account", await site.SignInAsync(rider, Discord(1049)));
        await rider.GotoAsync(new Uri(site.ProdUrl, "/news?kind=patch").ToString());
        await Assertions.Expect(rider.Locator("[data-test=releases] li").First).ToContainTextAsync(later);
        await CheckAsync(rider, "news-patch-390");

        await admin.Context.CloseAsync();
        await rider.Context.CloseAsync();
    }

    private async Task<IPage> NewPageAsync(int width = 1440, int height = 900)
    {
        var context = await site.Browser.NewContextAsync(new BrowserNewContextOptions
        {
            ViewportSize = new ViewportSize { Width = width, Height = height },
        });
        return await context.NewPageAsync();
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
