using Bunit;
using Ssx3Web.Components.Pages;
using Ssx3Web.Components.Pages.Dev;
using Xunit;

namespace Ssx3Web.Components.Tests;

/// <summary>
/// Round WB0 (WEB.md 7, 8), WB1: the pages and the layout render, the gallery shows every Hub component, and
/// nothing renders a style attribute or an inline event handler (the CSP would block them).
/// </summary>
public sealed class PageTests : HubTestContext
{
    private static readonly string[] HubRoots =
    [
        "hub-panel", "hub-plate", "hub-btn", "hub-badge", "hub-hex", "hub-slotbar", "hub-row", "hub-place",
        "hub-ridercard", "hub-trackcard", "hub-tabs", "hub-dialog", "hub-sheet", "hub-toast", "hub-spinner",
        "hub-ping", "hub-pips", "hub-code", "hub-chip",
    ];

    [Fact]
    public void Gallery_shows_every_hub_component()
    {
        var cut = Render<Gallery>();
        foreach (var root in HubRoots)
        {
            Assert.True(cut.FindAll("." + root).Count > 0, $"the gallery has no .{root}");
        }
    }

    [Fact]
    public void Pages_render_no_inline_styles_or_handlers()
    {
        var pages = new[]
        {
            Render<Gallery>().Markup, Render<Home>().Markup, Render<NotFound>().Markup, Render<Status>().Markup,
            Render<Pages.Legal.Privacy>().Markup, Render<Pages.Legal.Terms>().Markup,
            Render<Pages.Legal.Notices>().Markup, Render<Pages.Account.SignIn>().Markup,
            Render<Pages.Account.Denied>(p => p.Add(d => d.Why, "invite")).Markup,
            Render<Pages.Account.AccountPage>().Markup,
            Render<Layout.SiteLayout>(p => p.Add(l => l.Body, b => b.AddContent(0, "page"))).Markup,
        };
        foreach (var markup in pages)
        {
            Assert.DoesNotContain(" style=", markup, StringComparison.OrdinalIgnoreCase);
            Assert.DoesNotMatch(@"\son[a-z]+=", markup);
        }
    }
}
