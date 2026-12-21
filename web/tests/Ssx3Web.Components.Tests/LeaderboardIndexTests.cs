using Bunit;
using Microsoft.Extensions.Configuration;
using Microsoft.Extensions.Logging.Abstractions;
using Ssx3Web.Components.Pages.Leaderboards;
using Ssx3Web.Components.Site;
using Ssx3Web.Shots;
using Xunit;

namespace Ssx3Web.Components.Tests;

/// <summary>
/// Round WLB (WEB.md 5 "Leaderboards" as built in WLB; review/lbd/C): the leaderboards' index as the track browser:
/// the hero (the newest record), the latest records, the course tiles with each board's top 3 (two boards side by
/// side, "Unclaimed" for an empty board, "New record" under a day old, the touch screens' "Top 3"), the filters as
/// links, the empty filter, a hub before WLB (each board read for its top 3), and the box's pictures with the art as
/// the fallback. The test clock reads 2026-12-10 12:00 UTC.
/// </summary>
public sealed class LeaderboardIndexTests : HubTestContext
{
    private static string Row(int rank, long runId, string name, long value, string at, bool deleted = false,
        string format = "race", string character = "Zoe") => $$"""
        {"rank":{{rank}},"run_id":{{runId}},"name":"{{name}}","deleted":{{(deleted ? "true" : "false")}},"character":4,
         "character_name":"{{character}}","value":{{value}},"at":"{{at}}","build":"0.8.0-alpha+783b1b9a",
         "build_label":"ALPHA 0.8.0 (783b1b9a)","epoch":"alpha","run_key":"race{{runId}}_1_20261210-151812","heat":1,
         "format":"{{format}}","you":false}
        """;

    private static string Board(string id, string code, string type, int peak, string eventKind, string eventName,
        string title, string kind, int entries, string? updated, string[]? top) => $$"""
        {"id":"{{id}}","game":"ssx3","pack":-1,"location":0,"code":"{{code}}","type":"{{type}}","peak":{{peak}},
         "event":"{{eventKind}}","event_name":"{{eventName}}","format":"{{(kind == "score" ? "jam" : "")}}",
         "title":"{{title}}","name":"{{title}} - {{eventName}}","kind":"{{kind}}",
         "better":"{{(kind == "score" ? "higher" : "lower")}}","entries":{{entries}},
         "updated_at":{{(updated is null ? "null" : "\"" + updated + "\"")}}{{(top is null ? "" : ",\"top\":[" + string.Join(",", top) + "]")}}}
        """;

    private static readonly string[] SnowJam =
    [
        Row(1, 41, "Zephyr", 113333, "2026-12-10T09:00:00Z"),
        Row(2, 42, "Kestrel", 115000, "2026-12-09T09:00:00Z", character: "Psymon"),
        Row(3, 9, "Deleted rider", 126666, "2026-12-08T09:00:00Z", deleted: true),
    ];

    private static readonly string[] CrowsNest = [Row(1, 50, "Glacier", 48210, "2026-12-08T10:00:00Z", format: "jam")];

    private static readonly string[] Happiness = [Row(1, 60, "Kestrel", 196200, "2026-12-09T08:00:00Z")];

    /// <summary>Five boards, four courses: Snow Jam's record is 3 h old (new), Crow's Nest has one rider, Happiness has
    /// a Race board with a run and an empty Backcountry board, Ruthless Ridge (Peak 2) none. With
    /// <paramref name="tops"/>, the list carries each board's top 3 (a hub since WLB).</summary>
    private static string BoardsJson(bool tops = true) => $$"""
        {"epoch":"alpha","epochs":[{"id":"alpha","label":"Alpha","started_at":"2026-12-01T15:00:00Z","ended_at":null,"current":true}],
         "boards":[
          {{Board("race-ara1", "ARA1", "race", 1, "race", "Race", "Snow Jam", "time_ms", 30, "2026-12-10T09:00:00Z", tops ? SnowJam : null)}},
          {{Board("bigair-aba1", "ABA1", "bigair", 1, "bigair", "Big Air", "Crow's Nest", "score", 1, "2026-12-08T10:00:00Z", tops ? CrowsNest : null)}},
          {{Board("race-abc1", "ABC1", "backcountry", 1, "race", "Race", "Happiness", "time_ms", 1, "2026-12-09T08:00:00Z", tops ? Happiness : null)}},
          {{Board("bcjam-abc1", "ABC1", "backcountry", 1, "bcjam", "Backcountry", "Happiness", "score", 0, null, tops ? [] : null)}},
          {{Board("race-cra3", "CRA3", "race", 2, "race", "Race", "Ruthless Ridge", "time_ms", 0, null, tops ? [] : null)}}]}
        """;

