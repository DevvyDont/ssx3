using Bunit;
using Ssx3Web.Components.Pages.Leaderboards;
using Ssx3Web.Components.Site;
using Ssx3Web.Hub;
using Ssx3Web.Shots;
using Xunit;

namespace Ssx3Web.Components.Tests;

/// <summary>
/// Round WRP (WEB.md 6.10): a board's page in the leaderboards' "Track Select" style: the header (the box's picture
/// or the art, the record and its lead, "New record", the switch on a course with two boards, the season), the podium
/// (places 1-3, open places, the table from 4th), the empty board, the numbered pages, and the way back with the
/// filters it came from. The test clock reads 2026-12-10 12:00 UTC.
/// </summary>
public sealed class BoardPageTests : HubTestContext
{
    private static string Row(int rank, long runId, string name, long value, string at = "2026-12-10T09:00:00Z",
        bool you = false, bool deleted = false, string format = "race", string character = "Zoe") => $$"""
        {"rank":{{rank}},"run_id":{{runId}},"name":"{{name}}","deleted":{{(deleted ? "true" : "false")}},"character":4,
         "character_name":"{{character}}","value":{{value}},"at":"{{at}}","build":"0.8.0-alpha+783b1b9a",
         "build_label":"ALPHA 0.8.0 (783b1b9a)","epoch":"alpha","run_key":"race{{runId}}_1_20261210-090000","heat":1,
         "format":"{{format}}","you":{{(you ? "true" : "false")}}}
        """;

    private static string Board(string id, string code, string type, string eventKind, string eventName, string title,
        string kind, int entries) => $$"""
        {"id":"{{id}}","game":"ssx3","pack":-1,"location":14,"code":"{{code}}","type":"{{type}}","peak":1,
         "event":"{{eventKind}}","event_name":"{{eventName}}","format":"{{(kind == "score" ? "jam" : "")}}",
         "title":"{{title}}","name":"{{title}} - {{eventName}}","kind":"{{kind}}",
         "better":"{{(kind == "score" ? "higher" : "lower")}}","entries":{{entries}},"updated_at":null}
        """;

    private static readonly string SnowJam =
        Board("race-ara1", "ARA1", "race", "race", "Race", "Snow Jam", "time_ms", 5);

    private static string Page(string board, int total, int offset, IEnumerable<string> rows, string epoch = "alpha") =>
        $$"""
        {"board":{{board}},"epoch":"{{epoch}}","total":{{total}},"offset":{{offset}},"limit":25,
         "rows":[{{string.Join(",", rows)}}],"around":null,"viewer_row":null}
        """;

    private static string List(string epochs, params string[] boards) => $$"""
        {"epoch":"alpha","epochs":[{{epochs}}],"boards":[{{string.Join(",", boards)}}]}
        """;

    private const string Alpha = """
        {"id":"alpha","label":"Alpha","started_at":"2026-12-05T15:00:00Z","ended_at":null,"current":true}
        """;

    private const string Preview = """
        {"id":"preview","label":"Preview","started_at":"2026-12-01T15:00:00Z","ended_at":"2026-12-05T15:00:00Z",
         "current":false}
        """;

    private static readonly string[] Five =
    [
        Row(1, 41, "Zephyr", 113333), Row(2, 42, "Kestrel", 115000, at: "2026-12-08T09:00:00Z", character: "Psymon"),
        Row(3, 9, "Deleted rider", 126666, deleted: true), Row(4, 50, "Nimbus", 127000), Row(5, 51, "Glacier", 128000),
    ];

    private IRenderedComponent<BoardPage> Open(string id, string? address = null)
    {
        SignIn(1001, "Zephyr");
        if (address is not null)
        {
            NavigateTo(address);
        }
        return Render<BoardPage>(p => p.Add(x => x.Board, id));
    }

