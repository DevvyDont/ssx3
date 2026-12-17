using Bunit;
using Ssx3Web.Components.Pages;
using Ssx3Web.Components.Pages.Leaderboards;
using Ssx3Web.Components.Pages.Riders;
using Ssx3Web.Components.Site;
using Xunit;
using static Ssx3Web.Components.Tests.FakeHub;

namespace Ssx3Web.Components.Tests;

/// <summary>
/// Round WB5a (WEB.md 4 "/leaderboards", 5 "Leaderboards", LEADERBOARDS.md 9): the boards: values and links, the
/// index's filters, a board's rows (ties, profile and race links, deleted riders, the 1v1 tag, your row), "Around you"
/// and the pager, a profile's bests, and home's highlights.
/// </summary>
public sealed class BoardsTests : HubTestContext
{
    private const string BoardsJson = """
        {"epoch":"alpha","epochs":[{"id":"alpha","label":"Alpha","started_at":"2026-12-10T15:00:00Z","ended_at":null,"current":true}],
         "boards":[
          {"id":"race-ara1","game":"ssx3","pack":-1,"location":0,"code":"ARA1","type":"race","peak":1,"event":"race",
           "event_name":"Race","format":"","title":"Snow Jam","name":"Snow Jam - Race","kind":"time_ms","better":"lower",
           "entries":30,"updated_at":"2026-12-10T15:20:31Z"},
          {"id":"bigair-aba1","game":"ssx3","pack":-1,"location":8,"code":"ABA1","type":"bigair","peak":1,"event":"bigair",
           "event_name":"Big Air","format":"jam","title":"Crow's Nest","name":"Crow's Nest - Big Air","kind":"score",
           "better":"higher","entries":2,"updated_at":"2026-12-11T09:00:00Z"},
          {"id":"race-cra3","game":"ssx3","pack":-1,"location":2,"code":"CRA3","type":"race","peak":2,"event":"race",
           "event_name":"Race","format":"","title":"Ruthless Ridge","name":"Ruthless Ridge - Race","kind":"time_ms",
           "better":"lower","entries":0,"updated_at":null}]}
        """;

    private static string Row(int rank, long runId, string name, long value, bool you = false, bool deleted = false,
        string format = "race") => $$"""
        {"rank":{{rank}},"run_id":{{runId}},"name":"{{name}}","deleted":{{(deleted ? "true" : "false")}},"character":4,
         "character_name":"Zoe","value":{{value}},"at":"2026-12-10T15:20:31Z","build":"0.6.1-alpha+aaa25bd6",
         "build_label":"ALPHA 0.6.1 (aaa25bd6)","epoch":"alpha","run_key":"race{{runId}}_1_20261210-151812","heat":1,
         "format":"{{format}}","you":{{(you ? "true" : "false")}}}
        """;

    private static string Board(string id, string name, string kind, int total, int offset, IEnumerable<string> rows,
        IEnumerable<string>? around = null, string? viewer = null) => $$"""
        {"board":{"id":"{{id}}","game":"ssx3","pack":-1,"location":0,"code":"ARA1","type":"race","peak":1,
          "event":"race","event_name":"Race","format":"","title":"Snow Jam","name":"{{name}}","kind":"{{kind}}",
          "better":"{{(kind == "time_ms" ? "lower" : "higher")}}","entries":{{total}},"updated_at":"2026-12-10T15:20:31Z"},
         "epoch":"alpha","total":{{total}},"offset":{{offset}},"limit":25,"rows":[{{string.Join(",", rows)}}],
         "around":{{(around is null ? "null" : "[" + string.Join(",", around) + "]")}},"viewer_row":{{viewer ?? "null"}}}
        """;

    [Fact]
    public void Values_tags_and_links_read_as_the_game_shows_them()
    {
        Assert.Equal("1:56.83", BoardText.Value("time_ms", 116830));
        Assert.Equal(Ssx3Web.Components.Hub.HubFormat.Score(48210), BoardText.Value("score", 48210));
        Assert.Equal("1v1", BoardText.Tag("showoff"));
        Assert.Null(BoardText.Tag("jam"));
        Assert.Null(BoardText.Tag(null));
        Assert.Equal("leaderboards/race-ara1", BoardText.Page("race-ara1"));
        Assert.Equal("leaderboards/race-ara1?epoch=preview&page=2", BoardText.Page("race-ara1", "preview", 2));
        Assert.Equal("leaderboards", BoardText.Index("ssx3", null, null, null));
        Assert.Equal("leaderboards?game=tricky&peak=2&type=bigair", BoardText.Index("tricky", 2, "bigair", null));
    }

