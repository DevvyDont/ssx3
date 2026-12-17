using System.Net;
using Deque.AxeCore.Commons;
using Deque.AxeCore.Playwright;
using Microsoft.Playwright;
using Xunit;

namespace Ssx3Web.E2E;

/// <summary>
/// Round WB0 (WEB.md 6.6, 7, 8): the pages in a real browser: axe-core (WCAG 2.2 AA and best practices) at desktop
/// and phone widths with no console errors (a CSP violation is one; round WB1: with and without a hub), the
/// security headers, /dev outside Development, keyboard focus, and the live dialog, sheet and toast. Every checked
/// page's full-page snapshot is saved for review (SiteFixture.SnapshotDir).
/// </summary>
public sealed class SiteTests(SiteFixture site)
{
    internal static readonly string[] AxeTags =
        ["wcag2a", "wcag2aa", "wcag21a", "wcag21aa", "wcag22aa", "best-practice"];

    [Theory]
    [InlineData("/", 1440, 900, false)]
    [InlineData("/", 390, 844, false)]
    [InlineData("/not-found", 1440, 900, false)]
    [InlineData("/dev/gallery", 1440, 900, false)]
    [InlineData("/dev/gallery", 390, 844, false)]
    [InlineData("/status", 1440, 900, false)]
    [InlineData("/status", 390, 844, false)]
    [InlineData("/legal/privacy", 1440, 900, false)]
    [InlineData("/legal/terms", 390, 844, false)]
    [InlineData("/legal/notices", 1440, 900, false)]
    [InlineData("/", 1440, 900, true)]
    [InlineData("/", 390, 844, true)]
    [InlineData("/status", 1440, 900, true)]
    [InlineData("/status", 390, 844, true)]
    [InlineData("/signin", 1440, 900, true)]
    [InlineData("/signin", 390, 844, true)]
    [InlineData("/signin/denied/invite", 1440, 900, true)]
    public async Task Page_passes_axe_with_no_console_errors(string path, int width, int height, bool withHub)
    {
        var page = await NewPageAsync(width, height);
        var errors = WatchErrors(page);
        await page.GotoAsync(new Uri(withHub ? site.ProdUrl : site.DevUrl, path).ToString());
        await page.EvaluateAsync("document.fonts.ready");

        var result = await page.RunAxe(new AxeRunOptions { RunOnly = RunOnlyOptions.Tags(AxeTags) });

        Assert.True(result.Violations.Length == 0, Describe(result.Violations));
        Assert.True(errors.Count == 0, string.Join("\n", errors));
        // No sideways scrolling at any width (WEB.md 6.6, reflow): name the elements that stick out.
        var wide = await page.EvaluateAsync<string[]>(OverflowScript);
        Assert.True(wide.Length == 0, "Wider than the viewport:\n" + string.Join("\n", wide));
        // Every page's full-page snapshot, for review: gallery-1440.png, status-390-hub.png, ...
        var name = path == "/" ? "home" : path.Trim('/').Replace("dev/", "", StringComparison.Ordinal)
            .Replace('/', '-');
        Directory.CreateDirectory(site.SnapshotDir);
        await page.ScreenshotAsync(new PageScreenshotOptions
        {
            Path = Path.Combine(site.SnapshotDir, $"{name}-{width}{(withHub ? "-hub" : "")}.png"),
            FullPage = true,
            Animations = ScreenshotAnimations.Disabled,
        });
        await page.Context.CloseAsync();
    }

    [Fact]
    public async Task Responses_carry_the_security_headers()
    {
        using var http = new HttpClient();
        using var response = await http.GetAsync(site.DevUrl, TestContext.Current.CancellationToken);
        var csp = response.Headers.GetValues("Content-Security-Policy").ToList();
        Assert.Contains(csp, v => v.Contains("script-src 'self'", StringComparison.Ordinal)
            && v.Contains("style-src 'self'", StringComparison.Ordinal)
            && v.Contains("frame-ancestors 'none'", StringComparison.Ordinal));
        Assert.DoesNotContain(csp, v => v.Contains("unsafe", StringComparison.Ordinal));
        Assert.Equal("no-referrer", response.Headers.GetValues("Referrer-Policy").Single());
        Assert.Equal("nosniff", response.Headers.GetValues("X-Content-Type-Options").Single());
        Assert.Equal("same-origin", response.Headers.GetValues("Cross-Origin-Opener-Policy").Single());
        Assert.Equal("DENY", response.Headers.GetValues("X-Frame-Options").Single());
        var permissions = response.Headers.GetValues("Permissions-Policy").Single();
        Assert.Contains("camera=()", permissions, StringComparison.Ordinal);
        Assert.Equal("noindex, nofollow, noarchive", response.Headers.GetValues("X-Robots-Tag").Single());
        Assert.False(response.Headers.Contains("Server"));
    }

    [Fact]
    public async Task Gallery_is_not_found_outside_development()
    {
        using var http = new HttpClient();
        using var gallery = await http.GetAsync(new Uri(site.ProdUrl, "/dev/gallery"),
            TestContext.Current.CancellationToken);
        using var home = await http.GetAsync(site.ProdUrl, TestContext.Current.CancellationToken);
        Assert.Equal(HttpStatusCode.NotFound, gallery.StatusCode);
        Assert.Equal(HttpStatusCode.OK, home.StatusCode);
    }

