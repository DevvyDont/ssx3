using System.Net;
using Bunit;
using Microsoft.AspNetCore.Components;
using Microsoft.Extensions.DependencyInjection;
using Ssx3Web.Account;
using Ssx3Web.Admin;
using Ssx3Web.Components.Pages.Account;
using Ssx3Web.Components.Pages.Admin;
using Ssx3Web.Data;
using Xunit;
using static Ssx3Web.Components.Tests.FakeHub;

namespace Ssx3Web.Components.Tests;

/// <summary>
/// Round WB7a (WEB.md 4 "/account", Q-WEB8): deletion requests: the store's rules (one open request, withdraw, close,
/// what a deletion erases), the account page's panel, the admin queue (still there, already deleted; close and finish,
/// audited), and the export's website part.
/// </summary>
public sealed class DeletionTests : HubTestContext
{
    private static CancellationToken Cancel => Xunit.TestContext.Current.CancellationToken;

    private DeletionStore Store => Services.GetRequiredService<DeletionStore>();

    private static AngleSharp.Dom.IElement Button<T>(IRenderedComponent<T> page, string text) where T : IComponent =>
        page.FindAll("button").First(b => b.TextContent.Trim() == text);

    [Fact]
    public async Task An_account_has_one_open_request_which_it_can_withdraw()
    {
        var first = await Store.RequestAsync(1001, "Zephyr", Cancel);
        var again = await Store.RequestAsync(1001, "Zephyr", Cancel);
        Assert.Equal(first.Id, again.Id);
        Assert.True(first.Open);
        Assert.True(await Store.WithdrawAsync(1001, Cancel));
        Assert.False(await Store.WithdrawAsync(1001, Cancel));
        Assert.Null(await Store.OpenForAsync(1001, Cancel));
        var next = await Store.RequestAsync(1001, "Zephyr", Cancel);
        Assert.NotEqual(first.Id, next.Id);
        Assert.Equal([DeletionStore.Open, DeletionStore.Withdrawn],
            (await Store.ForAccountAsync(1001, Cancel)).Select(r => r.State));
    }

    [Fact]
    public async Task A_closed_request_keeps_its_note_and_cant_be_closed_twice()
    {
        var request = await Store.RequestAsync(1001, "Zephyr", Cancel);
        var closed = await Store.CloseAsync(request.Id, 1002, "asked to keep it", Cancel);
        Assert.Equal((DeletionStore.Closed, 1002L, "asked to keep it"), (closed.State, closed.HandledBy, closed.Note));
        await Assert.ThrowsAsync<ArgumentException>(() => Store.CloseAsync(request.Id, 1002, "again", Cancel));
    }

    [Fact]
    public async Task A_deletion_erases_the_sites_data_about_the_account()
    {
        await OldChoiceAsync(1030, false);                         // round R4: an old website choice, before 0.9.0
        await Services.GetRequiredService<DownloadStore>().CountAsync(1030, "0.6.2-alpha+a70a1d1c", Cancel);
        await Services.GetRequiredService<StaffStore>().SetAsync(1030, [Permissions.News], 1002, Cancel);
        await Store.RequestAsync(1030, "Slope23", Cancel);
        await Store.RequestAsync(1001, "Zephyr", Cancel);

        Assert.True(await Store.AccountDeletedAsync(1030, 1002, Cancel));

        var done = Assert.Single(await Store.ForAccountAsync(1030, Cancel));
        Assert.Equal((DeletionStore.Done, "", 1002L), (done.State, done.Name, done.HandledBy));
        Assert.Null(await Services.GetRequiredService<ProfileStore>().OldChoiceAsync(1030, Cancel));      // gone
        Assert.Empty(await Services.GetRequiredService<DownloadStore>().ForAccountAsync(1030, Cancel));
        Assert.Null(await Services.GetRequiredService<StaffStore>().GetAsync(1030, Cancel));
        Assert.True((await Store.OpenForAsync(1001, Cancel))!.Open);                                    // others stay
        Assert.False(await Store.AccountDeletedAsync(1030, 1002, Cancel));                              // nothing open
    }

