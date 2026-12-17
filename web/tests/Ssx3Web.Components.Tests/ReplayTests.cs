using System.Text.Json;
using Bunit;
using Microsoft.AspNetCore.Http;
using Microsoft.Extensions.DependencyInjection;
using Ssx3Web.Admin;
using Ssx3Web.Components.Pages.Admin;
using Ssx3Web.Components.Pages.Leaderboards;
using Ssx3Web.Components.Pages.Races;
using Ssx3Web.Components.Pages.Riders;
using Ssx3Web.Components.Site;
using Ssx3Web.Data;
using Ssx3Web.Hub;
using Xunit;

namespace Ssx3Web.Components.Tests;

/// <summary>
/// Round RP4 (REPLAYS.md 4, 7, 13; WEB.md 6.16): the replay codes on the website: the code as shown (ABCD-EFGH) and
/// the chip with its Copy button; the match page's code and "Changed in"; the board's rows and podium; a profile's
/// recent races (none for others when the rider hides their stats); nothing where the hub gives no code; the page left
/// out of the cache while the replay saves; the admin's race page (the replay in each state, Remove and Restore through
/// the hub and the audit log, only with runs.moderate) and the moderation log's replay entries.
/// </summary>
public sealed class ReplayTests : HubTestContext
{
    private static CancellationToken Cancel => Xunit.TestContext.Current.CancellationToken;

    // ---- the code and the chip ----

    [Theory]
    [InlineData("4CN7SPTU", "4CN7-SPTU")]
    [InlineData("Q94HP8XN", "Q94H-P8XN")]
    [InlineData("4cn7sptu", null)]          // the hub sends upper case only
    [InlineData("4CN7-SPTU", null)]
    [InlineData("4CN7SPT", null)]
    [InlineData("4CN7SPTUV", null)]
    [InlineData("ICN7SPTU", null)]          // I, L, O, 0 and 1 aren't in the alphabet
    [InlineData("LCN7SPTU", null)]
    [InlineData("OCN7SPTU", null)]
    [InlineData("0CN7SPTU", null)]
    [InlineData("1CN7SPTU", null)]
    [InlineData("", null)]
    [InlineData(null, null)]
    public void A_code_shows_in_two_groups_and_anything_else_not_at_all(string? code, string? shown) =>
        Assert.Equal(shown, ReplayText.Show(code));

    [Fact]
    public void The_chip_has_the_code_and_a_copy_button_with_its_status_line()
    {
        var chip = Render<ReplayCode>(p => p.Add(x => x.Code, "4CN7SPTU")).Find("[data-test=replay]");

        Assert.Null(chip.QuerySelector(".replay__label"));
        Assert.Equal("4CN7-SPTU", chip.QuerySelector("[data-copy-code]")!.TextContent);
        Assert.Equal("no", chip.QuerySelector("[data-copy-code]")!.GetAttribute("translate"));
        var button = chip.QuerySelector("button")!;
        Assert.Equal("button", button.GetAttribute("type"));
        Assert.Equal("4CN7-SPTU", button.GetAttribute("data-copy"));
        Assert.Null(button.GetAttribute("data-copied"));
        Assert.Equal("Copy", button.QuerySelector("[data-copy-label]")!.TextContent);
        Assert.Equal("Copy replay code 4CN7-SPTU", button.TextContent);      // its name for screen readers
        Assert.Equal("polite", chip.QuerySelector("[data-copy-status]")!.GetAttribute("aria-live"));
        Assert.Null(chip.QuerySelector("[role=status]"));
        Assert.Equal("", chip.QuerySelector("[data-copy-status]")!.TextContent);
    }

    [Fact]
    public void The_chip_takes_a_label_and_shows_copied_for_the_gallery()
    {
        var chip = Render<ReplayCode>(p => p.Add(x => x.Code, "4CN7SPTU").Add(x => x.Label, true)
            .Add(x => x.Copied, true)).Find("[data-test=replay]");
        Assert.Equal("Replay", chip.QuerySelector(".replay__label")!.TextContent);
        Assert.Equal("Copied", chip.QuerySelector("[data-copy-label]")!.TextContent);
        Assert.NotNull(chip.QuerySelector("button")!.GetAttribute("data-copied"));
    }

