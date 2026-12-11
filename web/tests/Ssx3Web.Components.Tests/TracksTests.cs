using Bunit;
using Ssx3Web.Components.Pages.Races;
using Ssx3Web.Components.Pages.Tracks;
using Ssx3Web.Components.Site;
using Ssx3Web.Hub;
using Xunit;

namespace Ssx3Web.Components.Tests;

/// <summary>
/// Round WB5b (WEB.md 4 "/tracks/{track}", 6.8): the tracks: slugs and illustrations, the catalogue grouped by course,
/// the index's cards, a track's facts, top 5s and recent races (each with its winner), and the links into a track.
/// </summary>
public sealed class TracksTests : HubTestContext
{
    private const string BoardsJson = """
        {"epoch":"alpha","epochs":[{"id":"alpha","label":"Alpha","started_at":"2026-12-10T15:00:00Z","ended_at":null,"current":true}],
         "boards":[
          {"id":"race-ara1","game":"ssx3","pack":-1,"location":0,"code":"ARA1","type":"race","peak":1,"event":"race",
           "event_name":"Race","format":"","title":"Snow Jam","name":"Snow Jam - Race","kind":"time_ms","better":"lower",
           "entries":30,"updated_at":"2026-12-10T15:20:31Z"},
          {"id":"bigair-aba1","game":"ssx3","pack":-1,"location":8,"code":"ABA1","type":"bigair","peak":1,"event":"bigair",
           "event_name":"Big Air","format":"jam","title":"Crow's Nest","name":"Crow's Nest - Big Air","kind":"score",
           "better":"higher","entries":0,"updated_at":null},
          {"id":"race-bca1","game":"ssx3","pack":-1,"location":14,"code":"BCA1","type":"backcountry","peak":1,
           "event":"race","event_name":"Race","format":"","title":"Happiness","name":"Happiness - Race","kind":"time_ms",
           "better":"lower","entries":0,"updated_at":null},
          {"id":"bcjam-bca1","game":"ssx3","pack":-1,"location":14,"code":"BCA1","type":"backcountry","peak":1,
           "event":"bcjam","event_name":"Backcountry Jam","format":"jam","title":"Happiness",
           "name":"Happiness - Backcountry Jam","kind":"score","better":"higher","entries":0,"updated_at":null},
          {"id":"peakrace-bca1","game":"ssx3","pack":-1,"location":14,"code":"BCA1","type":"marathon","peak":1,
           "event":"peakrace","event_name":"Peak Race","format":"","title":"Peak 1","name":"Peak 1 Race",
           "kind":"time_ms","better":"lower","entries":0,"updated_at":null}]}
        """;

    private const string TopJson = """
        {"board":{"id":"race-ara1","game":"ssx3","pack":-1,"location":0,"code":"ARA1","type":"race","peak":1,
          "event":"race","event_name":"Race","format":"","title":"Snow Jam","name":"Snow Jam - Race","kind":"time_ms",
          "better":"lower","entries":30,"updated_at":"2026-12-10T15:20:31Z"},
         "epoch":"alpha","total":30,"offset":0,"limit":5,
         "rows":[{"rank":1,"run_id":11,"name":"Zephyr","deleted":false,"character":4,"character_name":"Zoe",
           "value":116830,"at":"2026-12-10T15:20:31Z","build":"b","build_label":"","epoch":"alpha",
           "run_key":"race11_1_20261210-151812","heat":1,"format":"race","you":true},
          {"rank":2,"run_id":12,"name":"Kestrel","deleted":false,"character":2,"character_name":"Kaori",
           "value":118000,"at":"2026-12-10T15:20:31Z","build":"b","build_label":"","epoch":"alpha",
           "run_key":"race12_1_20261210-151812","heat":1,"format":"race","you":false}],
         "around":null,"viewer_row":null}
        """;