    [Fact]
    public void The_index_groups_courses_by_peak_and_filters_by_link()
    {
        SignIn(1001, "Zephyr");
        UseHubPath("/i/v1/records", BoardsJson);
        var page = Render<LeaderboardsPage>();
        page.WaitForElement("#boards");

        // Round WLB: courses as tiles (LeaderboardIndexTests has the rest); this hub sends no top rows, so each
        // board with runs is read for its own (none answer here: no rows, every board reads "Unclaimed").
        Assert.Equal(["Snow Jam", "Crow's Nest"], page.FindAll("[data-test=peak-1] .tile__title").Select(n => n.TextContent));
        Assert.Equal("leaderboards/race-ara1", page.Find("[data-test=peak-1] a").GetAttribute("href"));
        Assert.Contains("Ruthless Ridge", page.Find("[data-test=peak-2]").TextContent, StringComparison.Ordinal);
        var chips = page.FindAll("[data-test=filters] .chip").Select(t => t.TextContent).ToList();
        Assert.Equal(["All peaks", "Peak 1", "Peak 2", "All events", "Race", "Big Air"], chips);   // one game, one epoch
    }

    [Fact]
    public void A_filter_shows_only_its_boards()
    {
        SignIn(1001, "Zephyr");
        UseHubPath("/i/v1/records", BoardsJson);
        NavigateTo("leaderboards?type=bigair");
        var page = Render<LeaderboardsPage>();
        page.WaitForElement("#boards");

        Assert.Equal(["Crow's Nest"], page.FindAll(".tile__title").Select(n => n.TextContent));
        Assert.Equal("page", page.FindAll(".chip").Single(t => t.TextContent == "Big Air").GetAttribute("aria-current"));
    }

    [Fact]
    public void A_board_lists_its_rows_with_links_ties_the_tag_and_your_row()
    {
        // Round WRP: places 1-3 on the podium, the table from 4th.
        SignIn(1001, "Zephyr");
        UseHubPath("/i/v1/records/race-ara1", Board("race-ara1", "Snow Jam - Race", "time_ms", 5, 0,
            [Row(1, 41, "Zephyr", 113333, you: true), Row(1, 42, "Kestrel", 113333, format: "showoff"),
             Row(3, 9, "Deleted rider", 126666, deleted: true), Row(4, 50, "Nimbus", 127000, format: "showoff"),
             Row(5, 8, "Deleted rider", 128000, deleted: true)], viewer: Row(1, 41, "Zephyr", 113333, you: true)));
        var page = Render<BoardPage>(p => p.Add(x => x.Board, "race-ara1"));

        var podium = page.FindAll("[data-test=podium-place]");
        Assert.Equal(["1", "1", "3"], podium.Select(r => r.QuerySelector(".hub-place")!.TextContent.Replace("Place ", "",
            StringComparison.Ordinal)));
        Assert.Contains("podium__step--you", podium[0].ClassName, StringComparison.Ordinal);
        Assert.Equal("riders/Zephyr", podium[0].QuerySelector(".podium__name a")!.GetAttribute("href"));
        Assert.Equal("events/race41_1_20261210-151812", podium[0].QuerySelector(".podium__value a")!.GetAttribute("href"));
        Assert.Equal("1v1", podium[1].QuerySelector(".hub-tag")!.TextContent);
        Assert.Null(podium[2].QuerySelector(".podium__name a"));

        var rows = page.FindAll("[data-test=places] tbody tr");
        Assert.Equal(["4", "5"], rows.Select(r => r.QuerySelector(".hub-place")!.TextContent.Replace("Place ", "",
            StringComparison.Ordinal)));
        Assert.Equal("riders/Nimbus", rows[0].QuerySelector(".bp-table__name a")!.GetAttribute("href"));
        Assert.Equal("events/race50_1_20261210-151812", rows[0].QuerySelector(".bp-table__value a")!.GetAttribute("href"));
        Assert.Equal("2:07.00", rows[0].QuerySelector(".bp-table__value")!.TextContent.Trim());
        Assert.Equal("1v1", rows[0].QuerySelector(".hub-tag")!.TextContent);
        Assert.Null(rows[1].QuerySelector(".hub-tag"));
        Assert.Null(rows[1].QuerySelector(".bp-table__name a"));                     // a deleted rider: no profile
        Assert.Equal("Zoe", rows[0].QuerySelector(".bp-col-char")!.TextContent);
        Assert.Equal("10 Dec 2026", rows[0].QuerySelector(".bp-col-date")!.TextContent);
        Assert.Empty(page.FindAll("[data-test=around]"));
        Assert.Empty(page.FindAll("[data-test=pager]"));
    }