    [Fact]
    public void The_header_has_the_box_picture_the_record_its_lead_and_its_race()
    {
        var root = Directory.CreateTempSubdirectory("ssx3shots").FullName;
        try
        {
            const string set = "20261215-120000-0123abcd";
            var dir = Directory.CreateDirectory(Path.Combine(root, set)).FullName;
            foreach (var w in TrackShots.Widths)
            {
                File.WriteAllBytes(Path.Combine(dir, $"ssx3-snow-jam-{w}.webp"), [1, 2, 3]);
            }
            Directory.CreateSymbolicLink(Path.Combine(root, "current"), set);
            Configuration["Site:ShotsPath"] = root;
            UseHubPath("/i/v1/records/race-ara1", Page(SnowJam, 5, 0, Five));
            var head = Open("race-ara1").Find("[data-test=board-head]");

            var pics = head.QuerySelectorAll("img");
            Assert.Equal(["photo", "photo"], pics.Select(i => i.GetAttribute("data-shot")));
            Assert.Equal($"shots/{set}/ssx3-snow-jam-960.webp", pics[1].GetAttribute("src"));
            Assert.Null(pics[1].GetAttribute("loading"));                          // above the fold: at once
            Assert.Equal("", pics[1].GetAttribute("alt"));
            Assert.Equal("Snow Jam", head.QuerySelector("h2")!.TextContent);
            Assert.Equal("SSX 3 · Peak 1", head.QuerySelector(".hero__where")!.TextContent);
            Assert.Equal("Race · Best time", head.QuerySelector(".hero__type")!.TextContent.Trim());
            Assert.Equal("New record", head.QuerySelector(".hub-badge")!.TextContent);      // 3 h old
            Assert.Equal("1:53.33", head.QuerySelector("[data-test=record]")!.TextContent.Trim());
            Assert.Equal("riders/Zephyr", head.QuerySelector(".hero__name a")!.GetAttribute("href"));
            Assert.Equal("Zoe", head.QuerySelector(".lb-char")!.TextContent);
            Assert.Equal("0:01.66 ahead of Kestrel · 3 h ago", head.QuerySelector(".hero__lead")!.TextContent);
            Assert.Equal("events/race41_1_20261210-090000",
                head.QuerySelector(".hero__actions a")!.GetAttribute("href"));
            Assert.Equal("5 riders on this board · fastest first", head.QuerySelector(".hero__meta")!.TextContent);
            Assert.Null(head.QuerySelector("[data-test=switch]"));                  // one board on Snow Jam
        }
        finally
        {
            Directory.Delete(root, recursive: true);
        }
    }

    [Fact]
    public void Without_a_box_picture_the_header_shows_the_art_and_an_old_record_isnt_new()
    {
        UseHubPath("/i/v1/records/race-ara1", Page(SnowJam, 1, 0,
            [Row(1, 41, "Zephyr", 113333, at: "2026-12-07T09:00:00Z")]));
        var head = Open("race-ara1").Find("[data-test=board-head]");

        Assert.Equal(["art", "art"], head.QuerySelectorAll("img").Select(i => i.GetAttribute("data-shot")));
        Assert.Equal("art/tracks/snow-jam.svg", head.QuerySelector(".hero__pic")!.GetAttribute("src"));
        Assert.Null(head.QuerySelector(".hub-badge"));
        Assert.Equal("3 days ago", head.QuerySelector(".hero__lead")!.TextContent);   // no second: no lead
        Assert.Equal("1 rider on this board · fastest first", head.QuerySelector(".hero__meta")!.TextContent);
    }

