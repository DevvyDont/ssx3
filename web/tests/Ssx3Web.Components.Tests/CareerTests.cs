using System.Net;
using Bunit;
using Ssx3Web.Components.Pages.Leaderboards;
using Ssx3Web.Components.Site;
using Xunit;

namespace Ssx3Web.Components.Tests;

/// <summary>
/// Round K8 (HUB.md 77): online Conquer the Mountain on the leaderboards: a career run's tag on a board's rows
/// ("Career", "Co-op"; none without `career`, the Showoff's "1v1" kept), the career progress boards' pages (the list
/// with each board's first rows, one board with its values and "Around you"), the leaderboards' link to them only while
/// the hub answers, and both pages not found on a hub without online CTM (404).
/// </summary>
public sealed class CareerTests : HubTestContext
{
    private static string Row(int rank, string name, long value, string? career, string format = "race",
        bool you = false) => $$"""
        {"rank":{{rank}},"run_id":{{rank + 40}},"name":"{{name}}","deleted":false,"character":4,"character_name":"Zoe",
         "value":{{value}},"at":"2026-12-10T09:00:00Z","build":"0.9.9-alpha+0123abcd","build_label":"ALPHA 0.9.9",
         "epoch":"alpha","run_key":"race{{rank}}_1_20261210-090000","heat":1,"format":"{{format}}",
         "you":{{(you ? "true" : "false")}}{{(career is null ? "" : $",\"career\":\"{career}\"")}}}
        """;

    private const string SnowJam = """
        {"id":"race-ara1","game":"ssx3","pack":-1,"location":0,"code":"ARA1","type":"race","peak":1,"event":"race",
         "event_name":"Race","format":"","title":"Snow Jam","name":"Snow Jam - Race","kind":"time_ms",
         "better":"lower","entries":5,"updated_at":null}
        """;

    private static string ProgressRow(int rank, string name, long value, bool you = false) => $$"""
        {"rank":{{rank}},"name":"{{name}}","deleted":false,"value":{{value}},
         "at":"2026-12-09T10:00:00Z","you":{{(you ? "true" : "false")}}}
        """;

    private static string ProgressBoard(string id, string name, string kind, string of, int entries, string? top) =>
        $$"""
        {"id":"{{id}}","name":"{{name}}","kind":"{{kind}}","better":"higher","of":{{of}},"entries":{{entries}},
         "updated_at":"2026-12-09T10:00:00Z"{{(top is null ? "" : $",\"top\":[{top}]")}}}
        """;

    private static readonly string Medals = ProgressBoard("medals", "Medal points", "points", "104", 2, null);

    private static string ProgressList() => $$"""
        {"boards":[{{ProgressBoard("medals", "Medal points", "points", "104", 2,
            ProgressRow(1, "Kestrel", 52) + "," + ProgressRow(2, "Zephyr", 9, you: true))}},
         {{ProgressBoard("completion", "Completion", "percent", "100", 1, ProgressRow(1, "Kestrel", 37))}},
         {{ProgressBoard("collectibles", "Collectibles", "count", "null", 0, "")}},
         {{ProgressBoard("big-challenges", "Big Challenges", "count", "84", 0, "")}}]}
        """;

    [Fact]
    public void The_tag_reads_career_then_the_format()
    {
        Assert.Equal("Career", BoardText.Tag("race", "solo"));
        Assert.Equal("Co-op", BoardText.Tag("race", "coop"));
        Assert.Equal("1v1", BoardText.Tag("showoff", null));
        Assert.Null(BoardText.Tag("race", null));
        Assert.Null(BoardText.Tag("race"));
    }

    [Fact]
    public void A_boards_career_runs_carry_their_tags()
    {
        UseHubPath("/i/v1/records/race-ara1", $$"""
            {"board":{{SnowJam}},"epoch":"alpha","total":5,"offset":0,"limit":25,"rows":[{{Row(1, "Zephyr", 113333, "solo")}},
             {{Row(2, "Kestrel", 115000, null)}},{{Row(3, "Nimbus", 116000, "coop")}},{{Row(4, "Glacier", 117000, null)}},
             {{Row(5, "Hailstorm", 118000, "solo")}}],"around":null,"viewer_row":null}
            """);
        SignIn(1001, "Zephyr");
        var page = Render<BoardPage>(p => p.Add(x => x.Board, "race-ara1"));
        page.WaitForElement("[data-test=places]");
        Assert.Equal("Career", page.Find("[data-test=board-head] .hub-tag").TextContent);
        var tags = page.FindAll("[data-test=places] tr.bp-row").Select(r => r.QuerySelector(".hub-tag")?.TextContent);
        Assert.Equal([null, "Career"], tags);                       // places 4 and 5 (1-3: the podium)
        Assert.Equal(["Career", null, "Co-op"],
            page.FindAll("[data-test=podium-place]").Select(p => p.QuerySelector(".hub-tag")?.TextContent));
    }

