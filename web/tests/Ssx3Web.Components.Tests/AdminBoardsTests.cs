using Bunit;
using Microsoft.Extensions.DependencyInjection;
using Ssx3Web.Account;
using Ssx3Web.Admin;
using Ssx3Web.Components.Pages.Admin;
using Ssx3Web.Data;
using Xunit;

namespace Ssx3Web.Components.Tests;

/// <summary>
/// Round WB5c (WEB.md 4 "/admin/boards", 3.7): the boards' moderation: the runs (removed ones struck through, with
/// their reason), Remove and Restore through the hub and the audit log, all of a rider's runs on a board, never one's
/// own runs, a staff member's only by the root admin, and the moderation log.
/// </summary>
public sealed class AdminBoardsTests : HubTestContext
{
    private static CancellationToken Cancel => Xunit.TestContext.Current.CancellationToken;

    private static string Run(long id, long account, string name, bool removed = false, bool best = true,
        string format = "race") => $$"""
        {"rank":{{(best ? "3" : "null")}},"run_id":{{id}},"name":"{{name}}","deleted":false,"character":4,
         "character_name":"Zoe","value":116830,"at":"2026-12-10T15:20:31Z","build":"b","build_label":"ALPHA 0.6.2 (b)",
         "epoch":"alpha","run_key":"race{{id}}_1_20261210-151812","heat":1,"format":"{{format}}","you":false,
         "account_id":{{account}},"name_at_time":"{{name}}",
         "removed":{{(removed ? """{"at":"2026-12-11T09:00:00Z","by":"1002","reason":"glitched run"}""" : "null")}},
         "board":"race-ara1","board_name":"Snow Jam - Race","kind":"time_ms","best":{{(best ? "true" : "false")}}}
        """;

    private const string Boards = """
        {"epoch":"alpha","epochs":[{"id":"alpha","label":"Alpha","started_at":"2026-12-10T15:00:00Z","ended_at":null,"current":true}],
         "boards":[{"id":"race-ara1","game":"ssx3","pack":-1,"location":0,"code":"ARA1","type":"race","peak":1,
           "event":"race","event_name":"Race","format":"","title":"Snow Jam","name":"Snow Jam - Race","kind":"time_ms",
           "better":"lower","entries":3,"updated_at":"2026-12-10T15:20:31Z"}]}
        """;

    private const string Log = """
        {"items":[{"id":2,"at":"2026-12-11T09:00:00Z","actor":"1002","action":"remove","target":"run 42",
          "reason":"glitched run","runs":1,"run_id":42,"account_id":1003,"board":null},
         {"id":1,"at":"2026-12-10T09:00:00Z","actor":"ops","action":"restore","target":"account 1003, every board",
          "reason":"appeal","runs":2,"run_id":null,"account_id":1003,"board":"all"}],"next":null}
        """;

    private async Task ModeratorAsync(long id = 1030, string name = "Slope23")
    {
        await Services.GetRequiredService<StaffStore>().SetAsync(id, Permissions.Moderator, 1002, Cancel);
        SignIn(id, name);
        UseHubPath("/i/v1/records", Boards);
        UseHubPath("/i/v1/runs/log", Log);
    }

    [Fact]
    public async Task The_runs_show_their_state_and_removed_ones_are_struck_through()
    {
        await ModeratorAsync();
        UseHubPath("/i/v1/runs", $$"""{"items":[{{Run(41, 1001, "Zephyr", format: "showoff")}},{{Run(42, 1003, "Nimbus", removed: true, best: false)}}],"next":null}""");
        var page = Render<AdminBoards>();

        page.WaitForAssertion(() => Assert.Equal(2, page.FindAll("[data-test=runs] tbody tr").Count));
        var rows = page.FindAll("[data-test=runs] tbody tr");
        Assert.Contains("On the board: #3", rows[0].TextContent, StringComparison.Ordinal);
        Assert.Equal("1v1", rows[0].QuerySelector(".hub-tag")!.TextContent);
        Assert.Equal("Remove", rows[0].QuerySelector(".hub-btn")!.TextContent.Trim());
        Assert.Contains("admin-row--removed", rows[1].ClassName, StringComparison.Ordinal);
        Assert.Contains("Removed 11 Dec 2026 by 1002: glitched run", rows[1].TextContent, StringComparison.Ordinal);
        Assert.Equal("Restore", rows[1].QuerySelector(".hub-btn")!.TextContent.Trim());
        Assert.Equal("admin/accounts/1003", rows[1].QuerySelector("a")!.GetAttribute("href"));
        var log = page.FindAll("[data-test=modlog] tbody tr");
        Assert.Contains("Removed run 42", log[0].TextContent, StringComparison.Ordinal);
        Assert.Contains("On the server (ops)", log[1].TextContent, StringComparison.Ordinal);
        Assert.Contains("Restored account 1003, every board", log[1].TextContent, StringComparison.Ordinal);
    }