    private static string Page(string id, string[] rows) => $$"""
        {"board":{{Board(id, "ARA1", "race", 1, "race", "Race", "Snow Jam", "time_ms", rows.Length, "2026-12-10T09:00:00Z", null)}},
         "epoch":"alpha","total":{{rows.Length}},"offset":0,"limit":3,"rows":[{{string.Join(",", rows)}}],"around":null,
         "viewer_row":null}
        """;

    private IRenderedComponent<LeaderboardsPage> Index(string? address = null, bool tops = true)
    {
        SignIn(1001, "Zephyr");
        UseHubPath("/i/v1/records", BoardsJson(tops));
        if (address is not null)
        {
            NavigateTo(address);
        }
        var page = Render<LeaderboardsPage>();
        page.WaitForElement("#boards");                 // after every read (a hub before WLB: one per board)
        return page;
    }

    [Fact]
    public void The_hero_is_the_newest_record_and_the_strip_the_next_ones()
    {
        var page = Index();

        var hero = page.Find("[data-test=hero]");
        Assert.Equal("Snow Jam", hero.QuerySelector(".hero__track")!.TextContent);
        Assert.Equal("New record", hero.QuerySelector(".hero__kicker .hub-badge")!.TextContent);
        Assert.Contains("SSX 3 · Peak 1 · 3 h ago", hero.QuerySelector(".hero__where")!.TextContent, StringComparison.Ordinal);
        Assert.Equal("Race · Best time", hero.QuerySelector(".hero__type")!.TextContent.Trim());
        Assert.Equal("1:53.33", hero.QuerySelector(".hero__value")!.TextContent.Trim());
        Assert.Equal("Zephyr", hero.QuerySelector(".hero__name")!.TextContent);
        Assert.Equal("Zoe", hero.QuerySelector(".hero__who .lb-char")!.TextContent);
        Assert.Equal("0:01.66 ahead of Kestrel", hero.QuerySelector(".hero__lead")!.TextContent);
        Assert.Equal("leaderboards/race-ara1", hero.QuerySelector("a.hub-btn")!.GetAttribute("href"));
        Assert.Equal("30 riders on this board", hero.QuerySelector(".hero__meta")!.TextContent);

        var latest = page.FindAll("[data-test=latest]");
        Assert.Equal(["Happiness, Race", "Crow's Nest, Big Air"], latest.Select(l => l.QuerySelector(".mini__track")!.TextContent));
        Assert.Equal("leaderboards/bigair-aba1", latest[1].QuerySelector("a")!.GetAttribute("href"));
        Assert.Equal("48,210pts", latest[1].QuerySelector(".mini__value")!.TextContent.Trim());
        Assert.Contains("yesterday", latest[0].QuerySelector(".mini__who")!.TextContent, StringComparison.Ordinal);
        Assert.Contains("2 days ago", latest[1].QuerySelector(".mini__who")!.TextContent, StringComparison.Ordinal);
        Assert.Equal(["/i/v1/progress?top=1", "/i/v1/records?top=3"],             // one read: the rows came with the list
            Requests.Select(r => r.Path).Order(StringComparer.Ordinal));           // (round K8: and the progress boards')
    }

    [Fact]
    public void An_older_record_is_the_latest_not_new()
    {
        Clock.Advance(TimeSpan.FromDays(2));
        var page = Index();
        Assert.Equal("Latest record", page.Find("[data-test=hero] .hero__kicker .hub-badge").TextContent);
        Assert.Contains("2 days ago", page.Find("[data-test=hero] .hero__where").TextContent, StringComparison.Ordinal);
        Assert.Empty(page.FindAll(".tile__flag"));
        Assert.Empty(page.FindAll(".lb-new"));
    }

