using System.Net;
using System.Text.RegularExpressions;
using Deque.AxeCore.Commons;
using Deque.AxeCore.Playwright;
using Microsoft.Playwright;
using Xunit;

namespace Ssx3Web.E2E;

/// <summary>
/// Round WB3a (WEB.md 3.7, 4 "/admin"): the admin panel against the real hub on its fixture: the root admin's
/// dashboard and menu, maintenance from the dashboard (audited), staff granted and removed (a moderator's panel follows
/// at once), players and strangers kept out, and the circuits' origin guard. In the hub-state collection: maintenance
/// is the hub's shared state.
/// </summary>
[Collection(SiteFixture.HubState)]
public sealed partial class AdminTests(SiteFixture site)
{
    private static string Discord(int account) => (100000000000000000L + account).ToString(
        System.Globalization.CultureInfo.InvariantCulture);

    [Fact]
    public async Task The_root_admin_sees_every_panel_and_the_whole_menu()
    {
        var page = await AdminAsync(SiteFixture.RootAdminDiscordId);

        await Assertions.Expect(page.Locator("[data-test=server]")).ToContainTextAsync("Online");
        foreach (var panel in new[] { "maintenance", "races", "signed-in", "recent-audit" })
        {
            await Assertions.Expect(page.Locator($"[data-test={panel}]")).ToBeVisibleAsync();
        }
        await Assertions.Expect(page.Locator("[data-test=races]")).ToContainTextAsync("No races right now.");
        Assert.Equal(["Dashboard", "Staff", "Audit log"],
            await page.Locator(".admin-nav__link").AllTextContentsAsync());
        await Assertions.Expect(page.Locator(".admin-nav__who")).ToContainTextAsync("· Root admin");
        await Assertions.Expect(page.Locator(".site-nav").GetByRole(AriaRole.Link, new() { Name = "Admin" }))
            .ToBeVisibleAsync();
        await page.Context.CloseAsync();
    }

    [Fact]
    public async Task Maintenance_from_the_dashboard_reaches_the_hub_and_the_audit_log()
    {
        var page = await AdminAsync(SiteFixture.RootAdminDiscordId);
        try
        {
            await page.GetByLabel("Message for players").FillAsync("E2E: back at 20:00");
            await page.GetByRole(AriaRole.Button, new() { Name = "Turn maintenance on" }).ClickAsync();
            await ConfirmAsync(page, "Turn maintenance on?", "e2e: maintenance check");
            await Assertions.Expect(page.Locator(".hub-toast")).ToHaveTextAsync("Maintenance is on");
            await Assertions.Expect(page.Locator("[data-test=server]")).ToContainTextAsync("Maintenance");
            var status = await new HttpClient().GetStringAsync(new Uri(site.ProdUrl, "/status"),
                TestContext.Current.CancellationToken);
            Assert.Contains("E2E: back at 20:00", status, StringComparison.Ordinal);

            await page.GetByRole(AriaRole.Button, new() { Name = "Turn maintenance off" }).ClickAsync();
            await ConfirmAsync(page, "Turn maintenance off?", "e2e: maintenance done");
            await Assertions.Expect(page.Locator(".hub-toast")).ToHaveTextAsync("Maintenance is off");
            await Assertions.Expect(page.Locator("[data-test=server]")).ToContainTextAsync("Online");

            await GotoLiveAsync(page, "/admin/audit");
            var rows = page.Locator(".admin-table tbody tr");
            await Assertions.Expect(rows.Filter(new() { HasText = "maintenance.on" }).First)
                .ToContainTextAsync("e2e: maintenance check");
            await Assertions.Expect(rows.Filter(new() { HasText = "maintenance.on" }).First)
                .ToContainTextAsync("E2E: back at 20:00");
            await Assertions.Expect(rows.Filter(new() { HasText = "maintenance.off" }).First)
                .ToContainTextAsync("Done");
            Assert.Matches(RequestId(), await rows.First.Locator(".admin-rid").TextContentAsync() ?? "");
        }
        finally
        {
            await site.SetMaintenanceAsync(null);
            await page.Context.CloseAsync();
        }
    }