    [Theory]
    [InlineData(null)]
    [InlineData("")]
    [InlineData("nope")]
    [InlineData("4cn7sptu")]
    public void No_code_no_chip(string? code) =>
        Assert.Empty(Render<ReplayCode>(p => p.Add(x => x.Code, code)).Markup.Trim());

    [Fact]
    public void Changed_reads_the_current_releases_verdict()
    {
        Assert.Equal("Changed in 0.9.3", ReplayText.Changed(Info("ready", plays: false, changedIn: "0.9.3")));
        Assert.Null(ReplayText.Changed(Info("ready", plays: true)));
        Assert.Null(ReplayText.Changed(Info("ready")));
        Assert.Null(ReplayText.Changed(Info("ready", plays: false)));
        Assert.Null(ReplayText.Changed(null));
        Assert.Equal("No: changed in 0.9.3 at race tick 1234",
            ReplayText.Plays(Info("ready", plays: false, changedIn: "0.9.3", tick: 1234)));
        Assert.Equal("Yes", ReplayText.Plays(Info("ready", plays: true)));
        Assert.Equal("Not checked", ReplayText.Plays(Info("ready")));
    }

    // ---- the match page ----

    private static string Replay(string code, string state, bool? plays = null, string? changedIn = null,
        int? tick = null, bool removed = false) => $$"""
        {"code":"{{code}}","run_key":"r1","state":"{{state}}","bytes":{{(state == "saving" ? "null" : "36120")}},
         "sha256":null,"build":"{{(state == "saving" ? "" : "0.9.2-alpha+1d90eebd")}}",
         "build_label":"{{(state == "saving" ? "" : "ALPHA 0.9.2 (1d90eebd)")}}","ticks":22600,"heats":1,
         "created_at":"2026-12-02T13:04:07Z","expires_at":"2027-01-01T13:04:07Z","saves":1,"kept":true,
         "plays":{{Json(plays)}},"changed_in":{{(changedIn is null ? "null" : $"\"{changedIn}\"")}},
         "changed_tick":{{(tick is null ? "null" : tick.ToString())}},
         "removed":{{(removed ? """{"at":"2026-12-03T09:00:00Z","by":"ops","reason":"asked by a rider"}""" : "null")}},
         "checks":[]}
        """;

    private static string Json(bool? b) => b is null ? "null" : b.Value ? "true" : "false";

    private static HubReplayAdmin Info(string state, bool? plays = null, string? changedIn = null, int? tick = null) =>
        JsonSerializer.Deserialize(Replay("4CN7SPTU", state, plays, changedIn, tick), HubJson.Default.HubReplayAdmin)!;

    /// <summary>A race's read with REPLAY (the code or null) and INFO (replay_info's JSON, or none at all: an older
    /// hub).</summary>
    private static string Race(string? replay, string? info, bool omit = false) => $$"""
        {"race":{"run_key":"r1","started_at":"2026-12-02T13:00:00Z","ended_at":"2026-12-02T13:04:07Z",
         "outcome":"finished",
         "track":{"pack":-1,"location":0,"code":"ara1","title":"Snow Jam","type":"race","peak":null},
         "event":"race","event_name":"Race","format":"","from_lobby":false,"humans":1,"ai":1,"heats":1,
         "build":"aaa25bd6","build_label":"0.6.1-alpha","epoch":"alpha","board":"race-ara1","rules":{},"board_why":"",
         {{ReplayFields(replay, info, omit)}}
         "riders":[
           {"slot":0,"ai":false,"name":"Zephyr","name_at_time":"Zephyr","deleted":false,"character":2,
            "character_name":"Kaori","place":1,"finished":true,"dnf":false,"auto":false,"time_ms":116830,"score":-1,
            "match_total":null,"heats":[],"runs":[]},
           {"slot":1,"ai":true,"name":"AI rider","name_at_time":"AI rider","deleted":false,"character":4,
            "character_name":"Psymon","place":2,"finished":true,"dnf":false,"auto":false,"time_ms":118200,"score":-1,
            "match_total":null,"heats":[],"runs":[]}]} }
        """;

