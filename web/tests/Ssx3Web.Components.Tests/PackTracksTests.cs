using Bunit;
using Ssx3Web.Components.Pages.Leaderboards;
using Ssx3Web.Components.Pages.Races;
using Ssx3Web.Components.Site;
using Ssx3Web.Hub;
using Xunit;

namespace Ssx3Web.Components.Tests;

/// <summary>
/// Round WB8 (Track Packs online, the game session's round TO): the leaderboards list the games in the catalogue's
/// order; a race names a pack track with its game; an older hub (no `game` on a race's track, no `current`) reads as
/// before. Round WT (WEB.md 6.18): the track pages are gone (their old pack addresses carried the game, as the same
/// names are in SSX Tricky and SSX (2000)); a current board links its earlier versions' boards.
/// </summary>
public sealed class PackTracksTests : HubTestContext
{
    private static string PackBoard(string id, string game, int pack, string engine, string eventKind, string eventName,
        string format, string title, string name, int entries, bool current = true, string hash = "3f9a1c2b7d10") =>
        $$"""
        {"id":"{{id}}","game":"{{game}}","pack":{{pack}},"location":22,"code":"","type":"","engine":"{{engine}}","peak":null,
         "event":"{{eventKind}}","event_name":"{{eventName}}","format":"{{format}}","title":"{{title}}","name":"{{name}}",
         "kind":"{{(format == "jam" ? "score" : "time_ms")}}","better":"{{(format == "jam" ? "higher" : "lower")}}",
         "entries":{{entries}},"updated_at":{{(entries > 0 ? "\"2026-12-12T10:00:00Z\"" : "null")}},
         "current":{{(current ? "true" : "false")}},"hash":"{{hash}}"}
        """;

    private static readonly string BoardsJson = $$"""
        {"epoch":"alpha","epochs":[{"id":"alpha","label":"Alpha","started_at":"2026-12-10T15:00:00Z","ended_at":null,"current":true}],
         "boards":[
          {"id":"race-ara1","game":"ssx3","pack":-1,"location":0,"code":"ARA1","type":"race","peak":1,"event":"race",
           "event_name":"Race","format":"","title":"Snow Jam","name":"Snow Jam - Race","kind":"time_ms","better":"lower",
           "entries":30,"updated_at":"2026-12-10T15:20:31Z"},
          {{PackBoard("race-ssx-9988776655aa", "ssx", 0, "OG_SNOW", "race", "Race", "", "Snow Dream", "Snow Dream (SSX (2000)) - Race", 1, hash: "9988776655aa")}},
          {{PackBoard("race-tricky-3f9a1c2b7d10", "tricky", 1, "TRK_GARI", "race", "Race", "", "Garibaldi", "Garibaldi (SSX Tricky) - Race", 4)}},
          {{PackBoard("slopestyle-tricky-3f9a1c2b7d10", "tricky", 1, "TRK_GARI", "slopestyle", "Slopestyle", "jam", "Garibaldi", "Garibaldi (SSX Tricky) - Slopestyle", 0)}},
          {{PackBoard("race-tricky-5d6e7f809a1b", "tricky", 1, "TRK_SNOW", "race", "Race", "", "Snowdream", "Snowdream (SSX Tricky) - Race", 0, hash: "5d6e7f809a1b")}},
          {{PackBoard("race-tricky-00aa11bb22cc", "tricky", 1, "TRK_GARI", "race", "Race", "", "Garibaldi", "Garibaldi (SSX Tricky) - Race", 7, current: false, hash: "00aa11bb22cc")}}]}
        """;

    [Fact]
    public void Old_pack_addresses_carry_the_game_and_names_add_it()
    {
        Assert.Equal("tricky", TrackText.GameOfSegment("tricky"));
        Assert.Equal("ssx", TrackText.GameOfSegment("ssx-2000"));
        Assert.Null(TrackText.GameOfSegment("ssx"));
        Assert.Null(TrackText.GameOfSegment("ssx3"));

        Assert.Equal("Snowdream (SSX Tricky)", TrackText.Name(new HubTrack(1, 22, "", "Snowdream", "race", null, "tricky")));
        Assert.Equal("Snowdream (SSX (2000))", TrackText.Name(new HubLiveTrack(2, 22, "Snowdream", "", "ssx")));
        Assert.Equal("Snow Jam", TrackText.Name(new HubTrack(-1, 0, "ARA1", "Snow Jam", "race", 1)));
    }