    [Fact]
    public void The_leaderboards_link_the_progress_boards_only_while_the_hub_has_them()
    {
        UseHubPath("/i/v1/records", $$"""{"epoch":"alpha","epochs":[],"boards":[{{SnowJam}}]}""");
        UseHubPath("/i/v1/progress", """{"error":"not_found","message":"No call."}""", HttpStatusCode.NotFound);
        SignIn(1001, "Zephyr");
        var without = Render<LeaderboardsPage>();
        without.WaitForElement("#boards");
        Assert.Empty(without.FindAll("[data-test=career-link]"));

        UseHubPath("/i/v1/progress", ProgressList(), HttpStatusCode.OK);
        var with = Render<LeaderboardsPage>();
        with.WaitForElement("#boards");
        Assert.Equal("leaderboards/career", with.Find("[data-test=career-link] a").GetAttribute("href"));
    }

    [Fact]
    public void The_progress_list_shows_each_board_with_its_first_riders()
    {
        UseHubPath("/i/v1/progress", ProgressList());
        SignIn(1001, "Zephyr");
        var page = Render<CareerPage>();
        page.WaitForElement("[data-test=progress-medals]");
        var medals = page.Find("[data-test=progress-medals]");
        Assert.Equal("/leaderboards/career/medals", medals.QuerySelector("h2 a")!.GetAttribute("href"));
        Assert.Equal(["52 of 104", "9 of 104"], medals.QuerySelectorAll("[data-test=value]").Select(v => v.TextContent));
        Assert.Contains("bp-row--you", medals.QuerySelectorAll("tr.bp-row")[1].ClassName, StringComparison.Ordinal);
        Assert.Equal(["Place", "Rider", "Medal points", "Date"],         // (round K18: one career, no character)
            medals.QuerySelectorAll("thead th").Select(h => h.TextContent));
        Assert.Equal("37%", page.Find("[data-test=progress-completion] [data-test=value]").TextContent);
        Assert.Contains("No careers on this board yet.", page.Find("[data-test=progress-collectibles]").TextContent,
            StringComparison.Ordinal);
        Assert.Equal(["/i/v1/progress?top=3"], Requests.Select(r => r.Path));
    }

    [Fact]
    public void A_progress_board_pages_its_rows_and_shows_the_viewer_around_them()
    {
        UseHubPath("/i/v1/progress/medals", $$"""
            {"board":{{Medals}},"total":30,"offset":0,"limit":25,"rows":[{{ProgressRow(1, "Kestrel", 52)}},
             {{ProgressRow(1, "Nimbus", 52)}}],"around":[{{ProgressRow(26, "Glacier", 4)}},{{ProgressRow(27, "Zephyr", 3, you: true)}}],
             "viewer_row":{{ProgressRow(27, "Zephyr", 3, you: true)}}}
            """);
        SignIn(1001, "Zephyr");
        var page = Render<CareerPage>(p => p.Add(x => x.Board, "medals"));
        page.WaitForElement("[data-test=places]");
        Assert.Equal("Places 1 to 2 of 30", page.Find("#places-title").TextContent);
        Assert.Equal(["Place 1", "Place 1"], page.FindAll("[data-test=places] .bp-table__place").Skip(1)
            .Select(c => c.TextContent.Trim()));
        Assert.Contains("place 27 of 30", page.Find("[data-test=around]").TextContent, StringComparison.Ordinal);
        Assert.Equal("/i/v1/progress/medals?page=1&limit=25&viewer=1001&around=1001", Requests.Single().Path);
    }

    [Fact]
    public void Without_online_ctm_the_progress_pages_are_not_there()
    {
        UseHubPath("/i/v1/progress", """{"error":"not_found","message":"No call."}""", HttpStatusCode.NotFound);
        UseHubPath("/i/v1/progress/medals", """{"error":"not_found","message":"No call."}""", HttpStatusCode.NotFound);
        SignIn(1001, "Zephyr");
        var list = Render<CareerPage>();
        var board = Render<CareerPage>(p => p.Add(x => x.Board, "medals"));
        list.WaitForAssertion(() => Assert.Equal(2, Requests.Count));
        Assert.Empty(list.FindAll("[data-test^=progress-]"));
        Assert.Empty(board.FindAll("[data-test=board]"));
        Assert.DoesNotContain("couldn't be read", list.Markup, StringComparison.Ordinal);
    }
}