    [Fact]
    public void The_account_page_asks_for_the_rider_name_to_request_a_deletion()
    {
        SignIn(1001, "Zephyr");
        UseHubPath("/i/v1/accounts/1001", AccountJson());
        UseHubPath("/i/v1/races", """{"items":[],"next":null}""");
        var page = Render<AccountPage>();
        page.WaitForAssertion(() => page.Find("[data-test=delete]"));
        var panel = page.Find("[data-test=delete]");
        Assert.Equal("Type Zephyr to confirm", panel.QuerySelector("label[for=delete-confirm]")!.TextContent.Trim());
        Assert.Contains("Deleted rider", panel.TextContent, StringComparison.Ordinal);
    }

    [Fact]
    public async Task An_open_request_shows_its_day_and_the_withdraw_button()
    {
        await Store.RequestAsync(1001, "Zephyr", Cancel);
        SignIn(1001, "Zephyr");
        UseHubPath("/i/v1/accounts/1001", AccountJson());
        UseHubPath("/i/v1/races", """{"items":[],"next":null}""");
        var page = Render<AccountPage>();
        page.WaitForAssertion(() => Assert.Contains("You asked to delete your account on",
            page.Find("[data-test=delete]").TextContent, StringComparison.Ordinal));
        Assert.Contains(page.FindAll("[data-test=delete] button"), b => b.TextContent.Trim() == "Withdraw the request");
        Assert.Empty(page.FindAll("#delete-confirm"));
    }

    [Fact]
    public async Task The_queue_shows_whether_each_account_is_still_there_and_closes_with_a_reason()
    {
        await Store.RequestAsync(1001, "Zephyr", Cancel);
        await Store.RequestAsync(1005, "Gone_Rider", Cancel);
        UseHubPath("/i/v1/accounts/1001", AccountJson());
        UseHubPath("/i/v1/accounts/1005", """{"error":"not_found","message":"No such account."}""", HttpStatusCode.NotFound);
        SignIn(1002, "Kestrel", SiteAuth.AdminRole, SiteAuth.RootRole);
        var page = Render<AdminDeletions>();
        page.WaitForAssertion(() => Assert.Equal(2, page.FindAll("[data-test=deletion-row]").Count));
        var rows = page.FindAll("[data-test=deletion-row]");
        Assert.Contains("Still there", rows[0].TextContent, StringComparison.Ordinal);
        Assert.Contains("admin/accounts/1001", rows[0].InnerHtml, StringComparison.Ordinal);
        Assert.Contains("Already deleted", rows[1].TextContent, StringComparison.Ordinal);
        Assert.Contains(rows[1].QuerySelectorAll("button"), b => b.TextContent.Trim() == "Finish");

        rows[0].QuerySelectorAll("button").First(b => b.TextContent.Trim() == "Close").Click();
        page.WaitForAssertion(() => page.Find("dialog textarea"));
        page.Find("dialog textarea").Input("the rider asked to keep it");
        page.Find("[data-test=confirm]").Click();
        page.WaitForAssertion(() => Assert.Single(page.FindAll("[data-test=deletion-row]")));
        var closed = Assert.Single(await Store.ForAccountAsync(1001, Cancel));
        Assert.Equal((DeletionStore.Closed, "the rider asked to keep it"), (closed.State, closed.Note));
        Assert.Contains("Closed, the account kept", page.Find("[data-test=deletions-handled]").TextContent,
            StringComparison.Ordinal);
        var audit = Assert.Single(await Services.GetRequiredService<AuditStore>().QueryAsync(new AuditQuery(), Cancel));
        Assert.Equal(("deletions.close", "account:1001", "ok"), (audit.Action, audit.Target, audit.Result));
        Assert.Equal([SiteCache.HubTag], CacheStore.Evicted);
    }