    [Fact]
    public void The_catalogue_groups_pack_boards_by_game_and_title_with_earlier_versions_apart()
    {
        var boards = System.Text.Json.JsonSerializer.Deserialize(BoardsJson, HubJson.Default.HubBoards)!.Boards;
        var tracks = TrackText.Tracks(boards);
        Assert.Equal(["ssx3/snow-jam", "ssx/snow-dream", "tricky/garibaldi", "tricky/snowdream"],
            tracks.Select(t => $"{t.Game}/{t.Slug}"));
        var garibaldi = tracks[2];
        Assert.Equal(["race", "slopestyle"], garibaldi.Types);
        Assert.Equal(["race-tricky-3f9a1c2b7d10", "slopestyle-tricky-3f9a1c2b7d10"], garibaldi.Boards.Select(b => b.Id));
        Assert.Equal("art/tracks/generic.svg", TrackText.Art(garibaldi));
        Assert.Equal(["ssx3", "ssx", "tricky"], TrackText.Games(boards));
    }

    [Fact]
    public void The_leaderboards_list_games_in_catalogue_order_with_current_boards_only()
    {
        SignIn(1001, "Zephyr");
        UseHubPath("/i/v1/records", BoardsJson);
        var page = Render<LeaderboardsPage>();
        page.WaitForElement("#boards");
        // Round WLB: the games as picture tiles, each with its courses and current boards.
        var games = page.FindAll("[aria-label=Game] .game");
        Assert.Equal(["SSX 3", "SSX (2000)", "SSX Tricky"], games.Select(t => t.QuerySelector(".game__name")!.TextContent));
        Assert.Equal("2 courses · 3 boards", games[2].QuerySelector(".game__count")!.TextContent);
        Assert.Equal(["leaderboards", "leaderboards?game=ssx", "leaderboards?game=tricky"],
            games.Select(g => g.GetAttribute("href")));
        Assert.Equal("page", games[0].GetAttribute("aria-current"));
        Assert.Empty(page.FindAll("[data-test=earlier]"));                       // SSX 3 has no earlier versions

        NavigateTo("leaderboards?game=tricky");
        var tricky = Render<LeaderboardsPage>();
        tricky.WaitForElement("#boards");
        Assert.Equal(["Garibaldi", "Snowdream"], tricky.FindAll(".tile__title").Select(n => n.TextContent));
        var garibaldi = tricky.Find("#tile-tricky-garibaldi");
        Assert.Contains("tile--two", garibaldi.ClassName, StringComparison.Ordinal);   // Race and Slopestyle side by side
        Assert.Equal("Race · Slopestyle", garibaldi.QuerySelector(".tile__type")!.TextContent);
        Assert.Equal(["leaderboards/race-tricky-3f9a1c2b7d10", "leaderboards/slopestyle-tricky-3f9a1c2b7d10"],
            garibaldi.QuerySelectorAll(".rec__link").Select(a => a.GetAttribute("href")));
        Assert.Empty(tricky.FindAll("[aria-labelledby=peak-label]"));            // pack tracks have no peaks
        Assert.Equal("SSX Tricky", tricky.Find("[data-test=game-tricky] h2").TextContent);
        Assert.Equal("Track Pack · 2 courses", tricky.Find("[data-test=game-tricky] .hub-caption").TextContent);
        Assert.Equal(["All events", "Race", "Slopestyle"],                        // by event: a pack board's type is ""
            tricky.FindAll("[aria-labelledby=event-label] .chip").Select(t => t.TextContent));
        Assert.Equal("A changed track starts new boards; its board's page links the earlier ones.",
            tricky.Find("[data-test=earlier]").TextContent);
        Assert.Equal(["Race", "Freestyle"],                                       // round WT: a two-board tile's modes
            garibaldi.QuerySelectorAll("[data-test=record] .rec__event").Select(e => e.TextContent.Trim()));
        Assert.Empty(tricky.FindAll("a[href^='tracks']"));                        // round WT: no track pages
        Assert.Equal("art/tracks/generic.svg", garibaldi.QuerySelector(".tile__pic")!.GetAttribute("src"));

        NavigateTo("leaderboards?game=tricky&type=slopestyle");
        var slope = Render<LeaderboardsPage>();
        slope.WaitForElement("#boards");
        Assert.Equal(["Garibaldi"], slope.FindAll(".tile__title").Select(n => n.TextContent));
        Assert.Equal(["leaderboards/slopestyle-tricky-3f9a1c2b7d10?type=slopestyle"],     // round WRP: the filter goes
            slope.FindAll(".rec__link").Select(a => a.GetAttribute("href")));            // along, for the way back
    }