    [Fact]
    public async Task A_moderator_granted_by_the_root_admin_gets_their_panel_and_loses_it_at_once()
    {
        var root = await AdminAsync(SiteFixture.RootAdminDiscordId, "/admin/staff");
        await root.GetByLabel("Rider name or account number").FillAsync("1031");
        await root.GetByRole(AriaRole.Button, new() { Name = "Find" }).ClickAsync();
        await root.GetByRole(AriaRole.Button, new() { NameRegex = ChooseButton() }).ClickAsync();
        await Assertions.Expect(root.Locator("[data-test=staff-editor]")).ToContainTextAsync("Moderator");
        await root.GetByRole(AriaRole.Button, new() { Name = "Save", Exact = true }).ClickAsync();
        await ConfirmAsync(root, null, "e2e: a moderator for the test");
        await Assertions.Expect(root.Locator(".hub-toast")).ToContainTextAsync("permissions are saved");
        await Assertions.Expect(root.Locator("[data-test=staff-list]")).ToContainTextAsync("#1031");

        var moderator = await AdminAsync(Discord(1031));
        // Staff get the admin session: 1 hour idle, not the players' 8.
        var session = (await moderator.Context.CookiesAsync()).Single(c => c.Name == "__Host-ssx3web");
        Assert.InRange(session.Expires - DateTimeOffset.UtcNow.ToUnixTimeSeconds(), 3000, 5400);   // (8 h: 28800)
        await Assertions.Expect(moderator.Locator("[data-test=server]")).ToBeVisibleAsync();
        await Assertions.Expect(moderator.Locator("[data-test=races]")).ToBeVisibleAsync();
        await Assertions.Expect(moderator.Locator("[data-test=signed-in]")).ToBeVisibleAsync();
        await Assertions.Expect(moderator.Locator("[data-test=maintenance]")).ToHaveCountAsync(0);
        await Assertions.Expect(moderator.Locator("[data-test=recent-audit]")).ToHaveCountAsync(0);
        Assert.Equal(["Dashboard"], await moderator.Locator(".admin-nav__link").AllTextContentsAsync());
        await Assertions.Expect(moderator.Locator(".admin-nav__who")).ToContainTextAsync("Moderator");
        await GotoLiveAsync(moderator, "/admin/staff");
        await Assertions.Expect(moderator.GetByRole(AriaRole.Heading, new() { Name = "No access" })).ToBeVisibleAsync();
        await moderator.GotoAsync(new Uri(site.ProdUrl, "/account").ToString());
        await Assertions.Expect(moderator.Locator("dl.site-pairs")).ToContainTextAsync("Moderator");

        await root.GetByRole(AriaRole.Button, new() { NameRegex = ChangeButton() }).First.ClickAsync();
        await root.GetByRole(AriaRole.Button, new() { Name = "Remove from staff" }).ClickAsync();
        await ConfirmAsync(root, null, "e2e: done with the moderator");
        await Assertions.Expect(root.Locator(".hub-toast")).ToContainTextAsync("is no longer staff");

        await GotoLiveAsync(moderator, "/admin");
        await Assertions.Expect(moderator.GetByRole(AriaRole.Heading, new() { Name = "No access" })).ToBeVisibleAsync();
        await Assertions.Expect(moderator.Locator(".site-nav").GetByRole(AriaRole.Link, new() { Name = "Admin" }))
            .ToHaveCountAsync(0);

        await GotoLiveAsync(root, "/admin/audit");
        var rows = root.Locator(".admin-table tbody tr");
        await Assertions.Expect(rows.Filter(new() { HasText = "staff.set" }).First)
            .ToContainTextAsync("moderator: accounts.ban accounts.kick accounts.revoke accounts.view races.view runs.moderate");
        await Assertions.Expect(rows.Filter(new() { HasText = "staff.remove" }).First).ToContainTextAsync("account:1031");
        await root.Context.CloseAsync();
        await moderator.Context.CloseAsync();
    }

    [Fact]
    public async Task Players_and_strangers_get_no_admin_panel()
    {
        var player = await NewPageAsync();
        Assert.Equal("/account", await site.SignInAsync(player, Discord(1011)));
        await Assertions.Expect(player.Locator(".site-nav").GetByRole(AriaRole.Link, new() { Name = "Admin" }))
            .ToHaveCountAsync(0);
        await GotoLiveAsync(player, "/admin");
        await Assertions.Expect(player.GetByRole(AriaRole.Heading, new() { Name = "No access" })).ToBeVisibleAsync();
        await Assertions.Expect(player.Locator(".admin")).ToContainTextAsync("The admin panel is for the alpha's staff.");
        await player.Context.CloseAsync();

        var stranger = await NewPageAsync();
        await stranger.GotoAsync(new Uri(site.ProdUrl, "/admin").ToString());
        Assert.Equal("/signin", new Uri(stranger.Url).AbsolutePath);
        await stranger.Context.CloseAsync();
    }