    [Fact]
    public async Task The_dashboard_says_when_riders_are_waiting()
    {
        await Store.RequestAsync(1001, "Zephyr", Cancel);
        UseHub(StatusJson);
        UseHubPath("/i/v1/races/live", """{"items":[]}""");
        UseHubPath("/i/v1/accounts", """{"items":[],"next":null}""");
        SignIn(1002, "Kestrel", SiteAuth.AdminRole, SiteAuth.RootRole);
        var page = Render<AdminDashboard>();
        page.WaitForAssertion(() => Assert.Contains("A rider is waiting", page.Find("[data-test=deletions-waiting]").TextContent,
            StringComparison.Ordinal));
    }

    [Fact]
    public async Task Finishing_an_already_deleted_account_erases_the_sites_data()
    {
        await Store.RequestAsync(1005, "Gone_Rider", Cancel);
        await Services.GetRequiredService<DownloadStore>().CountAsync(1005, "0.6.2-alpha+a70a1d1c", Cancel);
        UseHubPath("/i/v1/accounts/1005", """{"error":"not_found","message":"No such account."}""", HttpStatusCode.NotFound);
        SignIn(1002, "Kestrel", SiteAuth.AdminRole, SiteAuth.RootRole);
        var page = Render<AdminDeletions>();
        page.WaitForAssertion(() => page.Find("[data-test=deletion-row]"));
        Button(page, "Finish").Click();
        page.WaitForAssertion(() => page.Find("dialog textarea"));
        page.Find("dialog textarea").Input("deleted from the hub's console");
        page.Find("[data-test=confirm]").Click();
        page.WaitForAssertion(() => Assert.Empty(page.FindAll("[data-test=deletion-row]")));
        var done = Assert.Single(await Store.ForAccountAsync(1005, Cancel));
        Assert.Equal((DeletionStore.Done, ""), (done.State, done.Name));
        Assert.Empty(await Services.GetRequiredService<DownloadStore>().ForAccountAsync(1005, Cancel));
    }

    [Fact]
    public async Task The_export_holds_the_sites_part()
    {
        await Services.GetRequiredService<DownloadStore>().CountAsync(1030, "0.6.2-alpha+a70a1d1c", Cancel);
        await Services.GetRequiredService<StaffStore>().SetAsync(1030, [Permissions.News], 1002, Cancel);
        await Services.GetRequiredService<AuditStore>().AppendAsync(new AuditDraft(1030, "Slope23", "news.save",
            "news:new", "Wrote a new post", "", "ok", "rid"), Cancel);
        await Store.RequestAsync(1030, "Slope23", Cancel);
        var web = await Services.GetRequiredService<WebExport>().ForAccountAsync(1030, Cancel);
        Assert.Null(web["profile"]);                        // round R4: the choice is the hub's; no old row here
        await OldChoiceAsync(1030, false);
        web = await Services.GetRequiredService<WebExport>().ForAccountAsync(1030, Cancel);
        Assert.False((bool)web["profile"]!["races_public"]!);
        Assert.Equal("0.6.2-alpha+a70a1d1c", (string)web["downloads"]![0]!["build"]!);
        Assert.Equal("open", (string)web["deletion_requests"]![0]!["state"]!);
        Assert.Equal("custom", (string)web["staff"]!["preset"]!);
        Assert.Equal("news.save", (string)web["staff"]!["admin_actions"]![0]!["action"]!);
        Assert.Null(web["staff"]!["admin_actions"]![0]!["actor_name"]);
    }

    /// <summary>Round R4: a choice made on the website before 0.9.0, as web.db holds it (the site writes none now).
    /// </summary>
    private async Task OldChoiceAsync(long account, bool shown)
    {
        await using var connection = await Db.OpenAsync(Cancel);
        await using var write = connection.CreateCommand();
        write.CommandText = "INSERT INTO profile_prefs (account_id, races_public, updated_at) VALUES ($a, $s, $t);";
        write.Parameters.AddWithValue("$a", account);
        write.Parameters.AddWithValue("$s", shown ? 1 : 0);
        write.Parameters.AddWithValue("$t", "2026-12-10T10:00:00Z");
        await write.ExecuteNonQueryAsync(Cancel);
    }
}