    [Fact]
    public void A_course_with_two_boards_switches_between_them_keeping_the_filters()
    {
        var race = Board("race-abc1", "ABC1", "backcountry", "race", "Race", "Happiness", "time_ms", 1);
        var jam = Board("bcjam-abc1", "ABC1", "backcountry", "bcjam", "Backcountry", "Happiness", "score", 0);
        UseHubPath("/i/v1/records", List(Alpha, SnowJam, race, jam));
        UseHubPath("/i/v1/records/bcjam-abc1", Page(jam, 0, 0, []));
        var page = Open("bcjam-abc1", "leaderboards/bcjam-abc1?peak=1&type=backcountry&game=nope");

        var chips = page.FindAll("[data-test=switch] a");
        Assert.Equal(["Race", "Freestyle"], chips.Select(a => a.TextContent));          // round WT: the modes
        Assert.Equal(["leaderboards/race-abc1?peak=1&type=backcountry",
                      "leaderboards/bcjam-abc1?peak=1&type=backcountry"], chips.Select(a => a.GetAttribute("href")));
        Assert.Equal([null, "page"], chips.Select(a => a.GetAttribute("aria-current")));
        Assert.Equal("Happiness's boards", page.Find("[data-test=switch]").GetAttribute("aria-label"));
        Assert.Equal("leaderboards?peak=1&type=backcountry#tile-ssx3-happiness",       // an unknown game reads as none
            page.Find(".bp-back__link").GetAttribute("href"));
        Assert.Equal("Freestyle · High score", page.Find(".hero__type").TextContent.Trim());
        Assert.Empty(page.FindAll("[data-test=seasons]"));                           // one epoch
    }

    [Fact]
    public void The_podium_holds_places_1_to_3_and_the_table_goes_on_from_4th()
    {
        UseHubPath("/i/v1/records/race-ara1", Page(SnowJam, 5, 0,
            [Row(1, 41, "Zephyr", 113333), Row(1, 42, "Kestrel", 113333, you: true), .. Five.Skip(2)]));
        var page = Open("race-ara1");

        var steps = page.FindAll("[data-test=podium-place]");
        Assert.Equal(["Zephyr", "Kestrel", "Deleted rider"], steps.Select(s => s.QuerySelector(".podium__name")!.TextContent));
        Assert.Equal(["podium__step--1", "podium__step--2", "podium__step--3"],
            steps.Select(s => s.ClassList.Single(c => c.StartsWith("podium__step--", StringComparison.Ordinal)
                && c.Length == "podium__step--1".Length && char.IsDigit(c[^1]))));
        Assert.Contains("podium__step--r1", steps[1].ClassName, StringComparison.Ordinal);   // a tie at 1: gold twice
        Assert.Contains("podium__step--you", steps[1].ClassName, StringComparison.Ordinal);
        Assert.NotNull(steps[1].QuerySelector(".hub-badge--you"));
        Assert.Equal(["Record · 3 h ago", "Tied · 3 h ago", "+0:13.33 · 3 h ago"],
            steps.Select(s => s.QuerySelector(".podium__meta")!.TextContent));
        Assert.Null(steps[2].QuerySelector(".podium__name a"));                      // a deleted rider: no profile
        Assert.Equal("1:53.33: the event", steps[0].QuerySelector(".podium__value a")!.GetAttribute("aria-label"));
        Assert.Empty(page.FindAll("[data-test=podium-open]"));

        Assert.Equal("Places 4 to 5 of 5", page.Find("#places-title").TextContent);
        Assert.Equal("Snow Jam - Race, places 4 to 5 of 5", page.Find("[data-test=places] caption").TextContent);
        Assert.Equal(["Nimbus", "Glacier"], page.FindAll("[data-test=places] .bp-table__name a").Select(a => a.TextContent));
        Assert.Equal(["Place", "Rider", "Character", "Time", "Date"],
            page.FindAll("[data-test=places] thead th").Select(t => t.TextContent));
    }