    private static string ReplayFields(string? replay, string? info, bool omit) => omit ? ""
        : "\"replay\":" + (replay is null ? "null" : "\"" + replay + "\"") + ",\"replay_info\":" + (info ?? "null")
            + ",";

    private IRenderedComponent<RacePage> RacePage(string json, HttpContext? http = null)
    {
        SignIn(1001, "Zephyr");
        UseHubPath("/i/v1/races/r1", json);
        return Render<RacePage>(p =>
        {
            p.Add(x => x.RunKey, "r1");
            if (http is not null)
            {
                p.AddCascadingValue(http);
            }
        });
    }

    [Fact]
    public void The_match_page_shows_its_replay_code_with_copy()
    {
        var page = RacePage(Race("4CN7SPTU", Replay("4CN7SPTU", "ready", plays: true)));
        var line = page.Find("[data-test=race-replay]");
        Assert.Equal("Replay", line.QuerySelector(".replay__label")!.TextContent);
        Assert.Equal("4CN7-SPTU", line.QuerySelector("[data-copy-code]")!.TextContent);
        Assert.Equal("4CN7-SPTU", line.QuerySelector("button")!.GetAttribute("data-copy"));
        Assert.Empty(page.FindAll("[data-test=replay-changed]"));
        Assert.Empty(page.FindAll("a[href*='replay'], a[download]"));      // no download, no "open in game"
    }

    [Fact]
    public void A_replay_the_current_release_no_longer_plays_says_so()
    {
        var page = RacePage(Race("PZNTJ8ZU",
            Replay("PZNTJ8ZU", "ready", plays: false, changedIn: "0.9.3", tick: 1234)));
        Assert.Equal("PZNT-J8ZU", page.Find("[data-test=race-replay] [data-copy-code]").TextContent);
        Assert.Equal("Changed in 0.9.3", page.Find("[data-test=replay-changed]").TextContent);
    }

    [Theory]
    [InlineData(null, "removed")]           // removed: the hub's `replay` is null, the info says why
    [InlineData(null, "saving")]            // the race server's log still to come
    [InlineData(null, null)]                // none kept (Free Ride, expired)
    [InlineData("nope", "ready")]           // not a code
    public void No_code_from_the_hub_shows_none(string? code, string? state)
    {
        var page = RacePage(Race(code, state is null ? null : Replay("J2SNSGUB", state, removed: state == "removed")));
        Assert.Empty(page.FindAll("[data-test=race-replay]"));
        Assert.Empty(page.FindAll("[data-test=replay]"));
        Assert.DoesNotContain("J2SN", page.Markup, StringComparison.Ordinal);
    }

    [Fact]
    public void An_older_hub_without_replays_shows_none()
    {
        var page = RacePage(Race(null, null, omit: true));
        Assert.Single(page.FindAll("[data-test=result] .hub-rows"));
        Assert.Empty(page.FindAll("[data-test=replay]"));
    }

    [Fact]
    public void A_race_page_whose_replay_is_saving_stays_out_of_the_cache()
    {
        var saving = new DefaultHttpContext();
        RacePage(Race(null, Replay("J2SNSGUB", "saving")), saving);
        Assert.True(saving.Items.ContainsKey(SiteCache.DontStoreKey));

        var ready = new DefaultHttpContext();
        RacePage(Race("4CN7SPTU", Replay("4CN7SPTU", "ready")), ready);
        Assert.False(ready.Items.ContainsKey(SiteCache.DontStoreKey));
    }