    [Fact]
    public async Task Removing_a_run_goes_through_the_hub_and_the_audit_log()
    {
        await ModeratorAsync();
        UseHubPath("/i/v1/runs", $$"""{"items":[{{Run(41, 1001, "Zephyr")}}],"next":null}""");
        UseHubPath("/i/v1/runs/41/remove", $$"""{"run":{{Run(41, 1001, "Zephyr", removed: true)}},"changed":true}""");
        var page = Render<AdminBoards>();
        page.WaitForAssertion(() => page.Find("[data-test=runs] tbody .hub-btn"));

        page.Find("[data-test=runs] tbody .hub-btn").Click();
        Assert.Contains("Zephyr's 1:56.83 on Snow Jam - Race leaves the boards", page.Find("dialog, [role=dialog]").TextContent,
            StringComparison.Ordinal);
        page.Find("textarea").Input("glitched run");
        page.Find("[data-test=confirm]").Click();

        page.WaitForAssertion(() => Assert.Equal("Run 41 removed", page.Find(".hub-toast").TextContent.Trim()));
        var post = Assert.Single(Requests, r => r.Method == "POST");
        Assert.Equal(("/i/v1/runs/41/remove", "glitched run"), (post.Path, post.Reason));
        var row = Assert.Single(await Services.GetRequiredService<AuditStore>().QueryAsync(new AuditQuery(), Cancel));
        Assert.Equal(("runs.remove", "run:41", "ok"), (row.Action, row.Target, row.Result));
        Assert.Contains("Snow Jam - Race: 1:56.83 by Zephyr", row.Detail, StringComparison.Ordinal);
    }

    [Fact]
    public async Task All_of_a_riders_runs_on_a_board_come_off_together()
    {
        await ModeratorAsync();
        UseHubPath("/i/v1/runs", $$"""{"items":[{{Run(41, 1001, "Zephyr")}}],"next":null}""");
        UseHubPath("/i/v1/accounts/1001/runs/remove", """{"account_id":1001,"board":"race-ara1","runs":2,"changed":true}""");
        NavigateTo("admin/boards?account=1001");
        var page = Render<AdminBoards>();
        page.WaitForAssertion(() => page.Find("[data-test=rider-actions]"));
        page.Find("#run-board").Change("race-ara1");
        page.Find("form.admin-filters").Submit();
        page.WaitForAssertion(() => Assert.Contains("on Snow Jam - Race", page.Find("[data-test=rider-actions]").TextContent,
            StringComparison.Ordinal));

        page.FindAll("[data-test=rider-actions] .hub-btn")[0].Click();
        page.Find("textarea").Input("alt account");
        page.Find("[data-test=confirm]").Click();

        page.WaitForAssertion(() => Assert.Equal("2 runs removed", page.Find(".hub-toast").TextContent.Trim()));
        var post = Assert.Single(Requests, r => r.Method == "POST");
        Assert.Equal(("/i/v1/accounts/1001/runs/remove", """{"board":"race-ara1"}"""), (post.Path, post.Body));
        Assert.Contains(Requests, r => r.Path.StartsWith("/i/v1/runs?account=1001&board=race-ara1", StringComparison.Ordinal));
        var row = Assert.Single(await Services.GetRequiredService<AuditStore>().QueryAsync(new AuditQuery(), Cancel));
        Assert.Equal(("runs.remove-account", "account:1001", "race-ara1"), (row.Action, row.Target, row.Detail));
    }

    [Fact]
    public async Task A_moderator_never_moderates_their_own_runs_or_a_staff_members()
    {
        await Services.GetRequiredService<StaffStore>().SetAsync(1003, Permissions.Moderator, 1002, Cancel);
        await ModeratorAsync();
        UseHubPath("/i/v1/runs", $$"""{"items":[{{Run(41, 1030, "Slope23")}},{{Run(43, 1003, "Nimbus")}}],"next":null}""");
        var page = Render<AdminBoards>();
        page.WaitForAssertion(() => Assert.Equal(2, page.FindAll("[data-test=runs] tbody .hub-btn").Count));

        page.FindAll("[data-test=runs] tbody .hub-btn")[0].Click();
        page.Find("textarea").Input("mine");
        page.Find("[data-test=confirm]").Click();
        page.WaitForAssertion(() => Assert.Contains("You can't do that to your own account here.",
            page.Find("[role=alert]").TextContent, StringComparison.Ordinal));

        page.FindAll("[data-test=runs] tbody .hub-btn")[1].Click();
        page.Find("textarea").Input("staff");
        page.Find("[data-test=confirm]").Click();
        page.WaitForAssertion(() => Assert.Contains("Only the root admin can do that to a staff member's account.",
            page.Find("[role=alert]").TextContent, StringComparison.Ordinal));

        Assert.DoesNotContain(Requests, r => r.Method == "POST");
        var rows = await Services.GetRequiredService<AuditStore>().QueryAsync(new AuditQuery(), Cancel);
        Assert.Equal(["denied: staff account", "denied: own account"], rows.Select(r => r.Result));
    }

    [Fact]
    public void Without_runs_moderate_the_page_says_so()
    {
        SignIn(1030, "Slope23");
        var page = Render<AdminBoards>();
        Assert.Empty(page.FindAll("[data-test=runs]"));
    }
}