    [Fact]
    public void The_tiles_show_each_boards_record_and_its_second_and_third()
    {
        var page = Index();

        var peak1 = page.Find("[data-test=peak-1]");
        Assert.Equal("Peak 1", peak1.QuerySelector("h2")!.TextContent);
        Assert.Equal("Midday · 3 courses", peak1.QuerySelector(".hub-caption")!.TextContent);
        Assert.Equal(["Snow Jam", "Crow's Nest", "Happiness"], peak1.QuerySelectorAll(".tile__title").Select(t => t.TextContent));
        Assert.Equal(["Ruthless Ridge"], page.FindAll("[data-test=peak-2] .tile__title").Select(t => t.TextContent));

        var snow = page.Find("#tile-ssx3-snow-jam");
        Assert.Contains("tile--new", snow.ClassName, StringComparison.Ordinal);
        Assert.Equal("New record", snow.QuerySelector(".tile__flag")!.TextContent);
        Assert.Equal("Race", snow.QuerySelector(".tile__type")!.TextContent);
        var record = snow.QuerySelector("[data-test=record]")!;
        Assert.Equal("leaderboards/race-ara1", record.QuerySelector(".rec__link")!.GetAttribute("href"));
        var link = record.QuerySelector(".rec__link")!;
        Assert.Equal("Snow Jam, Race board: ", link.QuerySelector(".hub-visually-hidden")!.TextContent);
        Assert.StartsWith("Best time", link.QuerySelector(".rec__event")!.TextContent, StringComparison.Ordinal);
        Assert.Equal("New", link.QuerySelector(".rec__event .lb-new")!.TextContent);
        Assert.Equal("1:53.33", link.QuerySelector(".rec__num")!.TextContent);
        Assert.Null(link.QuerySelector(".u"));                                      // a time has no unit
        Assert.Equal("Place 1Zephyr", string.Concat(record.QuerySelector(".rec__who")!.Children.Take(2).Select(c => c.TextContent)));
        var more = record.QuerySelectorAll(".rec__list li");
        Assert.Equal(["Place 2KestrelPsymon1:55.00", "Place 3Deleted riderZoe2:06.66"], more.Select(li => li.TextContent));
        Assert.Contains("30 riders · ", record.QuerySelector(".rec__meta")!.TextContent, StringComparison.Ordinal);
        Assert.NotNull(snow.QuerySelector("details.tile__toggle > summary"));

        var crows = page.Find("#tile-ssx3-crows-nest");
        Assert.Equal("48,210pts", crows.QuerySelector(".rec__value")!.TextContent.Trim());
        Assert.Equal("High score", crows.QuerySelector(".rec__event")!.TextContent.Trim());
        Assert.Equal("Only one rider so far: second place is open.", crows.QuerySelector(".rec__lonely")!.TextContent);

        var happiness = page.Find("#tile-ssx3-happiness");
        Assert.Contains("tile--two", happiness.ClassName, StringComparison.Ordinal);
        Assert.Equal("Backcountry", happiness.QuerySelector(".tile__type")!.TextContent);
        var two = happiness.QuerySelectorAll("[data-test=record]");
        Assert.Equal(["Race", "Freestyle"], two.Select(r => r.QuerySelector(".rec__event")!.TextContent.Trim()));
        Assert.Equal(["Happiness, Race board:", "Happiness, Freestyle board:"],
            two.Select(r => r.QuerySelector(".hub-visually-hidden")!.TextContent.Trim()));
        Assert.Contains("rec--empty", two[1].ClassName, StringComparison.Ordinal);
        Assert.Equal("Unclaimed", two[1].QuerySelector(".rec__ghost")!.TextContent);
        Assert.Equal("leaderboards/bcjam-abc1", two[1].QuerySelector("a")!.GetAttribute("href"));

        var ruthless = page.Find("#tile-ssx3-ruthless-ridge");
        Assert.Null(ruthless.QuerySelector("details"));                              // nothing to open
        Assert.Equal("Unclaimed", ruthless.QuerySelector(".rec__ghost")!.TextContent);
        Assert.Contains("4 courses · 5 boards.", page.Find("[data-test=summary]").TextContent, StringComparison.Ordinal);
    }