    // ---- the board ----

    private static string Row(int rank, long runId, string name, string? replay) => $$"""
        {"rank":{{rank}},"run_id":{{runId}},"name":"{{name}}","deleted":false,"character":4,"character_name":"Zoe",
         "value":{{113000 + rank * 1000}},"at":"2026-12-10T09:00:00Z","build":"b","build_label":"ALPHA","epoch":"alpha",
         "run_key":"race{{runId}}_1_20261210-090000","heat":1,"format":"race","you":false,
         "replay":{{(replay is null ? "null" : $"\"{replay}\"")}}}
        """;

    private const string SnowJam = """
        {"id":"race-ara1","game":"ssx3","pack":-1,"location":0,"code":"ARA1","type":"race","peak":1,"event":"race",
         "event_name":"Race","format":"","title":"Snow Jam","name":"Snow Jam - Race","kind":"time_ms","better":"lower",
         "entries":5,"updated_at":null}
        """;

    private IRenderedComponent<BoardPage> Board(params string[] rows)
    {
        SignIn(1001, "Zephyr");
        UseHubPath("/i/v1/records/race-ara1", $$"""
            {"board":{{SnowJam}},"epoch":"alpha","total":{{rows.Length}},"offset":0,"limit":25,
             "rows":[{{string.Join(",", rows)}}],"around":null,"viewer_row":null}
            """);
        return Render<BoardPage>(p => p.Add(x => x.Board, "race-ara1"));
    }

    [Fact]
    public void The_boards_rows_and_podium_carry_each_runs_replay_code()
    {
        var page = Board(Row(1, 41, "Zephyr", "4CN7SPTU"), Row(2, 42, "Kestrel", null),
            Row(3, 43, "Nimbus", "Q94HP8XN"), Row(4, 50, "Glacier", "PZNTJ8ZU"), Row(5, 51, "Hailstorm", null));

        var podium = page.FindAll("[data-test=podium-place]");
        Assert.Equal("4CN7-SPTU", podium[0].QuerySelector(".podium__replay [data-copy-code]")!.TextContent);
        Assert.Null(podium[1].QuerySelector(".podium__replay"));
        Assert.Equal("Q94H-P8XN", podium[2].QuerySelector(".podium__replay [data-copy-code]")!.TextContent);

        var table = page.Find("[data-test=places]");
        Assert.Equal(["Place", "Rider", "Character", "Time", "Date", "Replay"],
            table.QuerySelectorAll("thead th").Select(t => t.TextContent));
        var rows = table.QuerySelectorAll("tbody tr");
        Assert.Equal("PZNT-J8ZU", rows[0].QuerySelector("td.bp-col-replay [data-copy-code]")!.TextContent);
        Assert.Equal("PZNT-J8ZU", rows[0].QuerySelector(".bp-table__replay [data-copy-code]")!.TextContent);  // phone
        Assert.Empty(rows[1].QuerySelectorAll("[data-test=replay]"));
        Assert.NotNull(rows[1].QuerySelector("td.bp-col-replay"));           // an empty cell keeps the columns
    }

    [Fact]
    public void A_board_with_no_codes_has_no_replay_column()
    {
        var page = Board(Row(1, 41, "Zephyr", null), Row(2, 42, "Kestrel", null), Row(3, 43, "Nimbus", null),
            Row(4, 50, "Glacier", null));
        Assert.Equal(["Place", "Rider", "Character", "Time", "Date"],
            page.Find("[data-test=places]").QuerySelectorAll("thead th").Select(t => t.TextContent));
        Assert.Empty(page.FindAll("[data-test=replay]"));
    }

    // ---- profiles ----

