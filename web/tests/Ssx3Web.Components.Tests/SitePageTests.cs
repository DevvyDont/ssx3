using Bunit;
using Microsoft.AspNetCore.Components;
using Ssx3Web.Components.Layout;
using Ssx3Web.Components.Pages;
using Ssx3Web.Components.Pages.Legal;
using Xunit;

namespace Ssx3Web.Components.Tests;

/// <summary>
/// Round WB1 (WEB.md 4, 5 "Home", "Status"): the first pages against a stand-in hub: the state chip in words, the
/// counts only when the hub answered, the maintenance message, the builds, the header and the legal pages.
/// </summary>
public sealed class SitePageTests : HubTestContext
{
    [Fact]
    public void Home_says_unreachable_and_shows_no_counts()
    {
        var cut = Render<Home>();
        Assert.Equal("Unreachable", cut.Find(".hub-chip").TextContent.Trim());
        Assert.Contains("bad", cut.Find(".hub-chip").ClassName, StringComparison.Ordinal);
        Assert.Empty(cut.FindAll(".site-facts"));
        Assert.Contains("can't reach the game server", cut.Markup, StringComparison.Ordinal);
        Assert.Contains("Checked at 12:00:00 UTC", cut.Markup, StringComparison.Ordinal);
    }

    [Fact]
    public void Home_shows_the_hubs_counts_when_online()
    {
        UseHub(FakeHub.StatusJson);
        var cut = Render<Home>();
        Assert.Equal("Online", cut.Find(".hub-chip").TextContent.Trim());
        Assert.Equal(["Riders online 2", "Races 1", "Searching 0", "Lobbies 1"],
            cut.FindAll(".site-facts > div").Select(d =>
                d.QuerySelector("dt")!.TextContent + " " + d.QuerySelector("dd")!.TextContent));
        Assert.Empty(cut.FindAll(".site-notice"));
    }

    [Fact]
    public void Status_shows_maintenance_its_message_and_the_builds()
    {
        UseHub(FakeHub.MaintenanceJson("Back at 20:00"));
        var cut = Render<Status>();
        var chip = cut.Find(".hub-chip");
        Assert.Equal("Maintenance", chip.TextContent.Trim());
        Assert.Contains("hub-chip--warn", chip.ClassList);
        Assert.Equal("Back at 20:00", cut.Find(".site-notice").TextContent);
        Assert.Contains("ALPHA 0.6.0", cut.Find(".site-pairs").TextContent, StringComparison.Ordinal);
        Assert.Contains("EU", cut.Find(".site-pairs").TextContent, StringComparison.Ordinal);
    }

    [Fact]
    public void Status_without_a_maintenance_message_says_so_plainly()
    {
        UseHub(FakeHub.MaintenanceJson(""));
        var cut = Render<Status>();
        Assert.Equal("The game server is in maintenance.", cut.Find(".site-notice").TextContent);
    }

    [Fact]
    public void Status_on_a_test_server_accepts_any_build()
    {
        UseHub(FakeHub.StatusJson.Replace("\"builds_any\": false", "\"builds_any\": true", StringComparison.Ordinal));
        var cut = Render<Status>();
        Assert.Contains("Any build", cut.Find(".site-pairs").TextContent, StringComparison.Ordinal);
    }

    [Fact]
    public void Pages_render_while_the_hub_is_still_answering()
    {
        UseHub(FakeHub.StatusJson);
        HoldHub();
        var status = Render<Status>();
        var home = Render<Home>();
        var layout = Render<SiteLayout>(p => p.Add(l => l.Body, (RenderFragment)(b => b.AddContent(0, "page"))));
        Assert.Empty(status.FindAll(".hub-chip"));
        Assert.Empty(home.FindAll(".hub-chip"));
        Assert.Empty(layout.FindAll(".hub-chip"));
        ReleaseHub();
        status.WaitForAssertion(() => Assert.Equal("Online", status.Find(".hub-chip").TextContent.Trim()));
        home.WaitForAssertion(() => Assert.Equal("Online", home.Find(".hub-chip").TextContent.Trim()));
        layout.WaitForAssertion(() => Assert.Contains("Online", layout.Find(".hub-chip").TextContent,
            StringComparison.Ordinal));
    }

    [Fact]
    public void Header_names_the_site_its_pages_and_the_servers_state()
    {
        UseHub(FakeHub.StatusJson);
        var cut = Render<SiteLayout>(p => p.Add(l => l.Body, (RenderFragment)(b => b.AddContent(0, "page"))));
        Assert.Equal("SSX 3 Online", cut.Find(".site-brand").TextContent);
        Assert.Equal(["Home", "Status", "Sign in"], cut.FindAll(".site-nav a").Select(a => a.TextContent));
        Assert.Equal("page", cut.Find(".site-nav a[aria-current=page]").GetAttribute("aria-current"));
        var state = cut.Find(".site-header__state");
        Assert.Equal("status", state.GetAttribute("href"));
        Assert.Equal("Alpha server Online", Squash(state.TextContent));
        Assert.Equal("true", state.QuerySelector(".hub-ping")!.GetAttribute("aria-hidden"));
        Assert.Equal(["Privacy", "Terms", "Notices"], cut.FindAll(".site-footer__links a").Select(a => a.TextContent));
    }

    [Fact]
    public void Legal_pages_say_what_is_kept_the_age_and_who_made_what()
    {
        var privacy = Render<Privacy>().Markup;
        Assert.Contains("for 14 days", privacy, StringComparison.Ordinal);
        Assert.Contains("for 30 days", privacy, StringComparison.Ordinal);
        Assert.Contains("__Host-ssx3web", privacy, StringComparison.Ordinal);
        Assert.Contains("never your Discord id", privacy, StringComparison.Ordinal);
        Assert.Contains("13 or older", Render<Terms>().Markup, StringComparison.Ordinal);
        var notices = Render<Notices>();
        Assert.Contains("not affiliated with", notices.Markup, StringComparison.Ordinal);
        Assert.Equal(["fonts/OFL-Audiowide.txt", "fonts/OFL-Saira.txt"],
            notices.FindAll("a").Select(a => a.GetAttribute("href")));
    }

    private static string Squash(string text) =>
        string.Join(' ', text.Split((char[]?)null, StringSplitOptions.RemoveEmptyEntries));
}