    [Fact]
    public void A_score_board_with_one_rider_leaves_second_and_third_open()
    {
        var crows = Board("bigair-aba1", "ABA1", "bigair", "bigair", "Big Air", "Crow's Nest", "score", 1);
        UseHubPath("/i/v1/records/bigair-aba1", Page(crows, 1, 0, [Row(1, 50, "Glacier", 48210, format: "showoff")]));
        var page = Open("bigair-aba1");

        Assert.Equal("48,210pts", page.Find("[data-test=record]").TextContent.Replace(" ", "", StringComparison.Ordinal)
            .Replace("\n", "", StringComparison.Ordinal));
        Assert.Equal("1v1", page.Find("[data-test=board-head] .hub-tag").TextContent);
        Assert.Single(page.FindAll("[data-test=podium-place]"));
        Assert.Equal(["Second place is open.", "Third place is open."],
            page.FindAll("[data-test=podium-open] .podium__invite").Select(p => p.TextContent));
        Assert.Empty(page.FindAll("[data-test=board]"));                             // every row is on the podium
        Assert.Equal("Big Air · High score", page.Find(".hero__type").TextContent.Trim());
    }

    [Fact]
    public void An_empty_board_is_unclaimed_with_an_invitation()
    {
        UseHubPath("/i/v1/records/race-ara1", Page(SnowJam, 0, 0, []));
        var page = Open("race-ara1");

        Assert.Equal("Unclaimed", page.Find("[data-test=unclaimed]").TextContent);
        Assert.Contains("Ride it first and the record is yours.", page.Find(".bp-invite").TextContent,
            StringComparison.Ordinal);
        Assert.Null(page.Find("[data-test=board-head]").QuerySelector(".hero__actions a"));    // no race to open
        Assert.Equal("0 riders on this board · fastest first", page.Find(".hero__meta").TextContent);
        Assert.Empty(page.FindAll("[data-test=podium]"));
        Assert.Empty(page.FindAll("[data-test=board]"));                             // the header says it all
        Assert.Equal("leaderboards#tile-ssx3-snow-jam", page.Find(".bp-back__link").GetAttribute("href"));
    }

    [Fact]
    public void A_later_page_has_numbered_links_and_its_header_keeps_the_record()
    {
        UseHubPath("/i/v1/records/race-ara1", Page(SnowJam, 290, 25,
            Enumerable.Range(26, 25).Select(n => Row(n, 100 + n, $"Slope{n:00}", 120000 + n * 100)), epoch: "preview"));
        UseHubPath("/i/v1/records/race-ara1?epoch=preview&page=1&limit=3", Page(SnowJam, 290, 0, Five.Take(3),
            epoch: "preview"));
        UseHubPath("/i/v1/records", List(Alpha + "," + Preview, SnowJam));
        var page = Open("race-ara1", "leaderboards/race-ara1?page=2&epoch=preview&game=tricky");

        Assert.Equal("1:53.33", page.Find("[data-test=record]").TextContent.Trim());     // from the first page's read
        Assert.Equal("0:01.66 ahead of Kestrel · 3 h ago", page.Find(".hero__lead").TextContent);
        Assert.Equal("SSX 3 · Peak 1 · Preview", page.Find(".hero__where").TextContent);
        Assert.Empty(page.FindAll("[data-test=podium]"));
        Assert.Equal("Places 26 to 50 of 290", page.Find("#places-title").TextContent);
        Assert.Equal(25, page.FindAll("[data-test=places] tbody tr").Count);

        var pager = page.Find("[data-test=pager]");
        Assert.Equal("Page 2 of 12", pager.QuerySelector(".bp-pager__where")!.TextContent);
        var links = pager.QuerySelectorAll("li");
        Assert.Equal(["Previous", "Page 1", "Page 2", "Page 3", "\u2026", "Page 12", "Next"],
            links.Select(l => l.TextContent.Trim()));
        Assert.Equal("page", pager.QuerySelectorAll("a").Single(a => a.TextContent == "Page 2").GetAttribute("aria-current"));
        const string from = "epoch=preview&game=tricky";
        Assert.Equal([$"leaderboards/race-ara1?{from}", $"leaderboards/race-ara1?{from}",
                      $"leaderboards/race-ara1?epoch=preview&page=2&game=tricky",
                      $"leaderboards/race-ara1?epoch=preview&page=3&game=tricky",
                      $"leaderboards/race-ara1?epoch=preview&page=12&game=tricky",
                      $"leaderboards/race-ara1?epoch=preview&page=3&game=tricky"],
            pager.QuerySelectorAll("a").Select(a => a.GetAttribute("href")));
        Assert.Equal("leaderboards?game=tricky&epoch=preview", page.Find(".bp-back__link").GetAttribute("href"));

        var seasons = page.FindAll("[data-test=seasons] a");                        // the newest first
        Assert.Equal(["Alpha", "Preview"], seasons.Select(a => a.TextContent));
        Assert.Equal(["leaderboards/race-ara1?game=tricky", "leaderboards/race-ara1?epoch=preview&game=tricky"],
            seasons.Select(a => a.GetAttribute("href")));
        Assert.Equal([null, "page"], seasons.Select(a => a.GetAttribute("aria-current")));
    }