    [Fact]
    public void An_earlier_versions_board_says_so_and_leads_back_to_its_tile()
    {
        SignIn(1001, "Zephyr");
        UseHubPath("/i/v1/records/race-tricky-00aa11bb22cc", $$"""
            {"board":{{PackBoard("race-tricky-00aa11bb22cc", "tricky", 1, "TRK_GARI", "race", "Race", "", "Garibaldi", "Garibaldi (SSX Tricky) - Race", 0, current: false, hash: "00aa11bb22cc")}},
             "epoch":"alpha","total":0,"offset":0,"limit":25,"rows":[],"around":null,"viewer_row":null}
            """);
        var page = Render<BoardPage>(p => p.Add(x => x.Board, "race-tricky-00aa11bb22cc"));
        Assert.Contains("earlier version of Garibaldi", page.Find("[data-test=earlier]").TextContent, StringComparison.Ordinal);
        Assert.Equal("SSX Tricky · Track Packs", page.Find("[data-test=board-head] .hero__where").TextContent);
        Assert.Contains("fastest first", page.Find("[data-test=board-head] .hero__meta").TextContent, StringComparison.Ordinal);
        Assert.Equal("leaderboards?game=tricky#tile-tricky-garibaldi", page.Find(".bp-back__link").GetAttribute("href"));
        Assert.Empty(page.FindAll("a[href^='tracks']"));                         // round WT: no track pages
        Assert.Empty(page.FindAll("[data-test=earlier-versions]"));             // only a current board links them
    }

    [Fact]
    public void A_current_board_links_each_of_its_tracks_earlier_boards()
    {
        SignIn(1001, "Zephyr");
        UseHubPath("/i/v1/records", BoardsJson);
        UseHubPath("/i/v1/records/race-tricky-3f9a1c2b7d10", $$"""
            {"board":{{PackBoard("race-tricky-3f9a1c2b7d10", "tricky", 1, "TRK_GARI", "race", "Race", "", "Garibaldi", "Garibaldi (SSX Tricky) - Race", 0)}},
             "epoch":"alpha","total":0,"offset":0,"limit":25,"rows":[],"around":null,"viewer_row":null}
            """);
        NavigateTo("leaderboards/race-tricky-3f9a1c2b7d10?type=race");
        var page = Render<BoardPage>(p => p.Add(x => x.Board, "race-tricky-3f9a1c2b7d10"));
        var line = page.Find("[data-test=earlier-versions]");
        Assert.Equal("Earlier versions", line.QuerySelector(".lb-chips__label")!.TextContent);
        Assert.Equal("earlier-label", line.GetAttribute("aria-labelledby"));
        var chips = line.QuerySelectorAll("a");
        Assert.Equal(["Race"], chips.Select(a => a.TextContent));
        Assert.Equal(["leaderboards/race-tricky-00aa11bb22cc?type=race"],       // the filters go along, as the switch's
            chips.Select(a => a.GetAttribute("href")));
        Assert.Equal(["Race", "Freestyle"], page.FindAll("[data-test=switch] a").Select(a => a.TextContent));
        Assert.Empty(page.FindAll("a[href^='tracks']"));

        // Snow Dream and SSX 3's courses have no earlier versions: no line.
        UseHubPath("/i/v1/records/race-ssx-9988776655aa", $$"""
            {"board":{{PackBoard("race-ssx-9988776655aa", "ssx", 0, "OG_SNOW", "race", "Race", "", "Snow Dream", "Snow Dream (SSX (2000)) - Race", 1, hash: "9988776655aa")}},
             "epoch":"alpha","total":0,"offset":0,"limit":25,"rows":[],"around":null,"viewer_row":null}
            """);
        Assert.Empty(Render<BoardPage>(p => p.Add(x => x.Board, "race-ssx-9988776655aa"))
            .FindAll("[data-test=earlier-versions]"));
    }