    [Fact]
    public void A_two_board_course_is_captioned_race_and_freestyle_and_its_trick_board_named_freestyle()
    {
        // Round WT (the user, 2026-12-17): the game's two main modes are Race and Freestyle. The hub names a
        // backcountry course's trick board "Backcountry" and a marathon's "Marathon" (their courses' types, as the
        // game's titles do); beside the course the site says "Freestyle", and keeps the type as the course's label.
        SignIn(1001, "Zephyr");
        UseHubPath("/i/v1/records", $$"""
            {"epoch":"alpha","epochs":[{"id":"alpha","label":"Alpha","started_at":"2026-12-01T15:00:00Z","ended_at":null,"current":true}],
             "boards":[
              {{Board("race-abc1", "ABC1", "backcountry", 1, "race", "Race", "Happiness", "time_ms", 1, "2026-12-09T08:00:00Z", Happiness)}},
              {{Board("bcjam-abc1", "ABC1", "backcountry", 1, "bcjam", "Backcountry", "Happiness", "score", 1, "2026-12-10T08:00:00Z",
                  [Row(1, 61, "Glacier", 52000, "2026-12-10T08:00:00Z", format: "jam")])}},
              {{Board("peakrace-bca1", "BCA1", "marathon", 1, "peakrace", "Marathon Race", "Peak 1", "time_ms", 0, null, [])}},
              {{Board("peakjam-bca1", "BCA1", "marathon", 1, "peakjam", "Marathon", "Peak 1", "score", 1, "2026-12-10T10:00:00Z",
                  [Row(1, 62, "Nimbus", 81000, "2026-12-10T10:00:00Z", format: "jam")])}}]}
            """);
        var page = Render<LeaderboardsPage>();
        page.WaitForElement("#boards");

        var tiles = new[] { ("#tile-ssx3-happiness", "Backcountry"), ("#tile-ssx3-peak-1", "Marathon") };
        foreach (var (tile, type) in tiles)
        {
            var two = page.Find(tile);
            Assert.Equal(type, two.QuerySelector(".tile__type")!.TextContent);          // the course's own label
            Assert.Equal(["Race", "Freestyle"],                                         // without "New" after it
                two.QuerySelectorAll("[data-test=record] .rec__event").Select(e => e.ChildNodes[0].TextContent.Trim()));
        }
        Assert.Equal("Freestyle · High score", page.Find("[data-test=hero] .hero__type").TextContent.Trim());
        Assert.Equal(": Peak 1, Freestyle", page.Find("[data-test=hero] a.hub-btn .hub-visually-hidden").TextContent);
        var latest = page.FindAll("[data-test=latest]");
        Assert.Equal(["Freestyle", "Race"],
            latest.Select(l => l.QuerySelector(".mini__event")!.ChildNodes[0].TextContent.Trim()));
        Assert.Equal("Happiness, Freestyle", latest[0].QuerySelector(".mini__track")!.TextContent);

        // The words: the hub's names stay for the other boards; a board's name follows its event.
        Assert.Equal(["All events", "Backcountry", "Marathon"],
            page.FindAll("[aria-labelledby=event-label] .chip").Select(c => c.TextContent));
        Assert.Equal("Happiness - Freestyle", BoardText.Name("bcjam-abc1", "Happiness - Backcountry"));
        Assert.Equal("Happiness - Race", BoardText.Name("race-abc1", "Happiness - Race"));
        Assert.Equal("Peak 1 Jam", BoardText.Name("peakjam-bca1", "Peak 1 Jam"));
        Assert.Equal("Big Air", BoardText.EventName("bigair", "Big Air"));
        Assert.Equal("Marathon Race", BoardText.EventName("peakrace", "Marathon Race"));
        Assert.Equal(("Freestyle", "Freestyle", "Marathon Race"),
            (ProfileText.EventName("bcjam"), ProfileText.EventName("peakjam"), ProfileText.EventName("peakrace")));
    }

    [Fact]
    public void A_hub_before_wlb_has_each_board_with_runs_read_for_its_top_3()
    {
        UseHubPath("/i/v1/records/race-ara1", Page("race-ara1", SnowJam));
        UseHubPath("/i/v1/records/bigair-aba1", Page("bigair-aba1", CrowsNest));
        UseHubPath("/i/v1/records/race-abc1", Page("race-abc1", Happiness));
        var page = Index(tops: false);

        Assert.Equal(["/i/v1/records/bigair-aba1?page=1&limit=3", "/i/v1/records/race-abc1?page=1&limit=3",
                      "/i/v1/records/race-ara1?page=1&limit=3"],
            Requests.Select(r => r.Path).Where(p => p.StartsWith("/i/v1/records/", StringComparison.Ordinal))
                .Order(StringComparer.Ordinal));      // never the empty boards
        Assert.Equal("Snow Jam", page.Find("[data-test=hero] .hero__track").TextContent);
        Assert.Equal(2, page.FindAll("#tile-ssx3-snow-jam .rec__list li").Count);
    }

