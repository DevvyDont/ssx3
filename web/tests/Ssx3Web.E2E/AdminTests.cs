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
        await Assertions.Expect(page.Locator("[data-test=races]")).ToContainTextAsync("No events right now.");
        Assert.Equal(["Dashboard", "Accounts", "Deletions", "Invites", "Events", "Boards", "Crash reports", "News", "Staff", "Audit log"],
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
        Assert.Equal(["Dashboard", "Accounts", "Events", "Boards"],
            await moderator.Locator(".admin-nav__link").AllTextContentsAsync());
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
    public async Task The_root_admin_without_discord_two_factor_gets_no_panel_until_they_sign_in_with_it()
    {
        // Round WB9 (Q-WEB15): Discord said mfa_enabled false at this sign-in.
        var page = await AdminAsync(SiteFixture.RootAdminDiscordId + FakeDiscord.NoTwoFactor);
        await Assertions.Expect(page.GetByRole(AriaRole.Heading, new() { Name = "Two-factor needed" })).ToBeVisibleAsync();
        await Assertions.Expect(page.Locator("[data-test=needs-2fa]")).ToContainTextAsync("Enable Authenticator App");
        await Assertions.Expect(page.Locator(".admin-nav")).ToHaveCountAsync(0);
        await page.GotoAsync(new Uri(site.ProdUrl, "/account").ToString());
        await Assertions.Expect(page.Locator(".site-pairs")).ToContainTextAsync("the admin panel needs two-factor");
        await page.Context.CloseAsync();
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
    [InlineData("/admin/accounts", 1440, 900)]
    [InlineData("/admin/accounts", 390, 844)]
    [InlineData("/admin/accounts/1001", 1440, 900)]
    [InlineData("/admin/accounts/1001", 390, 844)]
    [InlineData("/admin/invites", 1440, 900)]
    [InlineData("/admin/invites", 390, 844)]
    [InlineData("/admin/events", 1440, 900)]
    [InlineData("/admin/events", 390, 844)]
    [InlineData("/admin/crashes", 1440, 900)]
    [InlineData("/admin/crashes", 390, 844)]
    public async Task Admin_pages_pass_axe(string path, int width, int height)
    {
        var page = await AdminAsync(SiteFixture.RootAdminDiscordId, path, width, height);
        var errors = SiteTests.WatchErrors(page);
        await CheckPageAsync(page, path.Replace("/admin", "", StringComparison.Ordinal).Replace('/', '-'), width);
        Assert.True(errors.Count == 0, string.Join("\n", errors));
        await page.Context.CloseAsync();
    }

    /// <summary>axe, no part wider than the viewport, and a screenshot named <paramref name="shot"/>.</summary>
    private async Task CheckPageAsync(IPage page, string shot, int width)
    {
        await page.EvaluateAsync("document.fonts.ready");
        var result = await page.RunAxe(new AxeRunOptions { RunOnly = RunOnlyOptions.Tags(SiteTests.AxeTags) });
        Assert.True(result.Violations.Length == 0, SiteTests.Describe(result.Violations));
        var wide = await page.EvaluateAsync<string[]>(SiteTests.OverflowScript);
        Assert.True(wide.Length == 0, "Wider than the viewport:\n" + string.Join("\n", wide));
        Directory.CreateDirectory(site.SnapshotDir);
        await page.ScreenshotAsync(new PageScreenshotOptions
        {
            Path = Path.Combine(site.SnapshotDir, $"admin{shot}-{width}-hub.png"),
            FullPage = true,
            Animations = ScreenshotAnimations.Disabled,
        });
    }

    // Round WB3c: races and crash reports, from the hub's fixture (no race runs in it, so ending one is bUnit's).

    [Theory]
    [InlineData(1440, 900)]
    [InlineData(390, 844)]
    public async Task Races_filter_by_event_and_a_match_shows_its_heats(int width, int height)
    {
        var page = await AdminAsync(SiteFixture.RootAdminDiscordId, "/admin/events", width, height);
        await Assertions.Expect(page.Locator("[data-test=live]")).ToContainTextAsync("No events right now.");
        var rows = page.Locator("[data-test=recorded] tbody tr");
        await Assertions.Expect(rows.First).ToBeVisibleAsync();

        // Round WE: exact, as the panels ("Events under way", "Recorded events") carry the word too.
        await page.GetByLabel("Event", new() { Exact = true }).SelectOptionAsync("bigair");
        await page.GetByRole(AriaRole.Button, new() { Name = "Show" }).ClickAsync();
        await Assertions.Expect(rows.First).ToContainTextAsync("Big Air · Jam · 2 heats");
        Assert.All(await rows.AllTextContentsAsync(), r => Assert.Contains("Big Air", r, StringComparison.Ordinal));

        await rows.First.GetByRole(AriaRole.Link).ClickAsync();
        await Assertions.Expect(page.Locator("[data-test=riders]")).ToContainTextAsync("Heat 2:");
        await Assertions.Expect(page.Locator("[data-test=race]")).ToContainTextAsync("Finished");
        await CheckPageAsync(page, "-race", width);
        await page.Context.CloseAsync();
    }

    [Fact]
    public async Task An_accounts_races_link_filters_the_races_to_it()
    {
        var page = await AdminAsync(SiteFixture.RootAdminDiscordId, "/admin/accounts/1001");
        await page.GetByRole(AriaRole.Link, new() { Name = "Their events" }).ClickAsync();
        await Assertions.Expect(page.GetByLabel("Rider (account number)")).ToHaveValueAsync("1001");
        var rows = page.Locator("[data-test=recorded] tbody tr");
        await Assertions.Expect(rows.First).ToBeVisibleAsync();
        Assert.All(await rows.AllTextContentsAsync(), r => Assert.Contains("Zephyr", r, StringComparison.Ordinal));
        await page.Context.CloseAsync();
    }

    [Fact]
    public async Task A_crash_report_opens_with_its_text_and_its_rider()
    {
        var page = await AdminAsync(SiteFixture.RootAdminDiscordId, "/admin/crashes");
        var row = page.Locator("[data-test=crashes] tbody tr", new() { HasText = "Zephyr" });
        await Assertions.Expect(row).ToContainTextAsync("crash");
        await row.GetByRole(AriaRole.Link).ClickAsync();
        await Assertions.Expect(page.Locator("pre.admin-pre"))
            .ToContainTextAsync("A made-up crash text for the website's tests.");
        await Assertions.Expect(page.Locator("[data-test=crash]").GetByRole(AriaRole.Link, new() { Name = "Zephyr" }))
            .ToHaveAttributeAsync("href", "admin/accounts/1001");
        await CheckPageAsync(page, "-crash", 1440);
        await page.Context.CloseAsync();
    }

    // Round WB5c: the boards' moderation, on the fixture's run of Slope50 (1057), restored before the test ends.

    [Fact]
    public async Task A_run_comes_off_the_boards_and_back_with_reasons_in_the_log()
    {
        var page = await AdminAsync(SiteFixture.RootAdminDiscordId, "/admin/boards?account=1057");
        var run = page.Locator("[data-test=runs] tbody tr");
        await Assertions.Expect(run).ToHaveCountAsync(1);
        await Assertions.Expect(run).ToContainTextAsync("Snow Jam - Race");
        await Assertions.Expect(run).ToContainTextAsync("On the board: #");
        await CheckPageAsync(page, "-boards", 1440);

        var viewer = await NewPageAsync();
        Assert.Equal("/account", await site.SignInAsync(viewer, Discord(1052)));
        await viewer.GotoAsync(new Uri(site.ProdUrl, "/riders/Slope50").ToString());
        await Assertions.Expect(viewer.Locator("[data-test=bests] .hub-row")).ToHaveCountAsync(1);

        await run.Locator(".hub-btn").ClickAsync();
        await ConfirmAsync(page, null, "e2e: moderation check");
        await Assertions.Expect(page.Locator(".hub-toast")).ToHaveTextAsync(RunToast());
        await Assertions.Expect(run).ToHaveClassAsync(new System.Text.RegularExpressions.Regex("admin-row--removed"));
        await Assertions.Expect(run).ToContainTextAsync("e2e: moderation check");
        await Assertions.Expect(page.Locator("[data-test=modlog] tbody tr").First).ToContainTextAsync("e2e: moderation check");
        await viewer.ReloadAsync();
        await Assertions.Expect(viewer.Locator("[data-test=bests]")).ToContainTextAsync("No runs on the boards yet.");

        await run.Locator(".hub-btn").ClickAsync();
        await ConfirmAsync(page, null, "e2e: restored after the check");
        await Assertions.Expect(page.Locator(".hub-toast")).ToHaveTextAsync(
            new System.Text.RegularExpressions.Regex(@"^Run \d+ restored$"));
        await Assertions.Expect(page.Locator("[data-test=modlog] tbody tr").First).ToContainTextAsync("Restored run");
        await viewer.ReloadAsync();
        await Assertions.Expect(viewer.Locator("[data-test=bests] .hub-row")).ToHaveCountAsync(1);
        await viewer.Context.CloseAsync();
        await page.Context.CloseAsync();
    }

    [System.Text.RegularExpressions.GeneratedRegex(@"^Run \d+ removed$")]
    private static partial System.Text.RegularExpressions.Regex RunToast();

    // Round WB3b: accounts and invites. Fixture accounts 1050-1061 (Slope43-Slope54) are this class's alone.

    [Fact]
    public async Task An_account_is_kicked_banned_renamed_and_signed_out_from_its_page_and_audited()
    {
        var page = await AdminAsync(SiteFixture.RootAdminDiscordId, "/admin/accounts");
        await page.GetByLabel("Rider name, Discord name or number").FillAsync("Slope48");
        await page.GetByRole(AriaRole.Button, new() { Name = "Search" }).ClickAsync();
        await page.Locator("[data-test=accounts] tbody").GetByRole(AriaRole.Link, new() { Name = "Slope48" })
            .ClickAsync();
        var account = page.Locator("[data-test=account]");
        await Assertions.Expect(account).ToContainTextAsync("1055");
        await Assertions.Expect(account).ToContainTextAsync("fixture_1055");

        // One device first: a kick (and a ban) ends every sign-in.
        await page.Locator("[data-test=devices]").GetByRole(AriaRole.Button, new() { Name = "Sign out" }).ClickAsync();
        await ConfirmAsync(page, "Sign this device out?", "e2e: device check");
        await Assertions.Expect(page.Locator(".hub-toast")).ToHaveTextAsync("Device signed out");
        await Assertions.Expect(page.Locator("[data-test=devices]")).ToContainTextAsync("No device is signed in.");

        await Act(page, "Kick", "Kick Slope48?", "e2e: kick check", "Not signed in anywhere: nothing to kick");
        await Act(page, "Ban", "Ban Slope48?", "e2e: ban check", "Banned");
        await Assertions.Expect(account.Locator(".hub-chip", new() { HasText = "Banned" })).ToBeVisibleAsync();
        await Assertions.Expect(account.Locator(".admin-quote")).ToHaveTextAsync("Ban: e2e: ban check");
        await Act(page, "Unban", "Unban Slope48?", "e2e: unban check", "Unbanned");
        await Assertions.Expect(account.Locator(".hub-chip", new() { HasText = "Banned" })).ToHaveCountAsync(0);

        await page.GetByLabel("New rider name").FillAsync("E2E_Ren48");
        await Act(page, "Rename", "Rename Slope48?", "e2e: rename check", "Renamed to E2E_Ren48");
        await Assertions.Expect(page.GetByRole(AriaRole.Heading, new() { Name = "E2E_Ren48" })).ToBeVisibleAsync();
        await page.GetByLabel("New rider name").FillAsync("Slope48");
        await Act(page, "Rename", "Rename E2E_Ren48?", "e2e: rename back", "Renamed to Slope48");

        var history = page.Locator("[data-test=history]");
        foreach (var action in new[] { "accounts.kick", "accounts.ban", "accounts.unban", "accounts.rename",
                     "accounts.device" })
        {
            await Assertions.Expect(history).ToContainTextAsync(action);
        }
        await Assertions.Expect(history).ToContainTextAsync("Slope48 -> E2E_Ren48");
        await page.Context.CloseAsync();
    }

    [Fact]
    public async Task An_account_is_deleted_only_once_its_name_is_typed()
    {
        var page = await AdminAsync(SiteFixture.RootAdminDiscordId, "/admin/accounts/1060");
        await Assertions.Expect(page.Locator("[data-test=account]")).ToContainTextAsync("Slope53");
        await page.GetByRole(AriaRole.Button, new() { Name = "Delete account" }).ClickAsync();
        var dialog = page.GetByRole(AriaRole.Dialog, new() { Name = "Delete Slope53?" });
        await dialog.GetByLabel("Reason").FillAsync("e2e: delete check");
        var confirm = dialog.Locator("[data-test=confirm]");
        await Assertions.Expect(confirm).ToBeDisabledAsync();
        await dialog.GetByLabel("Type Slope53 to confirm").FillAsync("slope53");
        await Assertions.Expect(confirm).ToBeDisabledAsync();
        await dialog.GetByLabel("Type Slope53 to confirm").FillAsync("Slope53");
        await confirm.ClickAsync();
        await Assertions.Expect(page.Locator("[data-test=deleted]")).ToContainTextAsync("Deleted rider");

        await GotoLiveAsync(page, "/admin/accounts/1060");
        await Assertions.Expect(page.Locator(".site-error")).ToHaveTextAsync("There's no account with that number.");
        await GotoLiveAsync(page, "/admin/audit?target=account:1060");
        await Assertions.Expect(page.Locator(".admin-table tbody tr").First).ToContainTextAsync("accounts.delete");
        await page.Context.CloseAsync();
    }

    [Fact]
    public async Task A_riders_deletion_request_is_carried_out_from_the_admin_panel()
    {
        // Round WB7a: Slope52 (1059) asks on /account, withdraws, asks again; the root admin finds the request, deletes
        // the account from its page, and the request is done.
        var rider = await NewPageAsync(1440, 900);
        Assert.Equal("/account", await site.SignInAsync(rider, Discord(1059)));
        var panel = rider.Locator("[data-test=delete]");
        await panel.GetByLabel("Type Slope52 to confirm").FillAsync("nope");
        await panel.GetByRole(AriaRole.Button, new() { Name = "Ask to delete my account" }).ClickAsync();
        await Assertions.Expect(panel.Locator(".site-error")).ToHaveTextAsync("Type Slope52 exactly to ask for the deletion.");
        await panel.GetByLabel("Type Slope52 to confirm").FillAsync("Slope52");
        await panel.GetByRole(AriaRole.Button, new() { Name = "Ask to delete my account" }).ClickAsync();
        await Assertions.Expect(rider.Locator(".site-notice--good")).ToContainTextAsync("Your request to delete your account is in.");
        await panel.GetByRole(AriaRole.Button, new() { Name = "Withdraw the request" }).ClickAsync();
        await Assertions.Expect(rider.Locator(".site-notice--good")).ToHaveTextAsync("Your request is withdrawn: your account stays.");
        await panel.GetByLabel("Type Slope52 to confirm").FillAsync("slope52");          // either case
        await panel.GetByRole(AriaRole.Button, new() { Name = "Ask to delete my account" }).ClickAsync();
        await Assertions.Expect(panel.GetByRole(AriaRole.Button, new() { Name = "Withdraw the request" })).ToBeVisibleAsync();
        await rider.Context.CloseAsync();

        var page = await AdminAsync(SiteFixture.RootAdminDiscordId, "/admin/deletions");
        var row = page.Locator("[data-test=deletion-row]", new() { HasText = "#1059" });
        await Assertions.Expect(row).ToContainTextAsync("Slope52");
        await Assertions.Expect(row).ToContainTextAsync("Still there");
        await GotoLiveAsync(page, "/admin/accounts/1059");
        await Assertions.Expect(page.Locator("[data-test=deletion-request]")).ToContainTextAsync("The rider asked to delete this account");
        await page.GetByRole(AriaRole.Button, new() { Name = "Delete account" }).ClickAsync();
        var dialog = page.GetByRole(AriaRole.Dialog, new() { Name = "Delete Slope52?" });
        await dialog.GetByLabel("Reason").FillAsync("e2e: the rider asked");
        await dialog.GetByLabel("Type Slope52 to confirm").FillAsync("Slope52");
        await dialog.Locator("[data-test=confirm]").ClickAsync();
        await Assertions.Expect(page.Locator("[data-test=deleted]")).ToContainTextAsync("Deleted rider");

        await GotoLiveAsync(page, "/admin/deletions");
        await Assertions.Expect(page.Locator("[data-test=deletion-row]", new() { HasText = "#1059" })).ToHaveCountAsync(0);
        var handled = page.Locator("[data-test=deletions-handled] tbody tr", new() { HasText = "#1059" });
        await Assertions.Expect(handled.First).ToContainTextAsync("Deleted");
        await Assertions.Expect(handled.First).Not.ToContainTextAsync("Slope52");       // the name is gone
        await Assertions.Expect(handled.Nth(1)).ToContainTextAsync("Withdrawn by the rider");
        await page.Context.CloseAsync();
    }

    [Fact]
    public async Task An_invite_code_is_shown_once_copied_and_withdrawn_and_the_audit_log_keeps_its_note_only()
    {
        var page = await AdminAsync(SiteFixture.RootAdminDiscordId, "/admin/invites");
        await page.Context.GrantPermissionsAsync(["clipboard-read", "clipboard-write"]);
        await page.GetByLabel("Who it's for").FillAsync("e2e friend");
        await page.GetByRole(AriaRole.Button, new() { Name = "Make", Exact = true }).ClickAsync();
        await ConfirmAsync(page, "Make an invite?", "e2e: invite check");

        var made = page.Locator("[data-test=new-code]");
        await Assertions.Expect(made).ToContainTextAsync("won't be shown again");
        var code = (await made.Locator(".hub-visually-hidden").TextContentAsync() ?? "").Trim();
        Assert.Matches(InviteCode(), code);
        await made.GetByRole(AriaRole.Button, new() { Name = "Copy" }).ClickAsync();
        await Assertions.Expect(page.Locator(".hub-toast")).ToHaveTextAsync("Code copied");
        Assert.Equal(code, await page.EvaluateAsync<string>("navigator.clipboard.readText()"));
        await made.GetByRole(AriaRole.Button, new() { Name = "Done" }).ClickAsync();
        await Assertions.Expect(page.Locator(".hub-code")).ToHaveCountAsync(0);

        var row = page.Locator("[data-test=unused] tbody tr", new() { HasText = "e2e friend" });
        await Assertions.Expect(row).ToBeVisibleAsync();
        await Assertions.Expect(page.Locator("[data-test=used] tbody tr")).ToHaveCountAsync(20);
        await page.GetByRole(AriaRole.Button, new() { NameRegex = ShowAllButton() }).ClickAsync();
        await Assertions.Expect(page.Locator("[data-test=used] tbody tr")).Not.ToHaveCountAsync(20);
        await row.GetByRole(AriaRole.Button, new() { Name = "Withdraw" }).ClickAsync();
        await ConfirmAsync(page, "Withdraw these invites?", "e2e: withdraw check");
        await Assertions.Expect(page.Locator(".hub-toast")).ToHaveTextAsync("1 invite withdrawn");
        await Assertions.Expect(row).ToHaveCountAsync(0);

        await GotoLiveAsync(page, "/admin/audit?target=invites:e2e friend");
        var rows = page.Locator(".admin-table tbody tr");
        await Assertions.Expect(rows.Filter(new() { HasText = "invites.make" })).ToHaveCountAsync(1);
        await Assertions.Expect(rows.Filter(new() { HasText = "invites.withdraw" })).ToHaveCountAsync(1);
        Assert.DoesNotContain(code, await page.ContentAsync(), StringComparison.Ordinal);
        await page.Context.CloseAsync();
    }

    [Fact]
    public async Task A_Discord_id_with_no_account_is_banned_and_unbanned()
    {
        var page = await AdminAsync(SiteFixture.RootAdminDiscordId, "/admin/accounts");
        var panel = page.Locator("[data-test=discord-ban]");
        await panel.GetByLabel("Discord id").FillAsync("100000000000008888");
        await panel.GetByRole(AriaRole.Button, new() { Name = "Ban", Exact = true }).ClickAsync();
        await ConfirmAsync(page, "Ban this Discord id?", "e2e: discord ban check");
        await Assertions.Expect(page.Locator(".hub-toast")).ToHaveTextAsync("Discord id banned");
        await panel.GetByLabel("Discord id").FillAsync("100000000000008888");
        await panel.GetByRole(AriaRole.Button, new() { Name = "Unban" }).ClickAsync();
        await ConfirmAsync(page, "Unban this Discord id?", "e2e: discord unban check");
        await Assertions.Expect(page.Locator(".hub-toast")).ToHaveTextAsync("Discord id unbanned");
        await page.Context.CloseAsync();
    }

    [Fact]
    public async Task A_moderator_cannot_act_on_the_root_admins_account()
    {
        var root = await AdminAsync(SiteFixture.RootAdminDiscordId, "/admin/staff");
        await root.GetByLabel("Rider name or account number").FillAsync("1051");
        await root.GetByRole(AriaRole.Button, new() { Name = "Find" }).ClickAsync();
        await root.GetByRole(AriaRole.Button, new() { NameRegex = ChooseButton() }).ClickAsync();
        await root.GetByRole(AriaRole.Button, new() { Name = "Save", Exact = true }).ClickAsync();
        await ConfirmAsync(root, null, "e2e: a moderator for the guard");
        await Assertions.Expect(root.Locator(".hub-toast")).ToContainTextAsync("permissions are saved");
        try
        {
            var moderator = await AdminAsync(Discord(1051), "/admin/accounts/1002");
            await Assertions.Expect(moderator.Locator("[data-test=account]")).ToContainTextAsync("Kestrel");
            await Assertions.Expect(moderator.Locator("[data-test=account]")).Not.ToContainTextAsync("Discord");
            await moderator.GetByRole(AriaRole.Button, new() { Name = "Ban", Exact = true }).ClickAsync();
            var dialog = moderator.GetByRole(AriaRole.Dialog, new() { Name = "Ban Kestrel?" });
            await dialog.GetByLabel("Reason").FillAsync("e2e: should be refused");
            await dialog.Locator("[data-test=confirm]").ClickAsync();
            await Assertions.Expect(dialog.Locator(".site-error"))
                .ToHaveTextAsync("Only the root admin can do that to the root admin's account.");

            // Round WB5c: nor on the root admin's runs.
            await GotoLiveAsync(moderator, "/admin/boards?account=1002");
            await moderator.Locator("[data-test=runs] tbody tr").First.Locator(".hub-btn").ClickAsync();
            var remove = moderator.GetByRole(AriaRole.Dialog);
            await remove.GetByLabel("Reason").FillAsync("e2e: should be refused");
            await remove.Locator("[data-test=confirm]").ClickAsync();
            await Assertions.Expect(remove.Locator(".site-error"))
                .ToHaveTextAsync("Only the root admin can do that to the root admin's account.");
            await moderator.Context.CloseAsync();
        }
        finally
        {
            await root.GetByRole(AriaRole.Button, new() { NameRegex = ChangeButton() }).First.ClickAsync();
            await root.GetByRole(AriaRole.Button, new() { Name = "Remove from staff" }).ClickAsync();
            await ConfirmAsync(root, null, "e2e: done with the guard moderator");
        }
        await GotoLiveAsync(root, "/admin/audit?target=account:1002");
        await Assertions.Expect(root.Locator(".admin-table tbody tr").First)
            .ToContainTextAsync("Refused: the root admin's account");
        await root.Context.CloseAsync();
    }

    /// <summary>Clicks <paramref name="button"/> on an account page, confirms the dialog titled
    /// <paramref name="title"/> with <paramref name="reason"/>, and waits for the toast <paramref name="toast"/>.
    /// </summary>
    private static async Task Act(IPage page, string button, string title, string reason, string toast)
    {
        await page.GetByRole(AriaRole.Button, new() { Name = button, Exact = true }).ClickAsync();
        await ConfirmAsync(page, title, reason);
        await Assertions.Expect(page.Locator(".hub-toast")).ToHaveTextAsync(toast);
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

    [GeneratedRegex("^[A-HJKMNP-Z2-9]{5}-[A-HJKMNP-Z2-9]{5}$")]
    private static partial Regex InviteCode();

    [GeneratedRegex("^Show all [0-9]+$")]
    private static partial Regex ShowAllButton();

    [GeneratedRegex("^Choose ")]
    private static partial Regex ChooseButton();

    [GeneratedRegex("^Change .*permissions$")]
    private static partial Regex ChangeButton();
}