    [Fact]
    public async Task Circuits_answer_this_site_only_and_signed_in_users_only()
    {
        var page = await NewPageAsync();
        Assert.Equal("/admin", new Uri((await AdminUrlAsync(page))).AbsolutePath);
        var cookie = (await page.Context.CookiesAsync()).Single(c => c.Name == "__Host-ssx3web");
        using var http = new HttpClient(new HttpClientHandler { AllowAutoRedirect = false, UseCookies = false });
        var negotiate = new Uri(site.ProdUrl, "/_blazor/negotiate?negotiateVersion=1");
        var origin = site.ProdUrl.GetLeftPart(UriPartial.Authority);

        async Task<HttpStatusCode> PostAsync(string? from, bool signedIn) =>
            await SendAsync(HttpMethod.Post, negotiate, from, signedIn);

        async Task<HttpStatusCode> SendAsync(HttpMethod method, Uri uri, string? from, bool signedIn)
        {
            using var request = new HttpRequestMessage(method, uri);
            if (method == HttpMethod.Post)
            {
                request.Content = new StringContent("");
            }
            if (from is not null)
            {
                request.Headers.Add("Origin", from);
            }
            if (signedIn)
            {
                request.Headers.Add("Cookie", $"{cookie.Name}={cookie.Value}");
            }
            using var response = await http.SendAsync(request, TestContext.Current.CancellationToken);
            return response.StatusCode;
        }

        Assert.Equal(HttpStatusCode.Forbidden, await PostAsync("https://evil.example", signedIn: true));
        Assert.Equal(HttpStatusCode.Unauthorized, await PostAsync(origin, signedIn: false));
        Assert.Equal(HttpStatusCode.OK, await PostAsync(origin, signedIn: true));
        // The WebSocket's upgrade is a GET: the same origin rule.
        var initializers = new Uri(site.ProdUrl, "/_blazor/initializers");
        Assert.Equal(HttpStatusCode.Forbidden,
            await SendAsync(HttpMethod.Get, initializers, "https://evil.example", signedIn: true));
        Assert.Equal(HttpStatusCode.OK, await SendAsync(HttpMethod.Get, initializers, origin, signedIn: true));
        await page.Context.CloseAsync();
    }

    [Theory]
    [InlineData("/admin", 1440, 900)]
    [InlineData("/admin", 390, 844)]
    [InlineData("/admin/staff", 1440, 900)]
    [InlineData("/admin/staff", 390, 844)]
    [InlineData("/admin/audit", 1440, 900)]
    [InlineData("/admin/audit", 390, 844)]
    public async Task Admin_pages_pass_axe(string path, int width, int height)
    {
        var page = await AdminAsync(SiteFixture.RootAdminDiscordId, path, width, height);
        var errors = SiteTests.WatchErrors(page);
        await page.EvaluateAsync("document.fonts.ready");

        var result = await page.RunAxe(new AxeRunOptions { RunOnly = RunOnlyOptions.Tags(SiteTests.AxeTags) });

        Assert.True(result.Violations.Length == 0, SiteTests.Describe(result.Violations));
        Assert.True(errors.Count == 0, string.Join("\n", errors));
        var wide = await page.EvaluateAsync<string[]>(SiteTests.OverflowScript);
        Assert.True(wide.Length == 0, "Wider than the viewport:\n" + string.Join("\n", wide));
        Directory.CreateDirectory(site.SnapshotDir);
        await page.ScreenshotAsync(new PageScreenshotOptions
        {
            Path = Path.Combine(site.SnapshotDir, $"admin{path.Replace("/admin", "", StringComparison.Ordinal)
                .Replace('/', '-')}-{width}-hub.png"),
            FullPage = true,
            Animations = ScreenshotAnimations.Disabled,
        });
        await page.Context.CloseAsync();
    }

    /// <summary>Signs <paramref name="discordId"/> in and opens <paramref name="path"/> once its circuit is live.</summary>
    private async Task<IPage> AdminAsync(string discordId, string path = "/admin", int width = 1440, int height = 900)
    {
        var page = await NewPageAsync(width, height);
        Assert.Equal("/account", await site.SignInAsync(page, discordId));
        await GotoLiveAsync(page, path);
        return page;
    }

    private async Task<string> AdminUrlAsync(IPage page)
    {
        Assert.Equal("/account", await site.SignInAsync(page, SiteFixture.RootAdminDiscordId));
        await GotoLiveAsync(page, "/admin");
        return page.Url;
    }

    private async Task GotoLiveAsync(IPage page, string path)
    {
        await page.GotoAsync(new Uri(site.ProdUrl, path).ToString());
        await page.Locator(".admin[data-live=ready]").WaitForAsync();
    }

    /// <summary>Fills the reason in the open confirm dialog (titled <paramref name="title"/> when given) and
    /// confirms.</summary>
    private static async Task ConfirmAsync(IPage page, string? title, string reason)
    {
        var dialog = title is null ? page.GetByRole(AriaRole.Dialog)
            : page.GetByRole(AriaRole.Dialog, new() { Name = title });
        await Assertions.Expect(dialog).ToBeVisibleAsync();
        await dialog.GetByLabel("Reason").FillAsync(reason);
        await dialog.Locator("[data-test=confirm]").ClickAsync();
        await Assertions.Expect(dialog).ToBeHiddenAsync();
    }

    private async Task<IPage> NewPageAsync(int width = 1440, int height = 900)
    {
        var context = await site.Browser.NewContextAsync(new BrowserNewContextOptions
        {
            ViewportSize = new ViewportSize { Width = width, Height = height },
        });
        return await context.NewPageAsync();
    }

    [GeneratedRegex("^web-[0-9a-f]{32}$")]
    private static partial Regex RequestId();

    [GeneratedRegex("^Choose ")]
    private static partial Regex ChooseButton();

    [GeneratedRegex("^Change .*permissions$")]
    private static partial Regex ChangeButton();
}
