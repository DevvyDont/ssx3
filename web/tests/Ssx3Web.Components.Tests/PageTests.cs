using Bunit;
using Ssx3Web.Components.Pages;
using Ssx3Web.Components.Pages.Dev;
using Xunit;

namespace Ssx3Web.Components.Tests;

/// <summary>
/// Round WB0 (WEB.md 7, 8): the pages render, the gallery shows every Hub component, and nothing renders a style
/// attribute or an inline event handler (the CSP would block them).
/// </summary>
public sealed class PageTests : HubTestContext
{
    private static readonly string[] HubRoots =
    [
        "hub-panel", "hub-plate", "hub-btn", "hub-badge", "hub-hex", "hub-slotbar", "hub-row", "hub-place",
        "hub-ridercard", "hub-trackcard", "hub-tabs", "hub-dialog", "hub-sheet", "hub-toast", "hub-spinner",
        "hub-ping", "hub-pips", "hub-code",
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
        foreach (var markup in new[] { Render<Gallery>().Markup, Render<Home>().Markup, Render<NotFound>().Markup })
        {
            Assert.DoesNotContain(" style=", markup, StringComparison.OrdinalIgnoreCase);
            Assert.DoesNotMatch(@"\son[a-z]+=", markup);
        }
    }
}