    private const string Races = """
        {"items":[
          {"run_key":"r1","started_at":"2026-12-02T13:00:00Z","ended_at":"2026-12-02T13:04:07Z","outcome":"finished",
           "track":{"pack":-1,"location":0,"code":"ara1","title":"Snow Jam","type":"race","peak":null},"event":"race",
           "event_name":"Race","format":"","from_lobby":false,"humans":2,"ai":0,"heats":1,"build":"b","build_label":"",
           "epoch":"alpha","board":"race-ara1","replay":"4CN7SPTU",
           "riders":[{"slot":0,"ai":false,"name":"Twelve_Chars","name_at_time":"Twelve_Chars","deleted":false,
             "character":1,"character_name":"Mac","place":2,"finished":true,"dnf":false,"auto":false,
             "time_ms":118000,"score":-1,"match_total":null}]},
          {"run_key":"r2","started_at":"2026-12-02T12:00:00Z","ended_at":"2026-12-02T12:04:07Z","outcome":"finished",
           "track":{"pack":-1,"location":1,"code":"ara2","title":"Metro City","type":"race","peak":null},"event":"race",
           "event_name":"Race","format":"","from_lobby":false,"humans":2,"ai":0,"heats":1,"build":"b","build_label":"",
           "epoch":"alpha","board":"race-ara2","replay":null,
           "riders":[{"slot":0,"ai":false,"name":"Twelve_Chars","name_at_time":"Twelve_Chars","deleted":false,
             "character":1,"character_name":"Mac","place":1,"finished":true,"dnf":false,"auto":false,
             "time_ms":128000,"score":-1,"match_total":null}]}],"next":null}
        """;

    private void UseTwelve(bool hidden)
    {
        UseHubPath("/i/v1/accounts/by-name/Twelve_Chars", """{"status":"ok","id":1007,"name":"Twelve_Chars"}""");
        UseHubPath("/i/v1/accounts/1007", """
            {"account":{"id":1007,"name":"Twelve_Chars","name_set":true,"provider":"discord",
             "created_at":"2026-12-01T10:07:00Z","invite":"","banned":false,"ban_reason":"","lobby":null,
             "racing":false,"signed_in":false,"build":"","build_label":"","name_changed_at":null,
             "name_cooldown_until":null,"families":[]}}
            """);
        UseHubPath("/i/v1/races", Races);
        UseHubPath("/i/v1/accounts/1007/profile?viewer=1030", ProfileJson.Profile("Twelve_Chars", hidden: hidden));
        UseHubPath("/i/v1/accounts/1007/profile?viewer=1007", ProfileJson.Profile("Twelve_Chars", hidden: hidden,
            you: true));
        UseHubPath("/i/v1/accounts/1007/records", ProfileJson.Bests());
    }

    [Fact]
    public void A_profiles_recent_races_carry_their_codes_beside_the_row_link()
    {
        UseTwelve(hidden: false);
        SignIn(1030, "Slope23");
        var page = Render<RiderPage>(p => p.Add(x => x.Name, "Twelve_Chars"));

        var rows = page.FindAll("[data-test=recent] .hub-row");
        Assert.Equal(2, rows.Count);
        Assert.Contains("hub-row--after", rows[0].ClassName, StringComparison.Ordinal);
        var chip = rows[0].QuerySelector(":scope > .hub-row__after [data-test=replay]")!;
        Assert.Equal("4CN7-SPTU", chip.QuerySelector("[data-copy-code]")!.TextContent);
        Assert.Null(rows[0].QuerySelector("a [data-test=replay], a button"));    // never inside the row's link
        Assert.Equal("races/r1", rows[0].QuerySelector("a")!.GetAttribute("href"));
        Assert.DoesNotContain("hub-row--after", rows[1].ClassName, StringComparison.Ordinal);
        Assert.Empty(rows[1].QuerySelectorAll("[data-test=replay]"));
    }