    [Fact]
    public void Your_row_off_the_page_shows_around_you_and_the_pager_moves()
    {
        SignIn(1001, "Zephyr");
        NavigateTo("leaderboards/race-ara1?page=2");
        UseHubPath("/i/v1/records/race-ara1", Board("race-ara1", "Snow Jam - Race", "time_ms", 60, 25,
            [Row(26, 1, "Slope01", 120000)], around: [Row(1, 40, "Kestrel", 110000), Row(2, 41, "Zephyr", 113333, you: true)],
            viewer: Row(2, 41, "Zephyr", 113333, you: true)));
        var page = Render<BoardPage>(p => p.Add(x => x.Board, "race-ara1"));

        Assert.Equal(["Kestrel", "Zephyr"], page.FindAll("[data-test=around] .bp-table__name a").Select(n => n.TextContent));
        Assert.Contains("bp-row--you", page.FindAll("[data-test=around] tbody tr")[1].ClassName, StringComparison.Ordinal);
        Assert.Contains("your best is place 2 of 60", page.Find("[data-test=around] h2").TextContent, StringComparison.Ordinal);
        Assert.Contains("Page 2 of 3", page.Find("[data-test=pager]").TextContent, StringComparison.Ordinal);
        Assert.Equal(["leaderboards/race-ara1", "leaderboards/race-ara1", "leaderboards/race-ara1?page=2",
                      "leaderboards/race-ara1?page=3", "leaderboards/race-ara1?page=3"],
            page.FindAll("[data-test=pager] a").Select(a => a.GetAttribute("href")));   // Previous, 1, 2, 3, Next
        Assert.Empty(page.FindAll("[data-test=podium]"));                            // the podium is page 1's
    }

    [Fact]
    public void A_board_id_the_hub_would_refuse_never_reaches_it()
    {
        SignIn(1001, "Zephyr");
        Render<BoardPage>(p => p.Add(x => x.Board, "../accounts/1001"));
        Assert.Empty(Requests);
    }

    [Fact]
    public void A_profile_lists_its_bests_with_their_boards()
    {
        SignIn(1030, "Slope23");
        UseHubPath("/i/v1/accounts/by-name/Zephyr", """{"status":"ok","id":1001,"name":"Zephyr"}""");
        UseHubPath("/i/v1/accounts/1001", """
            {"account":{"id":1001,"name":"Zephyr","name_set":true,"provider":"discord","created_at":"2026-12-01T10:01:00Z",
             "invite":"fixture","banned":false,"ban_reason":"","lobby":null,"racing":false,"signed_in":false,"build":"",
             "build_label":"","name_changed_at":null,"name_cooldown_until":null,"families":[]}}
            """);
        UseHubPath("/i/v1/races", """{"items":[],"next":null}""");
        UseHubPath("/i/v1/accounts/1001/records", """
            {"epoch":"alpha","bests":[
              {"rank":2,"run_id":41,"name":"Zephyr","deleted":false,"character":4,"character_name":"Zoe","value":9683,
               "at":"2026-12-11T15:20:31Z","build":"b","build_label":"ALPHA 0.6.2 (b)","epoch":"alpha",
               "run_key":"race3_37403_20261211-151812","heat":1,"you":false,"board":"slopestyle-dss2",
               "board_name":"Style Mile - Slopestyle","kind":"score","entries":5,"format":"showoff"}]}
            """);
        var page = Render<RiderPage>(p => p.Add(x => x.Name, "Zephyr"));

        var best = page.Find("[data-test=bests] .hub-row");
        Assert.Equal("leaderboards/slopestyle-dss2", best.QuerySelector(".hub-row__name a")!.GetAttribute("href"));
        Assert.Contains("#2 of 5", best.TextContent, StringComparison.Ordinal);
        Assert.Equal("1v1", best.QuerySelector(".hub-tag")!.TextContent);
        Assert.Equal("events/race3_37403_20261211-151812", best.QuerySelector(".hub-row__value a")!.GetAttribute("href"));
    }

    [Fact]
    public void Home_highlights_the_boards_changed_last()
    {
        SignIn(1001, "Zephyr");
        UseHub(StatusJson);
        UseHubPath("/i/v1/races", """{"items":[],"next":null}""");
        UseHubPath("/i/v1/records", BoardsJson);
        UseHubPath("/i/v1/records/race-ara1", Board("race-ara1", "Snow Jam - Race", "time_ms", 30, 0,
            [Row(1, 41, "Zephyr", 113333, you: true)]));
        UseHubPath("/i/v1/records/bigair-aba1", Board("bigair-aba1", "Crow's Nest - Big Air", "score", 2, 0,
            [Row(1, 50, "Kestrel", 41000)]));
        var home = Render<Home>();

        // Round WHB: the tiles (HomeTests has the rest).
        var tiles = home.FindAll("[data-test=tile]");
        Assert.Equal(["Crow's Nest", "Snow Jam"], tiles.Select(t => t.QuerySelector("h4")!.TextContent));
        Assert.Equal(["leaderboards/bigair-aba1", "leaderboards/race-ara1"],
            tiles.Select(t => t.QuerySelector("a")!.GetAttribute("href")));
        Assert.Equal("You", tiles[1].QuerySelector(".home-rec__who .hub-badge--you")!.TextContent);
    }

    [Fact]
    public void Home_shows_no_boards_to_a_guest_while_the_site_isnt_public()
    {
        UseHub(StatusJson);
        UseHubPath("/i/v1/records", BoardsJson);
        Assert.Empty(Render<Home>().FindAll("[data-test=highlights]"));
    }
}