    [Fact]
    public void A_board_that_doesnt_answer_shows_no_rows_and_the_rest_still_do()
    {
        UseHubPath("/i/v1/records/race-ara1", Page("race-ara1", SnowJam));
        UseHubPath("/i/v1/records/bigair-aba1", """{"error":"not_found","message":"No such board."}""",
            System.Net.HttpStatusCode.NotFound);
        UseHubPath("/i/v1/records/race-abc1", Page("race-abc1", Happiness));
        var page = Index(tops: false);
        Assert.Equal("Unclaimed", page.Find("#tile-ssx3-crows-nest .rec__ghost").TextContent);
        Assert.Equal("1:53.33", page.Find("#tile-ssx3-snow-jam .rec__num").TextContent);
    }

    [Fact]
    public void The_filters_are_links_that_keep_each_other()
    {
        var page = Index("leaderboards?type=bigair");

        Assert.Equal(["Crow's Nest"], page.FindAll(".tile__title").Select(t => t.TextContent));
        Assert.Empty(page.FindAll("[aria-label=Game]"));                              // one game: no game tiles
        var peaks = page.Find("nav[aria-labelledby=peak-label]").QuerySelectorAll("a");
        Assert.Equal(["All peaks", "Peak 1", "Peak 2"], peaks.Select(a => a.TextContent));
        Assert.Equal(["leaderboards?type=bigair", "leaderboards?peak=1&type=bigair", "leaderboards?peak=2&type=bigair"],
            peaks.Select(a => a.GetAttribute("href")));
        Assert.Equal("page", peaks[0].GetAttribute("aria-current"));
        var events = page.Find("nav[aria-labelledby=event-label]").QuerySelectorAll("a");
        Assert.Equal(["All events", "Race", "Big Air", "Backcountry"], events.Select(a => a.TextContent));
        Assert.Equal("page", events.Single(a => a.TextContent == "Big Air").GetAttribute("aria-current"));
        Assert.Contains("1 course · 1 board.", page.Find("[data-test=summary]").TextContent, StringComparison.Ordinal);
        Assert.Equal("Snow Jam", page.Find("[data-test=hero] .hero__track").TextContent);   // the hero isn't filtered
        Assert.Empty(page.FindAll("nav[aria-labelledby=season-label]"));             // one epoch
    }

    [Fact]
    public void A_filter_with_nothing_offers_every_course()
    {
        var page = Index("leaderboards?peak=2&type=bigair");
        Assert.Contains("No courses match these filters.", page.Find("[data-test=summary]").TextContent,
            StringComparison.Ordinal);
        Assert.Empty(page.FindAll(".tile"));
        Assert.Equal("leaderboards", page.Find(".lb-none a").GetAttribute("href"));
    }

    [Fact]
    public void An_unknown_filter_reads_as_none()
    {
        var page = Index("leaderboards?peak=7&type=nope&game=nope");
        Assert.Equal(4, page.FindAll(".tile").Count);
        Assert.Equal("page", page.Find("nav[aria-labelledby=peak-label] a").GetAttribute("aria-current"));
    }

    [Fact]
    public void A_track_has_the_box_picture_when_its_set_has_every_width_else_its_art()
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
            File.WriteAllBytes(Path.Combine(dir, "ssx3-crows-nest-480.webp"), [1]);    // not every width: none
            Directory.CreateSymbolicLink(Path.Combine(root, "current"), set);
            Configuration["Site:ShotsPath"] = root;
            var page = Index();

            var snow = page.FindAll("#tile-ssx3-snow-jam img");
            Assert.Equal(["photo", "photo"], snow.Select(i => i.GetAttribute("data-shot")));
            Assert.Equal($"shots/{set}/ssx3-snow-jam-960.webp", snow[1].GetAttribute("src"));
            Assert.Equal($"shots/{set}/ssx3-snow-jam-480.webp 480w, shots/{set}/ssx3-snow-jam-960.webp 960w, "
                + $"shots/{set}/ssx3-snow-jam-1280.webp 1280w", snow[1].GetAttribute("srcset"));
            Assert.Equal("lazy", snow[1].GetAttribute("loading"));
            Assert.Null(page.Find("[data-test=hero] img").GetAttribute("loading"));     // the hero's load at once
            var crows = page.Find("#tile-ssx3-crows-nest .tile__pic");
            Assert.Equal("art", crows.GetAttribute("data-shot"));
            Assert.Equal("art/tracks/crows-nest.svg", crows.GetAttribute("src"));
            Assert.Equal("", crows.GetAttribute("alt"));