    [Fact]
    public void A_rider_who_hides_their_stats_shows_others_no_codes_and_sees_their_own()
    {
        UseTwelve(hidden: true);
        SignIn(1030, "Slope23");
        var other = Render<RiderPage>(p => p.Add(x => x.Name, "Twelve_Chars"));
        Assert.NotNull(other.Find("[data-test=private]"));
        Assert.Empty(other.FindAll("[data-test=replay]"));
        Assert.DoesNotContain("4CN7", other.Markup, StringComparison.Ordinal);

        SignIn(1007, "Twelve_Chars");
        var own = Render<RiderPage>(p => p.Add(x => x.Name, "Twelve_Chars"));
        Assert.Equal("4CN7-SPTU", own.Find("[data-test=recent] [data-copy-code]").TextContent);
    }

    // ---- the admin's race page ----

    private async Task ModeratorAsync(string json, IReadOnlySet<string>? permissions = null)
    {
        await Services.GetRequiredService<StaffStore>().SetAsync(1030, permissions ?? Permissions.Moderator, 1002,
            Cancel);
        SignIn(1030, "Slope23");
        UseHubPath("/i/v1/races/r1", json);
    }

    private IRenderedComponent<AdminRace> AdminPage()
    {
        var page = Render<AdminRace>(p => p.Add(x => x.RunKey, "r1"));
        page.WaitForAssertion(() => page.Find("[data-test=replay-admin]"));
        return page;
    }

    [Fact]
    public async Task The_admin_race_page_shows_a_ready_replay_and_offers_remove()
    {
        await ModeratorAsync(Race("PZNTJ8ZU",
            Replay("PZNTJ8ZU", "ready", plays: false, changedIn: "0.9.3", tick: 1234)));
        var panel = AdminPage().Find("[data-test=replay-admin]");

        Assert.Equal("Ready", panel.QuerySelector(".hub-chip")!.TextContent);
        Assert.Equal("PZNT-J8ZU", panel.QuerySelector("[data-copy-code]")!.TextContent);
        var facts = panel.QuerySelectorAll("dt")
            .Zip(panel.QuerySelectorAll("dd"), (t, d) => (t.TextContent, d.TextContent))
            .ToDictionary(x => x.Item1, x => x.Item2.Trim());
        Assert.Equal("ALPHA 0.9.2 (1d90eebd)", facts["Made on"]);
        Assert.Equal("No: changed in 0.9.3 at race tick 1234", facts["Plays now"]);
        Assert.Equal("1 Jan 2027 (a save keeps it)", facts["Expires"]);
        Assert.Equal("1 rider", facts["Saved by"]);
        Assert.Equal("Remove replay", panel.QuerySelector("[data-test=replay-actions] .hub-btn")!.TextContent.Trim());
    }

    [Fact]
    public async Task Removing_a_replay_goes_through_the_hub_and_the_audit_log()
    {
        await ModeratorAsync(Race("PZNTJ8ZU", Replay("PZNTJ8ZU", "ready")));
        UseHubPath("/i/v1/replays/PZNTJ8ZU/remove", $$"""
            {"replay":{{Replay("PZNTJ8ZU", "removed", removed: true)}},"changed":true}
            """);
        var page = AdminPage();

        page.Find("[data-test=replay-actions] .hub-btn").Click();
        Assert.Contains("Its code PZNT-J8ZU stops working in the game and on the website.",
            page.Find("dialog, [role=dialog]").TextContent, StringComparison.Ordinal);
        UseHubPath("/i/v1/races/r1", Race(null, Replay("PZNTJ8ZU", "removed", removed: true)));
        page.Find("textarea").Input("asked by a rider");
        page.Find("[data-test=confirm]").Click();

        page.WaitForAssertion(() => Assert.Equal("Replay removed", page.Find(".hub-toast").TextContent.Trim()));
        var post = Assert.Single(Requests, r => r.Method == "POST");
        Assert.Equal(("/i/v1/replays/PZNTJ8ZU/remove", "asked by a rider"), (post.Path, post.Reason));
        var row = Assert.Single(await Services.GetRequiredService<AuditStore>().QueryAsync(new AuditQuery(), Cancel));
        Assert.Equal(("replays.remove", "replay:PZNTJ8ZU", "ok"), (row.Action, row.Target, row.Result));
        Assert.Equal("Snow Jam: Race (r1)", row.Detail);
        Assert.Contains(SiteCache.HubTag, CacheStore.Evicted);               // the public pages lose the code at once
        var panel = page.Find("[data-test=replay-admin]");
        Assert.Equal("Removed", panel.QuerySelector(".hub-chip")!.TextContent);
        Assert.Contains("3 Dec 2026 by ops: asked by a rider", panel.TextContent, StringComparison.Ordinal);
        Assert.Equal("Restore replay", panel.QuerySelector("[data-test=replay-actions] .hub-btn")!.TextContent.Trim());
        Assert.Empty(panel.QuerySelectorAll("button[data-copy]"));          // a removed code isn't offered
    }

