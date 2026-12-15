using Bunit;
using Ssx3Web.Components.Pages.Leaderboards;
using Ssx3Web.Components.Pages.Races;
using Ssx3Web.Components.Pages.Tracks;
using Ssx3Web.Components.Site;
using Ssx3Web.Hub;
using Xunit;

namespace Ssx3Web.Components.Tests;

/// <summary>
/// Round WB8 (Track Packs online, the game session's round TO): pack courses' addresses carry their game (the same
/// names are in SSX Tricky and SSX (2000)); the tracks index and the leaderboards list the games in the catalogue's
/// order; a pack track shows its game, its earlier versions' boards and its races by board; a race names a pack
/// track with its game; an older hub (no `game` on a race's track, no `current`) reads as before.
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
    public void Pack_addresses_carry_the_game_and_names_add_it()
    {
        Assert.Equal("tracks/tricky/garibaldi", TrackText.Page(new HubTrack(1, 22, "", "Garibaldi", "", null, "tricky")));
        Assert.Equal("tracks/ssx-2000/snow-dream", TrackText.Page(new HubTrack(0, 22, "", "Snow Dream", "", null, "ssx")));
        Assert.Equal("tracks/snow-jam", TrackText.Page(new HubTrack(-1, 0, "ARA1", "Snow Jam", "race", 1, "ssx3")));
        Assert.Equal("tracks/snow-jam", TrackText.Page(new HubTrack(-1, 0, "ARA1", "Snow Jam", "race", 1)));   // an older hub
        Assert.Null(TrackText.Page(new HubTrack(1, 22, "", "Garibaldi", "race", null)));          // a pack with no game
        Assert.Null(TrackText.Page(new HubTrack(1, 22, "", "Somewhere", "race", null, "onTour")));  // a game without pages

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
        Assert.Equal(["race-tricky-00aa11bb22cc"], garibaldi.Earlier.Select(b => b.Id));
        Assert.Equal("art/tracks/generic.svg", TrackText.Art(garibaldi));
        Assert.Equal(["ssx3", "ssx", "tricky"], TrackText.Games(boards));
    }

    [Fact]
    public void The_index_shows_ssx3_by_type_then_each_pack_game_in_the_catalogues_order()
    {
        SignIn(1001, "Zephyr");
        UseHubPath("/i/v1/records", BoardsJson);
        var page = Render<TracksPage>();
        Assert.Equal(["Race", "SSX (2000)", "SSX Tricky"], page.FindAll("h2").Select(h => h.TextContent));
        Assert.Equal(["Snow Jam"], page.FindAll("[data-test=type-race] .hub-trackcard__name").Select(n => n.TextContent));
        var tricky = page.Find("[data-test=game-tricky]");
        Assert.Equal(["tracks/tricky/garibaldi", "tracks/tricky/snowdream"],
            tricky.QuerySelectorAll("a").Select(a => a.GetAttribute("href")));
        Assert.Equal("Race · Slopestyle", tricky.QuerySelector(".hub-trackcard__type")!.TextContent);
        Assert.EndsWith("art/tracks/generic.svg", tricky.QuerySelector("img")!.GetAttribute("src"), StringComparison.Ordinal);
        Assert.Equal("tracks/ssx-2000/snow-dream", page.Find("[data-test=game-ssx] a").GetAttribute("href"));
    }

    [Fact]
    public void A_pack_track_shows_its_game_earlier_versions_and_races_by_board()
    {
        SignIn(1001, "Zephyr");
        UseHubPath("/i/v1/records", BoardsJson);
        UseHubPath("/i/v1/races", """{"items":[],"next":null}""");
        var page = Render<TrackPage>(p => p.Add(x => x.Pack, "tricky").Add(x => x.Track, "garibaldi"));

        var facts = page.Find("[data-test=track]");
        Assert.Equal("Garibaldi", facts.QuerySelector("h2")!.TextContent);
        Assert.Equal("Race · Slopestyle", facts.QuerySelector(".site-track__type")!.TextContent);
        Assert.Contains("FromSSX Tricky (Track Packs)", facts.TextContent, StringComparison.Ordinal);
        Assert.Contains("Race · Slopestyle Jam (Showoff runs count too)", facts.TextContent, StringComparison.Ordinal);
        Assert.DoesNotContain("Peak", facts.TextContent, StringComparison.Ordinal);
        Assert.EndsWith("art/tracks/generic.svg", facts.QuerySelector("img")!.GetAttribute("src"), StringComparison.Ordinal);

        var earlier = page.Find("[data-test=earlier]");
        Assert.Equal("leaderboards/race-tricky-00aa11bb22cc", earlier.QuerySelector("a")!.GetAttribute("href"));
        Assert.Contains("Version 00aa11bb22cc · 7 riders", earlier.TextContent, StringComparison.Ordinal);

        var asked = Requests.Select(r => r.Path).ToList();
        Assert.Contains("/i/v1/races?limit=10&board=race-tricky-3f9a1c2b7d10", asked);
        Assert.Contains("/i/v1/races?limit=10&board=slopestyle-tricky-3f9a1c2b7d10", asked);
        Assert.DoesNotContain(asked, a => a.Contains("track=", StringComparison.Ordinal));
        Assert.DoesNotContain(asked, a => a.Contains("00aa11bb22cc", StringComparison.Ordinal));   // no earlier version's races
    }

    [Fact]
    public void The_same_name_in_two_games_is_two_tracks_and_a_wrong_game_shows_nothing()
    {
        SignIn(1001, "Zephyr");
        UseHubPath("/i/v1/records", BoardsJson);
        UseHubPath("/i/v1/races", """{"items":[],"next":null}""");
        var page = Render<TrackPage>(p => p.Add(x => x.Pack, "ssx-2000").Add(x => x.Track, "snow-dream"));
        Assert.Contains("FromSSX (2000) (Track Packs)", page.Find("[data-test=track]").TextContent, StringComparison.Ordinal);
        Assert.Single(page.FindAll("[data-test=top-race-ssx-9988776655aa]"));
        Assert.Empty(page.FindAll("[data-test=top-race-tricky-5d6e7f809a1b]"));

        var before = Requests.Count;
        Render<TrackPage>(p => p.Add(x => x.Pack, "ssx3").Add(x => x.Track, "snow-jam"));
        Render<TrackPage>(p => p.Add(x => x.Pack, "on-tour").Add(x => x.Track, "garibaldi"));
        Assert.Equal(before, Requests.Count);                                      // never reaches the hub
        var none = Render<TrackPage>(p => p.Add(x => x.Pack, "tricky").Add(x => x.Track, "snow-jam"));
        Assert.Empty(none.FindAll("[data-test=track]"));                          // SSX 3's course isn't Tricky's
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
        Assert.Contains("earlier version's boards stay on its track page", tricky.Find("[data-test=earlier]").TextContent,
            StringComparison.Ordinal);
        Assert.Equal("art/tracks/generic.svg", garibaldi.QuerySelector(".tile__pic")!.GetAttribute("src"));

        NavigateTo("leaderboards?game=tricky&type=slopestyle");
        var slope = Render<LeaderboardsPage>();
        slope.WaitForElement("#boards");
        Assert.Equal(["Garibaldi"], slope.FindAll(".tile__title").Select(n => n.TextContent));
        Assert.Equal(["leaderboards/slopestyle-tricky-3f9a1c2b7d10?type=slopestyle"],     // round WRP: the filter goes
            slope.FindAll(".rec__link").Select(a => a.GetAttribute("href")));            // along, for the way back
    }

    [Fact]
    public void An_earlier_versions_board_says_so_and_links_its_track()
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
        Assert.Contains(page.FindAll(".site-links a"), a => a.GetAttribute("href") == "tracks/tricky/garibaldi"
            && a.TextContent == "The track: Garibaldi");
    }

    [Fact]
    public void A_pack_race_names_its_track_with_the_game_and_links_its_page()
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
        var link = page.Find("[data-test=track-link]");
        Assert.Equal("tracks/tricky/snowdream", link.GetAttribute("href"));
        Assert.Equal("More on Snowdream (SSX Tricky)", link.TextContent);
    }
}