    [Fact]
    public void Earlier_versions_go_newest_first_numbered_when_there_are_several()
    {
        var boards = System.Text.Json.JsonSerializer.Deserialize($$"""
            {"epoch":"alpha","epochs":[],"boards":[
              {{PackBoard("race-tricky-cc", "tricky", 1, "TRK_GARI", "race", "Race", "", "Garibaldi", "Garibaldi (SSX Tricky) - Race", 0, hash: "cc")}},
              {{PackBoard("race-tricky-aa", "tricky", 1, "TRK_GARI", "race", "Race", "", "Garibaldi", "Garibaldi (SSX Tricky) - Race", 3, current: false, hash: "aa")}},
              {{PackBoard("slopestyle-tricky-aa", "tricky", 1, "TRK_GARI", "slopestyle", "Slopestyle", "jam", "Garibaldi", "Garibaldi (SSX Tricky) - Slopestyle", 0, current: false, hash: "aa")}},
              {{PackBoard("race-tricky-bb", "tricky", 1, "TRK_GARI", "race", "Race", "", "Garibaldi", "Garibaldi (SSX Tricky) - Race", 1, current: false, hash: "bb")}},
              {{PackBoard("race-ssx-dd", "ssx", 0, "OG_GARI", "race", "Race", "", "Garibaldi", "Garibaldi (SSX (2000)) - Race", 1, current: false, hash: "dd")}}]}
            """, HubJson.Default.HubBoards)!.Boards;
        var earlier = BoardView.Earlier(boards[0], boards);
        Assert.Equal([("race-tricky-bb", "Race · v2"), ("race-tricky-aa", "Race · v1"),
            ("slopestyle-tricky-aa", "Freestyle · v1")], earlier.Select(e => (e.Board.Id, e.Label)));
        Assert.Empty(BoardView.Earlier(boards[1], boards));                      // an earlier board's own page: none
        Assert.Empty(BoardView.Earlier(boards[0], null));                        // the catalogue didn't come
    }

    [Fact]
    public void A_pack_race_names_its_track_with_the_game_and_links_its_board()
    {
        SignIn(1001, "Zephyr");
        UseHubPath("/i/v1/races/p1", """
            {"race":{"run_key":"p1","started_at":"2026-12-12T13:00:00Z","ended_at":"2026-12-12T13:03:00Z",
             "outcome":"finished","track":{"pack":1,"location":22,"code":"","title":"Snowdream","type":"","peak":null,
             "game":"tricky","engine":"TRK_SNOW"},"event":"race","event_name":"Race","format":"","from_lobby":false,"humans":1,"ai":0,
             "heats":1,"build":"b","build_label":"","epoch":"alpha","board":"race-tricky-5d6e7f809a1b","rules":{},
             "board_why":"",
             "riders":[{"slot":0,"ai":false,"name":"Zephyr","name_at_time":"Zephyr","deleted":false,"character":2,
               "character_name":"Kaori","place":1,"finished":true,"dnf":false,"auto":false,"time_ms":150000,"score":-1,
               "match_total":null,"heats":[],"runs":[]}]}}
            """);
        var page = Render<RacePage>(p => p.Add(x => x.RunKey, "p1"));
        Assert.Equal("Snowdream (SSX Tricky): Race", page.Find("[data-test=result] h2").TextContent);
        var link = page.Find("[data-test=board-link]");
        Assert.Equal("leaderboards/race-tricky-5d6e7f809a1b?epoch=alpha", link.GetAttribute("href"));
        Assert.Equal("Its board", link.TextContent);
        Assert.Empty(page.FindAll("[data-test=track-link]"));
    }
}