    [Fact]
    public async Task Restoring_a_removed_replay_brings_its_code_back()
    {
        await ModeratorAsync(Race(null, Replay("J2SNSGUB", "removed", removed: true)));
        UseHubPath("/i/v1/replays/J2SNSGUB/restore", $$"""
            {"replay":{{Replay("J2SNSGUB", "ready")}},"changed":true}
            """);
        var page = AdminPage();
        Assert.Equal("J2SN-SGUB", page.Find("[data-test=replay-admin] code").TextContent);

        page.Find("[data-test=replay-actions] .hub-btn").Click();
        Assert.Contains("Its code J2SN-SGUB works again.", page.Find("dialog, [role=dialog]").TextContent,
            StringComparison.Ordinal);
        UseHubPath("/i/v1/races/r1", Race("J2SNSGUB", Replay("J2SNSGUB", "ready")));
        page.Find("textarea").Input("appeal");
        page.Find("[data-test=confirm]").Click();

        page.WaitForAssertion(() => Assert.Equal("Replay restored", page.Find(".hub-toast").TextContent.Trim()));
        Assert.Equal(("/i/v1/replays/J2SNSGUB/restore", "appeal"),
            Assert.Single(Requests, r => r.Method == "POST") is var post ? (post.Path, post.Reason) : default);
        Assert.Equal("J2SN-SGUB", page.Find("[data-test=replay-admin] [data-copy-code]").TextContent);
        var row = Assert.Single(await Services.GetRequiredService<AuditStore>().QueryAsync(new AuditQuery(), Cancel));
        Assert.Equal(("replays.restore", "replay:J2SNSGUB"), (row.Action, row.Target));
    }

    [Fact]
    public async Task A_refused_write_keeps_the_dialog_open_with_the_hubs_words()
    {
        await ModeratorAsync(Race("PZNTJ8ZU", Replay("PZNTJ8ZU", "ready")));
        UseHubPath("/i/v1/replays/PZNTJ8ZU/remove", """{"error":"writes_off","message":"Writes are off."}""",
            System.Net.HttpStatusCode.Forbidden);
        var page = AdminPage();
        page.Find("[data-test=replay-actions] .hub-btn").Click();
        page.Find("textarea").Input("check");
        page.Find("[data-test=confirm]").Click();
        page.WaitForAssertion(() => Assert.Contains("Writes are off.", page.Find("[role=alert]").TextContent,
            StringComparison.Ordinal));
        Assert.Equal("Ready", page.Find("[data-test=replay-admin] .hub-chip").TextContent);
    }

    [Fact]
    public async Task Without_runs_moderate_the_replay_shows_but_offers_nothing()
    {
        await ModeratorAsync(Race("PZNTJ8ZU", Replay("PZNTJ8ZU", "ready")),
            new HashSet<string> { Permissions.RacesView });
        var panel = AdminPage().Find("[data-test=replay-admin]");
        Assert.Equal("Ready", panel.QuerySelector(".hub-chip")!.TextContent);
        Assert.Null(panel.QuerySelector("[data-test=replay-actions]"));
    }