    private const string RacesJson = """
        {"items":[
          {"run_key":"r1","started_at":"2026-12-02T13:00:00Z","ended_at":"2026-12-02T13:04:07Z","outcome":"finished",
           "track":{"pack":-1,"location":0,"code":"ARA1","title":"Snow Jam","type":"race","peak":1},"event":"race",
           "event_name":"Race","format":"","from_lobby":false,"humans":2,"ai":1,"heats":1,"build":"b","build_label":"",
           "epoch":"alpha","board":"race-ara1",
           "riders":[{"slot":0,"ai":true,"name":"","name_at_time":"","deleted":false,"character":1,
             "character_name":"Mac","place":0,"finished":false,"dnf":true,"auto":false,"time_ms":-1,"score":-1,
             "match_total":null},
             {"slot":2,"ai":false,"name":"Zephyr","name_at_time":"Zephyr","deleted":false,"character":2,
             "character_name":"Kaori","place":1,"finished":true,"dnf":false,"auto":false,"time_ms":116830,
             "score":-1,"match_total":null}]},
          {"run_key":"r0","started_at":"2026-12-01T13:00:00Z","ended_at":null,"outcome":"ended",
           "track":{"pack":-1,"location":0,"code":"ARA1","title":"Snow Jam","type":"race","peak":1},"event":"race",
           "event_name":"Race","format":"","from_lobby":true,"humans":1,"ai":0,"heats":1,"build":"b","build_label":"",
           "epoch":"alpha","board":null,
           "riders":[{"slot":0,"ai":false,"name":"Kestrel","name_at_time":"Kestrel","deleted":false,"character":1,
             "character_name":"Mac","place":0,"finished":false,"dnf":true,"auto":false,"time_ms":-1,"score":-1,
             "match_total":null}]}],"next":null}
        """;

    [Fact]
    public void Slugs_illustrations_and_links_follow_the_titles()
    {
        Assert.Equal("crows-nest", TrackText.Slug("Crow's Nest"));
        Assert.Equal("r-and-b", TrackText.Slug("R&B"));
        Assert.Equal("much-2-much", TrackText.Slug("Much-2-Much"));
        Assert.Equal("all-peak", TrackText.Slug("All Peak"));
        Assert.True(TrackText.IsSlug("snow-jam"));
        Assert.False(TrackText.IsSlug("Snow-Jam"));
        Assert.False(TrackText.IsSlug("../x"));
        Assert.Equal("art/tracks/snow-jam.svg", TrackText.Art("snow-jam"));
        Assert.Equal("art/tracks/generic.svg", TrackText.Art("a-pack-track"));
        Assert.Equal("tracks/peak-1", TrackText.Page(new HubTrack(-1, 14, "BCA1", "Peak 1", "marathon", 1)));
        Assert.Null(TrackText.Page(new HubTrack(3, 0, "", "A pack's track", "race", null)));   // Track Packs: later (A7)
    }

    [Fact]
    public void The_catalogue_groups_into_one_track_per_course()
    {
        var boards = System.Text.Json.JsonSerializer.Deserialize(BoardsJson, HubJson.Default.HubBoards)!.Boards;
        var tracks = TrackText.Tracks(boards);
        Assert.Equal(["snow-jam", "crows-nest", "happiness", "peak-1"], tracks.Select(t => t.Slug));
        Assert.Equal(["race-bca1", "bcjam-bca1"], tracks[2].Boards.Select(b => b.Id));   // one course, two boards
    }

    [Fact]
    public void The_index_shows_a_card_per_track_grouped_by_type()
    {
        SignIn(1001, "Zephyr");
        UseHubPath("/i/v1/records", BoardsJson);
        var page = Render<TracksPage>();
        Assert.Equal(["Snow Jam"], page.FindAll("[data-test=type-race] .hub-trackcard__name").Select(n => n.TextContent));
        Assert.Equal("tracks/crows-nest", page.Find("[data-test=type-bigair] a").GetAttribute("href"));
        Assert.EndsWith("art/tracks/peak-1.svg", page.Find("[data-test=type-marathon] img").GetAttribute("src"),
            StringComparison.Ordinal);
        Assert.Equal(["Race", "Big Air", "Backcountry", "Marathon"], page.FindAll("h2").Select(h => h.TextContent));
        Assert.Equal("Peak 1", page.Find("[data-test=type-race] .hub-trackcard__meta").TextContent.Trim());
        Assert.Equal("", page.Find("[data-test=type-marathon] .hub-trackcard__meta").TextContent.Trim());   // "Peak 1" is its title
    }

