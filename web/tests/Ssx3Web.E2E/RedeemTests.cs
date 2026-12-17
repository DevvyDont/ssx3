using System.Net;
using Deque.AxeCore.Commons;
using Deque.AxeCore.Playwright;
using Microsoft.Playwright;
using Xunit;

namespace Ssx3Web.E2E;

/// <summary>
/// Round WR (WEB.md 6.14): a new tester makes their account on the website. An invite link's code leaves the address
/// at once and fills the form after Discord's sign-in; a taken name and a wrong code are refused with nothing spent;
/// the code typed in lower case without its dash makes the account, signs it in and lands on /get with the download.
/// Neither log has the code. Signed out, /get offers the sign-in and the redeem page. Each run at desktop and phone
/// width, through axe, with the gallery's snapshots. New Discord ids (2000000000000002xx), new invites, new names.
/// </summary>
[Collection(SiteFixture.HubState)]
public sealed class RedeemTests(SiteFixture site)
{
    private static CancellationToken Cancel => TestContext.Current.CancellationToken;

    [Theory]
    [InlineData(1440, 900)]
    [InlineData(390, 844)]
    public async Task An_invite_link_makes_the_account_and_lands_on_get(int width, int height)
    {
        var code = await site.MakeInviteAsync($"e2e redeem {width}");
        var page = await NewPageAsync(width, height);
        var errors = SiteTests.WatchErrors(page);

        // The link: its code into the encrypted cookie, out of the address, before anything is shown.
        await page.GotoAsync(new Uri(site.ProdUrl, "/redeem?code=" + code.ToLowerInvariant()).ToString());
        Assert.Equal(new Uri(site.ProdUrl, "/redeem").ToString(), page.Url);
        await Assertions.Expect(page.Locator("[data-test=saved]")).ToBeVisibleAsync();
        Assert.Contains(await page.Context.CookiesAsync(), c => c.Name == "__Host-ssx3web-invite" && c.HttpOnly);
        await CheckAsync(page, width, "start");

        // Discord's sign-in, from the redeem page, comes back to it with the code filled in.
        await page.Context.AddCookiesAsync(
        [
            new Microsoft.Playwright.Cookie
            {
                Name = FakeDiscord.UserCookie, Value = $"2000000000000002{width % 100:D2}", Domain = "127.0.0.1",
                Path = "/oauth2",
            },
        ]);
        await page.GetByRole(AriaRole.Link, new() { Name = "Sign in with Discord" }).ClickAsync();
        await page.WaitForURLAsync(u => new Uri(u).AbsolutePath == "/redeem",
            new() { WaitUntil = WaitUntilState.Commit });
        await page.Locator("footer.site-footer").WaitForAsync();
        await Assertions.Expect(page.GetByLabel("Invite code")).ToHaveValueAsync(code);
        await Assertions.Expect(page.Locator("[data-test=redeem]")).ToContainTextAsync("Fixture");
        await CheckAsync(page, width, "form");

        // A taken name: refused before the code is tried, with free names.
        await page.GetByLabel("Rider name").FillAsync("Zephyr");
        await page.GetByRole(AriaRole.Button, new() { Name = "Create account" }).ClickAsync();
        await Assertions.Expect(page.Locator("#redeem-name-error")).ToContainTextAsync("taken");
        await Assertions.Expect(page.Locator("[data-test=suggestions]")).ToContainTextAsync("Free names:");
        await CheckAsync(page, width, "name-error");

        // "Check name" says a free one is free; a made-up code is refused.
        var name = $"Newbie{width}";
        await page.GetByLabel("Rider name").FillAsync(name);
        await page.GetByRole(AriaRole.Button, new() { Name = "Check name" }).ClickAsync();
        await Assertions.Expect(page.Locator("[data-test=name-free]")).ToHaveTextAsync($"{name} is free.");
        await page.GetByLabel("Invite code").FillAsync("AAAAA-BBBBB");
        await page.GetByRole(AriaRole.Button, new() { Name = "Create account" }).ClickAsync();
        await Assertions.Expect(page.Locator("#redeem-code-error")).ToHaveTextAsync("That invite code isn't valid.");
        await Assertions.Expect(page.GetByLabel("Rider name")).ToHaveValueAsync(name);
        await CheckAsync(page, width, "code-error");

        // The code as typed by hand: the account made, signed in, on /get with the download.
        var typed = code.Replace("-", "", StringComparison.Ordinal).ToLowerInvariant();
        await page.GetByLabel("Invite code").FillAsync(typed);
        await page.GetByRole(AriaRole.Button, new() { Name = "Create account" }).ClickAsync();
        await page.WaitForURLAsync(u => new Uri(u).PathAndQuery == "/get?welcome=1",
            new() { WaitUntil = WaitUntilState.Commit });
        await Assertions.Expect(page.Locator("[data-test=welcome]")).ToContainTextAsync($"Welcome, {name}");
        await Assertions.Expect(page.Locator("[data-test=download]")).ToBeVisibleAsync();
        await CheckAsync(page, width, "done");
        var cookies = await page.Context.CookiesAsync();
        Assert.Contains(cookies, c => c.Name == "__Host-ssx3web");
        Assert.DoesNotContain(cookies, c => c.Name is "__Host-ssx3web-redeem" or "__Host-ssx3web-invite");
        await page.GotoAsync(new Uri(site.ProdUrl, "/account").ToString());
        await Assertions.Expect(page.Locator("dd").First).ToHaveTextAsync(name);

        // The invite is spent; neither log has its code.
        var logs = site.Logs();
        Assert.DoesNotContain(code, logs, StringComparison.OrdinalIgnoreCase);
        Assert.DoesNotContain(typed, logs, StringComparison.OrdinalIgnoreCase);
        Assert.True(errors.Count == 0, string.Join("\n", errors));
        await page.Context.CloseAsync();
    }