    [Fact]
    public void A_page_past_the_last_says_so_and_offers_the_pages()
    {
        UseHubPath("/i/v1/records/race-ara1", Page(SnowJam, 30, 100, []));
        var page = Open("race-ara1", "leaderboards/race-ara1?page=5");
        Assert.Contains("No rows on this page.", page.Find("[data-test=board]").TextContent, StringComparison.Ordinal);
        Assert.Equal(["leaderboards/race-ara1?page=2", "leaderboards/race-ara1", "leaderboards/race-ara1?page=2"],
            page.FindAll("[data-test=pager] a").Select(a => a.GetAttribute("href")));   // Previous (the last), 1, 2
        Assert.Empty(page.FindAll("[data-test=board-head] [data-test=record]"));    // the first page didn't answer
        Assert.Empty(page.FindAll("[data-test=unclaimed]"));                         // but the board has runs
    }

    [Fact]
    public void The_words_and_links_of_the_board_page()
    {
        Assert.Equal([1, 2, 3, 4, 5, 6, 7], BoardView.Window(4, 7).Select(n => n!.Value));
        Assert.Equal([1, 2, 3, null, 12], BoardView.Window(2, 12));
        Assert.Equal([1, null, 5, 6, 7, null, 12], BoardView.Window(6, 12));
        Assert.Equal([1, 2, 3, 4, null, 12], BoardView.Window(3, 12));                // one page skipped is shown
        Assert.Equal([1, null, 11, 12], BoardView.Window(12, 12));
        Assert.Equal("+0:01.66", BoardView.Gap("time_ms", 113333, 115000));
        Assert.Equal("Tied", BoardView.Gap("time_ms", 113333, 113333));
        Assert.Equal(Ssx3Web.Components.Hub.HubFormat.Score(3830) + " behind", BoardView.Gap("score", 52040, 48210));
        Assert.Equal(new BoardFrom("tricky", 2, "race"), BoardFrom.Read("tricky", 2, "race"));
        Assert.Equal(BoardFrom.None, BoardFrom.Read("ontour", 4, "halfpipe"));
        var pack = new HubBoard("race-tricky-3f9a1c2b7d10", "tricky", 1, 22, "", "", null, "race", "Race", "",
            "Garibaldi", "Garibaldi - Race", "time_ms", "lower", 3, null, true, "3f9a1c2b7d10");
        Assert.Equal("leaderboards/race-tricky-3f9a1c2b7d10?type=race",
            BoardText.Page(pack, null, new BoardFrom("tricky", null, "race")));          // its own game goes unsaid
        Assert.Equal("leaderboards?game=tricky&type=race#tile-tricky-garibaldi",
            BoardView.Back(pack, new BoardFrom(null, null, "race"), null));
        Assert.Equal("SSX Tricky · Track Packs", BoardView.Where(BoardView.Track(pack)));
        var marathon = pack with { Game = "ssx3", Pack = -1, Type = "marathon", Peak = 1, Title = "Peak 1" };
        Assert.Equal("SSX 3", BoardView.Where(BoardView.Track(marathon)));             // its title names the peak
        Assert.Equal([pack], BoardView.Siblings(pack, null));
    }
}
