using Bunit;
using Microsoft.AspNetCore.Components;
using Microsoft.Extensions.DependencyInjection;
using Ssx3Web.Admin;
using Ssx3Web.Components.Pages;
using Ssx3Web.Components.Pages.Admin;
using Ssx3Web.Components.Pages.News;
using Ssx3Web.Components.Site;
using Ssx3Web.Data;
using Xunit;

namespace Ssx3Web.Components.Tests;

/// <summary>
/// Round WB6a (WEB.md 4 "/admin/news", "/news", Q-WEB11): writing a post (its address from the title), the preview
/// rendered as /news renders it, patch notes for a released version, publishing and taking down (audited), the rules
/// of the store (a published post keeps its address and is never deleted), and the public pages: only published
/// posts, the kinds, the releases, and home's latest news.
/// </summary>
public sealed class AdminNewsTests : HubTestContext
{
    private static CancellationToken Cancel => Xunit.TestContext.Current.CancellationToken;

    private NewsStore Store => Services.GetRequiredService<NewsStore>();

    private async Task WriterAsync(long id = 1030, string name = "Slope23")
    {
        await Services.GetRequiredService<StaffStore>().SetAsync(id, [Permissions.News], 1002, Cancel);
        SignIn(id, name);
    }

    private static AngleSharp.Dom.IElement Button<T>(IRenderedComponent<T> page, string text) where T : IComponent =>
        page.FindAll("button").First(b => b.TextContent.Trim() == text);

    [Fact]
    public async Task A_new_post_takes_its_address_from_the_title_and_saves_as_an_audited_draft()
    {
        await WriterAsync();
        var page = Render<AdminNewsEdit>();
        page.WaitForAssertion(() => page.Find("#news-title"));
        page.Find("#news-title").Input("The alpha's next build & you");
        Assert.Equal("the-alphas-next-build-and-you", page.Find("#news-slug").GetAttribute("value"));
        page.Find("#news-body").Input("Hello **riders**.");
        Button(page, "Save draft").Click();

        page.WaitForAssertion(() => Assert.EndsWith("/admin/news/1", Services.GetRequiredService<NavigationManager>().Uri,
            StringComparison.Ordinal));
        var post = await Store.GetAsync(1, Cancel);
        Assert.NotNull(post);
        Assert.Equal(("the-alphas-next-build-and-you", "Hello **riders**.", "Slope23", false),
            (post.Slug, post.BodyMd, post.AuthorName, post.Published));
        var row = Assert.Single(await Services.GetRequiredService<AuditStore>().QueryAsync(new AuditQuery(), Cancel));
        Assert.Equal(("news.save", "news:new", "ok"), (row.Action, row.Target, row.Result));
    }

    [Fact]
    public async Task The_preview_renders_as_the_site_does_with_html_as_text()
    {
        await WriterAsync();
        var page = Render<AdminNewsEdit>();
        page.WaitForAssertion(() => page.Find("#news-body"));
        page.Find("#news-body").Input("# Big news\n\n<script>alert(1)</script>");
        page.Find("[data-test=preview-tab]").Click();
        var preview = page.Find("[data-test=preview]");
        Assert.Equal("Big news", preview.QuerySelector("h2")!.TextContent);
        Assert.Null(preview.QuerySelector("script"));
        Assert.Contains("<script>alert(1)</script>", preview.TextContent, StringComparison.Ordinal);   // as text
    }

    [Fact]
    public async Task Patch_notes_pick_a_released_version_and_follow_it()
    {
        await WriterAsync();
        var page = Render<AdminNewsEdit>();
        page.WaitForAssertion(() => page.Find("#news-kind"));
        page.Find("#news-kind").Change(NewsStore.Patch);
        var newest = NewsText.EmbeddedReleases[0].Version;
        Assert.Equal(newest, page.Find("#news-version").GetAttribute("value"));
        Assert.Equal(NewsText.PatchSlug(newest), page.Find("#news-slug").GetAttribute("value"));
        Assert.Equal($"Patch notes: {newest}", page.Find("#news-title").GetAttribute("value"));
    }

    [Fact]
    public async Task Publishing_and_taking_down_are_audited_and_change_what_news_shows()
    {
        await WriterAsync();
        var id = await Store.CreateAsync(new NewsDraft("hello", NewsStore.News, null, "Hello", "Hi."), 1030, "Slope23", Cancel);
        var page = Render<AdminNewsEdit>(p => p.Add(x => x.Id, id));
        page.WaitForAssertion(() => Button(page, "Publish"));
        Button(page, "Publish").Click();
        page.WaitForAssertion(() => Assert.Equal("Published", page.Find(".hub-toast").TextContent.Trim()));
        Assert.Equal("news/hello", page.Find("[data-test=public-link]").GetAttribute("href"));
        Assert.True(page.Find("#news-slug").HasAttribute("disabled"));                  // fixed once published
        Assert.NotNull(await Store.PublishedBySlugAsync("hello", Cancel));
        Assert.Contains(SiteCache.NewsTag, CacheStore.Evicted);      // round WB7b: the cached news pages go

        Button(page, "Take down").Click();
        page.Find("dialog textarea, [role=dialog] textarea").Input("posted too early");
        page.Find("[data-test=confirm]").Click();
        page.WaitForAssertion(() => Assert.Equal("Taken down", page.Find(".hub-toast").TextContent.Trim()));
        Assert.Null(await Store.PublishedBySlugAsync("hello", Cancel));
        Assert.DoesNotContain(page.FindAll("button"), b => b.TextContent.Trim() == "Delete");   // once published, never deleted

        var actions = (await Services.GetRequiredService<AuditStore>().QueryAsync(new AuditQuery(), Cancel))
            .Select(r => (r.Action, r.Reason)).ToList();
        Assert.Contains(("news.publish", "Published"), actions);
        Assert.Contains(("news.take-down", "posted too early"), actions);
    }