    [Fact]
    public void A_track_shows_its_facts_top_5_and_recent_races_with_each_winner()
    {
        SignIn(1001, "Zephyr");
        UseHubPath("/i/v1/records", BoardsJson);
        UseHubPath("/i/v1/records/race-ara1", TopJson);
        UseHubPath("/i/v1/races", RacesJson);
        var page = Render<TrackPage>(p => p.Add(x => x.Track, "snow-jam"));

        Assert.Equal("Snow Jam", page.Find("[data-test=track] h2").TextContent);
        Assert.EndsWith("art/tracks/snow-jam.svg", page.Find("[data-test=track] img").GetAttribute("src"),
            StringComparison.Ordinal);
        Assert.Contains("Last run on the boards10 Dec 2026", page.Find("[data-test=track] dl").TextContent,
            StringComparison.Ordinal);
        var top = page.Find("[data-test=top-race-ara1]");
        Assert.Contains("Top 5 · 30 riders · fastest first", top.TextContent, StringComparison.Ordinal);
        Assert.Equal(["Zephyr", "Kestrel"], top.QuerySelectorAll(".hub-row__name a").Select(a => a.TextContent.Trim()));
        Assert.Single(top.QuerySelectorAll(".hub-badge"));                      // "You" on the viewer's row
        Assert.Equal("leaderboards/race-ara1", top.QuerySelector(".site-actions a")!.GetAttribute("href"));

        var recent = page.FindAll("[data-test=recent] .hub-row");
        Assert.Equal(2, recent.Count);
        Assert.Contains("Zephyr", recent[0].TextContent, StringComparison.Ordinal);   // the winner, not the AI's DNF
        Assert.Contains("1:56.83", recent[0].TextContent, StringComparison.Ordinal);
        Assert.Contains("No finisher", recent[1].TextContent, StringComparison.Ordinal);
        Assert.Equal("races/r1", recent[0].QuerySelector("a")!.GetAttribute("href"));

        var asked = Requests.Select(r => r.Path).ToList();
        Assert.Contains("/i/v1/records/race-ara1?page=1&limit=5&viewer=1001", asked);
        Assert.Contains("/i/v1/races?limit=10&track=ARA1&event=race", asked);
    }

    [Fact]
    public void A_backcountry_track_reads_both_of_its_events_races_and_says_so_when_a_board_is_empty()
    {
        SignIn(1001, "Zephyr");
        UseHubPath("/i/v1/records", BoardsJson);
        UseHubPath("/i/v1/races", """{"items":[],"next":null}""");
        var page = Render<TrackPage>(p => p.Add(x => x.Track, "happiness"));
        var asked = Requests.Select(r => r.Path).ToList();
        Assert.Contains("/i/v1/races?limit=10&track=BCA1&event=race", asked);
        Assert.Contains("/i/v1/races?limit=10&track=BCA1&event=bcjam", asked);
        Assert.DoesNotContain(asked, a => a.Contains("event=peakrace", StringComparison.Ordinal));
        Assert.Contains("Race · Jam (Showoff runs count too)", page.Find("[data-test=track] dl").TextContent,
            StringComparison.Ordinal);
        Assert.Contains("couldn't be read", page.Find("[data-test=top-race-bca1]").TextContent, StringComparison.Ordinal);
        Assert.Contains("No races recorded here yet.", page.Find("[data-test=recent]").TextContent, StringComparison.Ordinal);
    }

    [Fact]
    public void An_address_that_isnt_a_slug_never_reaches_the_hub_and_an_unknown_track_shows_nothing()
    {
        SignIn(1001, "Zephyr");
        UseHubPath("/i/v1/records", BoardsJson);
        Render<TrackPage>(p => p.Add(x => x.Track, "Snow Jam"));
        Assert.Empty(Requests);
        var page = Render<TrackPage>(p => p.Add(x => x.Track, "no-such-track"));
        Assert.Empty(page.FindAll("[data-test=track]"));
        Assert.Equal(["/i/v1/records"], Requests.Select(r => r.Path));
    }
}