    [Fact]
    public async Task Keyboard_focus_shows_the_focus_box()
    {
        var page = await NewPageAsync(1440, 900);
        await page.GotoAsync(new Uri(site.DevUrl, "/dev/gallery").ToString());
        var found = false;
        for (var i = 0; i < 60 && !found; i++)
        {
            await page.Keyboard.PressAsync("Tab");
            found = await page.EvaluateAsync<bool>("document.activeElement.classList.contains('hub-btn')");
        }
        Assert.True(found, "Tab never reached a button");
        // The focus box: the button gradient and the 3px white inner edge (hub.css, .hub-focusable).
        var shadow = await page.EvaluateAsync<string>("getComputedStyle(document.activeElement).boxShadow");
        Assert.Contains("rgb(255, 255, 255)", shadow, StringComparison.Ordinal);
        Assert.Contains("inset", shadow, StringComparison.Ordinal);
        await page.Context.CloseAsync();
    }

    [Fact]
    public async Task Text_on_the_focus_box_is_white()
    {
        // axe can't measure text on a gradient, so check the rule directly: on the orange box, everything but a
        // badge is white.
        var page = await NewPageAsync(1440, 900);
        await page.GotoAsync(new Uri(site.DevUrl, "/dev/gallery").ToString());
        var wrong = await page.EvaluateAsync<string[]>("""
            () => [...document.querySelectorAll('.hub-focus *')]
                .filter(e => !e.closest('.hub-badge') && e.textContent.trim() !== '' && e.children.length === 0)
                .filter(e => getComputedStyle(e).color !== 'rgb(255, 255, 255)')
                .map(e => `${e.className}: "${e.textContent.trim()}" is ${getComputedStyle(e).color}`)
            """);
        Assert.True(wrong.Length == 0, string.Join("\n", wrong));
        Assert.True(await page.Locator(".hub-focus").CountAsync() >= 3, "the gallery shows the focus box");
        await page.Context.CloseAsync();
    }

    [Fact]
    public async Task Live_dialog_traps_focus_and_closes_on_escape()
    {
        var page = await LiveGalleryAsync();
        var open = page.Locator("[data-test=open-dialog]");
        var dialog = page.Locator("dialog.hub-dialog[aria-labelledby^=dlg]");

        await open.ClickAsync();
        await Assertions.Expect(dialog).ToBeVisibleAsync();
        // showModal() focuses the first control: the safe choice.
        Assert.Equal("Keep riding", await page.EvaluateAsync<string>("document.activeElement.textContent.trim()"));
        Assert.True(await page.EvaluateAsync<bool>("document.activeElement.closest('dialog') !== null"));

        await page.Keyboard.PressAsync("Escape");
        await Assertions.Expect(dialog).ToBeHiddenAsync();
        Assert.True(await page.EvaluateAsync<bool>("document.activeElement.dataset.test === 'open-dialog'"));

        // Esc told the component, so the next click opens it again.
        await open.ClickAsync();
        await Assertions.Expect(dialog).ToBeVisibleAsync();
        await dialog.GetByRole(AriaRole.Button, new() { Name = "End the event" }).ClickAsync();
        await Assertions.Expect(dialog).ToBeHiddenAsync();
        var toast = page.Locator(".hub-toast-region[role=status] .hub-toast");
        await Assertions.Expect(toast).ToHaveTextAsync("Event ended");
        await page.Context.CloseAsync();
    }

    [Fact]
    public async Task Live_sheet_opens_and_closes()
    {
        var page = await LiveGalleryAsync();
        var sheet = page.Locator("dialog.hub-sheet");
        await page.Locator("[data-test=open-sheet]").ClickAsync();
        await Assertions.Expect(sheet).ToBeVisibleAsync();
        await sheet.GetByRole(AriaRole.Button, new() { Name = "Close" }).ClickAsync();
        await Assertions.Expect(sheet).ToBeHiddenAsync();
        await page.Context.CloseAsync();
    }

    private async Task<IPage> NewPageAsync(int width, int height)
    {
        var context = await site.Browser.NewContextAsync(new BrowserNewContextOptions
        {
            ViewportSize = new ViewportSize { Width = width, Height = height },
        });
        return await context.NewPageAsync();
    }

    /// <summary>The gallery, once its live demos have their circuit.</summary>
    private async Task<IPage> LiveGalleryAsync()
    {
        var page = await NewPageAsync(1440, 900);
        await page.GotoAsync(new Uri(site.DevUrl, "/dev/gallery").ToString());
        await Assertions.Expect(page.Locator("[data-live=ready]")).ToBeAttachedAsync(new() { Timeout = 15000 });
        return page;
    }

    internal const string OverflowScript = """
        () => {
            const width = document.documentElement.clientWidth;
            if (document.documentElement.scrollWidth <= width) return [];
            return [...document.querySelectorAll('body *')]
                .filter(e => e.getBoundingClientRect().right > width + 0.5)
                .slice(0, 12)
                .map(e => `${e.tagName.toLowerCase()}.${[...e.classList].join('.')} right=` +
                    `${Math.round(e.getBoundingClientRect().right)} (viewport ${width})`);
        }
        """;

    internal static List<string> WatchErrors(IPage page)
    {
        var errors = new List<string>();
        page.Console += (_, message) =>
        {
            if (message.Type == "error")
            {
                errors.Add("console: " + message.Text);
            }
        };
        page.PageError += (_, error) => errors.Add("page: " + error);
        return errors;
    }

    internal static string Describe(AxeResultItem[] violations) => string.Join("\n", violations.Select(v =>
        $"{v.Id} ({v.Impact}): {v.Help}\n    " + string.Join("\n    ", v.Nodes.Take(5).Select(n => n.Html))));
}