            var shots = Services.GetService(typeof(TrackShots)) as TrackShots;
            Assert.Equal(Path.Combine(dir, "ssx3-snow-jam-480.webp"), shots!.File(set, "ssx3-snow-jam-480.webp"));
            Assert.Null(shots.File(set, "ssx3-snow-jam-640.webp"));                   // not a width
            Assert.Null(shots.File(set, "ssx3-crows-nest-960.webp"));                 // not there
            Assert.Null(shots.File("20261215-120000-ffffffff", "ssx3-snow-jam-480.webp"));   // no such set
            Assert.Null(shots.File("..", "ssx3-snow-jam-480.webp"));
            Assert.Null(shots.File(set, "../current"));
            Assert.Null(shots.File(set, "ontour-snow-jam-480.webp"));                 // a game the site doesn't know
            Assert.Null(shots.File(set, "ssx3-Snow-Jam-480.webp"));
        }
        finally
        {
            Directory.Delete(root, recursive: true);
        }
    }

    [Fact]
    public void No_folder_or_no_set_in_use_means_the_art()
    {
        var root = Directory.CreateTempSubdirectory("ssx3shots").FullName;
        try
        {
            var time = new FakeHub.StepTime();
            var config = new ConfigurationBuilder().AddInMemoryCollection(
                new Dictionary<string, string?> { ["Site:ShotsPath"] = root }).Build();
            var shots = new TrackShots(config, time, NullLogger<TrackShots>.Instance);
            Assert.Null(shots.Current());                                             // no current yet
            const string set = "20261215-120000-0123abcd";
            var dir = Directory.CreateDirectory(Path.Combine(root, set)).FullName;
            foreach (var w in TrackShots.Widths)
            {
                File.WriteAllBytes(Path.Combine(dir, $"tricky-garibaldi-{w}.webp"), [1]);
            }
            Directory.CreateSymbolicLink(Path.Combine(root, "current"), set);
            Assert.Null(shots.Current());                                             // read again after 30 s
            time.Advance(TimeSpan.FromSeconds(31));
            Assert.True(shots.Current()!.Has("tricky", "garibaldi"));
            Assert.False(shots.Current()!.Has("ssx", "garibaldi"));
            Assert.Null(new TrackShots(new ConfigurationBuilder().Build(), time,
                NullLogger<TrackShots>.Instance).Current());
        }
        finally
        {
            Directory.Delete(root, recursive: true);
        }
    }

    [Fact]
    public void The_words_read_as_the_hub_writes_them()
    {
        var now = new DateTimeOffset(2026, 12, 10, 12, 0, 0, TimeSpan.Zero);
        Assert.Equal("just now", BoardIndex.Ago(now.AddMinutes(-59), now));
        Assert.Equal("5 h ago", BoardIndex.Ago(now.AddHours(-5.5), now));
        Assert.Equal("yesterday", BoardIndex.Ago(now.AddHours(-30), now));
        Assert.Equal("3 days ago", BoardIndex.Ago(now.AddDays(-3), now));
        Assert.Equal("2:41.08", BoardIndex.Number("time_ms", 161080));
        Assert.Equal("48,210", BoardIndex.Number("score", 48210));
        Assert.Equal("Best time", BoardIndex.KindName("time_ms"));
        Assert.Equal("High score", BoardIndex.KindName("score"));
        Assert.Equal("Dusk", BoardIndex.PeakTime(3));
        Assert.Equal("1 course", BoardIndex.Courses(1));
        Assert.Equal("26 boards", BoardIndex.Boards(26));
        Assert.Equal("Tricky", BoardIndex.ShortGame("tricky"));
        Assert.Equal("SSX (2000)", BoardIndex.ShortGame("ssx"));
        Assert.Equal("2026-12-10T12:00:00Z", BoardIndex.Iso(now));
    }
}