    [Fact]
    public async Task The_store_keeps_a_published_posts_address_and_never_deletes_it()
    {
        var id = await Store.CreateAsync(new NewsDraft("first", NewsStore.News, null, "First", ""), 1030, "Slope23", Cancel);
        await Assert.ThrowsAsync<ArgumentException>(() =>
            Store.CreateAsync(new NewsDraft("first", NewsStore.News, null, "Again", ""), 1030, "Slope23", Cancel));
        await Assert.ThrowsAsync<ArgumentException>(() =>
            Store.CreateAsync(new NewsDraft("patch-x", NewsStore.Patch, null, "No version", ""), 1030, "Slope23", Cancel));
        await Assert.ThrowsAsync<ArgumentException>(() =>
            Store.CreateAsync(new NewsDraft("Bad Slug", NewsStore.News, null, "x", ""), 1030, "Slope23", Cancel));
        Assert.True(await Store.SetPublishedAsync(id, true, Cancel));
        Assert.False(await Store.SetPublishedAsync(id, true, Cancel));                 // already published
        Assert.True(await Store.UpdateAsync(id, new NewsDraft("renamed", NewsStore.News, null, "First!", "x"), Cancel));
        Assert.Equal("first", (await Store.GetAsync(id, Cancel))!.Slug);
        await Store.SetPublishedAsync(id, false, Cancel);
        await Assert.ThrowsAsync<ArgumentException>(() => Store.DeleteAsync(id, Cancel));
        var draft = await Store.CreateAsync(new NewsDraft("draft", NewsStore.News, null, "Draft", ""), 1030, "Slope23", Cancel);
        Assert.True(await Store.DeleteAsync(draft, Cancel));
    }

    [Fact]
    public async Task News_shows_only_published_posts_by_kind_and_patch_notes_list_every_release()
    {
        SignIn(1001, "Zephyr");
        var news = await Store.CreateAsync(new NewsDraft("open", NewsStore.News, null, "The alpha is open", "Come **ride**."), 1030, "Slope23", Cancel);
        var version = NewsText.EmbeddedReleases[0].Version;
        var patch = await Store.CreateAsync(new NewsDraft(NewsText.PatchSlug(version), NewsStore.Patch, version, $"Patch notes: {version}", "- fixed"), 1030, "Slope23", Cancel);
        await Store.CreateAsync(new NewsDraft("secret", NewsStore.News, null, "Not yet", "draft"), 1030, "Slope23", Cancel);
        await Store.SetPublishedAsync(news, true, Cancel);
        await Store.SetPublishedAsync(patch, true, Cancel);

        var page = Render<NewsPage>();
        var titles = page.FindAll("[data-test=posts] .site-newscard__title").Select(t => t.TextContent.Trim()).ToList();
        Assert.Equal(2, titles.Count);
        Assert.DoesNotContain("Not yet", titles);
        Assert.Contains("Come ride.", page.Markup, StringComparison.Ordinal);            // the excerpt, as text

        NavigateTo("news?kind=patch");
        var patches = Render<NewsPage>();
        Assert.Equal([$"Patch notes: {version}"], patches.FindAll("[data-test=posts] .site-newscard__title").Select(t => t.TextContent.Trim()));
        var releases = patches.FindAll("[data-test=releases] li");
        Assert.Equal(NewsText.EmbeddedReleases.Count, releases.Count);
        Assert.Equal(NewsText.Page(NewsText.PatchSlug(version)), releases[0].QuerySelector("a")!.GetAttribute("href"));

        var post = Render<NewsPostPage>(p => p.Add(x => x.Slug, "open"));
        Assert.Equal("ride", post.Find("[data-test=post] strong").TextContent);
        Assert.Empty(Render<NewsPostPage>(p => p.Add(x => x.Slug, "secret")).FindAll("[data-test=post]"));
    }

    [Fact]
    public async Task Home_shows_the_latest_news_only_when_there_is_some()
    {
        SignIn(1001, "Zephyr");
        UseHubPath("/i/v1/races", """{"items":[],"next":null}""");
        UseHubPath("/i/v1/records", """{"epoch":"alpha","epochs":[],"boards":[]}""");
        Assert.Empty(Render<Home>().FindAll("[data-test=news]"));
        var id = await Store.CreateAsync(new NewsDraft("open", NewsStore.News, null, "The alpha is open", "Come ride."), 1030, "Slope23", Cancel);
        await Store.SetPublishedAsync(id, true, Cancel);
        var home = Render<Home>();
        Assert.Equal("The alpha is open", home.Find("[data-test=news] h3").TextContent.Trim());
    }
}