    [Theory]
    [InlineData(1440, 900)]
    [InlineData(390, 844)]
    public async Task Get_signed_out_offers_the_sign_in_and_the_redeem_page(int width, int height)
    {
        var page = await NewPageAsync(width, height);
        var errors = SiteTests.WatchErrors(page);
        var answer = await page.GotoAsync(new Uri(site.ProdUrl, "/get").ToString());
        Assert.Equal((int)HttpStatusCode.OK, answer!.Status);
        await Assertions.Expect(page.Locator("[data-test=needs]")).ToBeVisibleAsync();
        await Assertions.Expect(page.Locator("[data-test=download]")).ToHaveCountAsync(0);
        await CheckAsync(page, width, "signed-out", "get");

        await page.GetByRole(AriaRole.Link, new() { Name = "Have an invite? Sign in to redeem it" }).ClickAsync();
        await page.WaitForURLAsync(u => new Uri(u).AbsolutePath == "/redeem");
        await Assertions.Expect(page.Locator("[data-test=start]")).ToContainTextAsync("Sign in with Discord");
        Assert.Empty(await page.Context.CookiesAsync());                 // reading signed out: no cookies
        Assert.True(errors.Count == 0, string.Join("\n", errors));
        await page.Context.CloseAsync();
    }

    /// <summary>axe, nothing wider than the viewport, and the gallery's snapshot <c>PREFIX-WIDTH-STATE.png</c>.
    /// </summary>
    private async Task CheckAsync(IPage page, int width, string state, string prefix = "redeem")
    {
        await page.EvaluateAsync("document.fonts.ready");
        var result = await page.RunAxe(new AxeRunOptions { RunOnly = RunOnlyOptions.Tags(SiteTests.AxeTags) });
        Assert.True(result.Violations.Length == 0, $"{state}: " + SiteTests.Describe(result.Violations));
        var wide = await page.EvaluateAsync<string[]>(SiteTests.OverflowScript);
        Assert.True(wide.Length == 0, $"{state}: wider than the viewport:\n" + string.Join("\n", wide));
        Directory.CreateDirectory(site.SnapshotDir);
        await page.ScreenshotAsync(new PageScreenshotOptions
        {
            Path = Path.Combine(site.SnapshotDir, $"{prefix}-{width}-{state}.png"),
            FullPage = true,
            Animations = ScreenshotAnimations.Disabled,
        });
    }

    private async Task<IPage> NewPageAsync(int width, int height)
    {
        var context = await site.Browser.NewContextAsync(new BrowserNewContextOptions
        {
            ViewportSize = new ViewportSize { Width = width, Height = height },
        });
        return await context.NewPageAsync();
    }
}