    [Fact]
    public async Task A_saving_replay_and_none_at_all()
    {
        await ModeratorAsync(Race(null, Replay("J2SNSGUB", "saving")));
        var saving = AdminPage().Find("[data-test=replay-admin]");
        Assert.Equal("Saving", saving.QuerySelector(".hub-chip")!.TextContent);
        Assert.Equal("J2SN-SGUB", saving.QuerySelector("code")!.TextContent);
        Assert.Equal("Not checked", saving.QuerySelectorAll("dd")[2].TextContent.Trim());
        Assert.DoesNotContain("Size", saving.TextContent, StringComparison.Ordinal);

        UseHubPath("/i/v1/races/r1", Race(null, null));
        var none = AdminPage().Find("[data-test=replay-admin]");
        Assert.Contains("None.", none.TextContent, StringComparison.Ordinal);
        Assert.Null(none.QuerySelector("[data-test=replay-actions]"));
    }

    [Fact]
    public async Task The_moderation_log_names_a_replays_removal()
    {
        await Services.GetRequiredService<StaffStore>().SetAsync(1030, Permissions.Moderator, 1002, Cancel);
        SignIn(1030, "Slope23");
        UseHubPath("/i/v1/records", """{"epoch":"alpha","epochs":[],"boards":[]}""");
        UseHubPath("/i/v1/runs", """{"items":[],"next":null}""");
        UseHubPath("/i/v1/runs/log", """
            {"items":[{"id":3,"at":"2026-12-11T09:00:00Z","actor":"1030","action":"remove","target":"replay J2SNSGUB",
              "reason":"asked by a rider","runs":1,"run_id":null,"account_id":null,"board":null,"replay":"J2SNSGUB"},
             {"id":2,"at":"2026-12-10T09:00:00Z","actor":"ops","action":"remove","target":"run 42","reason":"glitch",
              "runs":1,"run_id":42,"account_id":null,"board":null,"replay":null}],"next":null}
            """);
        var page = Render<AdminBoards>();
        page.WaitForAssertion(() => Assert.Equal(2, page.FindAll("[data-test=modlog] tbody tr").Count));
        var log = page.FindAll("[data-test=modlog] tbody tr");
        Assert.Contains("Removed replay J2SN-SGUB", log[0].TextContent, StringComparison.Ordinal);
        Assert.Equal("-", log[0].QuerySelectorAll("td")[3].TextContent);
        Assert.Contains("Removed run 42", log[1].TextContent, StringComparison.Ordinal);
        Assert.Equal("1", log[1].QuerySelectorAll("td")[3].TextContent);
    }

    // ---- the client ----

    [Fact]
    public async Task The_client_reads_and_moderates_a_replay_by_its_code()
    {
        var (client, handler) = FakeHub.Client(r => FakeHub.Json(System.Net.HttpStatusCode.OK,
            r.Method == HttpMethod.Get ? $$"""{"replay":{{Replay("J2SNSGUB", "removed", removed: true)}}}"""
                : $$"""{"replay":{{Replay("J2SNSGUB", "ready")}},"changed":true}"""));

        var read = await client.GetReplayAsync("j2sn-sgub", Cancel);
        Assert.Equal("/i/v1/replays/j2sn-sgub", handler.Last!.RequestUri!.AbsolutePath);
        Assert.Equal(("removed", "ops", "asked by a rider"),
            (read.Value!.Replay.State, read.Value.Replay.Removed!.By, read.Value.Replay.Removed.Reason));

        var done = await client.ModerateReplayAsync("J2SNSGUB", false, new HubWrite(1030, "appeal", "web-1"), Cancel);
        Assert.Equal((HttpMethod.Post, "/i/v1/replays/J2SNSGUB/restore"),
            (handler.Last!.Method, handler.Last.RequestUri!.AbsolutePath));
        Assert.Equal("1030", handler.Last.Headers.GetValues("X-Actor").Single());
        Assert.True(done.Value!.Changed);
        Assert.Equal("ready", done.Value.Replay.State);
    }
}
