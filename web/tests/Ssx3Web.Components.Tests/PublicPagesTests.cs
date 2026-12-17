using System.Text.Json;
using Bunit;
using Microsoft.AspNetCore.Components;
using Microsoft.Extensions.DependencyInjection;
using Ssx3Web.Components.Pages;
using Ssx3Web.Components.Pages.Races;
using Ssx3Web.Components.Pages.Riders;
using Ssx3Web.Components.Site;
using Ssx3Web.Data;
using Ssx3Web.Hub;
using Xunit;
using static Ssx3Web.Components.Tests.FakeHub;

namespace Ssx3Web.Components.Tests;

/// <summary>
/// Round WB4 (WEB.md 4 "/races/{run_key}", "/riders/{name}", 5 "Race result", Q-WEB9): a race's result card (order,
/// gaps or times, DNF, badges, profile links, a match's heats), the profile setting in web.db, and the rider page
/// (recent races, hidden ones, the canonical name).
/// </summary>
public sealed class PublicPagesTests : HubTestContext
{
    private static CancellationToken Cancel => Xunit.TestContext.Current.CancellationToken;

    private const string RaceJson = """
        {"race":{"run_key":"r1","started_at":"2026-12-02T13:00:00Z","ended_at":"2026-12-02T13:04:07Z",
         "outcome":"finished","track":{"pack":-1,"location":0,"code":"ara1","title":"Snow Jam","type":"race","peak":null},
         "event":"race","event_name":"Race","format":"","from_lobby":false,"humans":3,"ai":1,"heats":1,
         "build":"aaa25bd6","build_label":"0.6.1-alpha","epoch":"alpha","board":"race-ara1","rules":{},"board_why":"",
         "riders":[
           {"slot":2,"ai":false,"name":"Twelve_Chars","name_at_time":"Twelve_Chars","deleted":false,"character":1,
            "character_name":"Mac","place":0,"finished":false,"dnf":true,"auto":false,"time_ms":-1,"score":-1,
            "match_total":null,"heats":[],"runs":[]},
           {"slot":0,"ai":false,"name":"Zephyr","name_at_time":"Zephyr","deleted":false,"character":2,
            "character_name":"Kaori","place":1,"finished":true,"dnf":false,"auto":false,"time_ms":116830,"score":-1,
            "match_total":null,"heats":[],"runs":[]},
           {"slot":1,"ai":false,"name":"Deleted rider","name_at_time":"Deleted rider","deleted":true,"character":3,
            "character_name":"Elise","place":3,"finished":true,"dnf":false,"auto":true,"time_ms":119000,"score":-1,
            "match_total":null,"heats":[],"runs":[]},
           {"slot":3,"ai":true,"name":"AI rider","name_at_time":"AI rider","deleted":false,"character":4,
            "character_name":"Psymon","place":2,"finished":true,"dnf":false,"auto":false,"time_ms":118200,"score":-1,
            "match_total":null,"heats":[],"runs":[]}]}}
        """;

    private const string MatchJson = """
        {"race":{"run_key":"m1","started_at":"2026-12-02T13:06:00Z","ended_at":"2026-12-02T13:14:00Z",
         "outcome":"finished","track":{"pack":-1,"location":9,"code":"aba1","title":"Crow's Nest","type":"bigair","peak":null},
         "event":"bigair","event_name":"Big Air","format":"showoff","from_lobby":true,"humans":2,"ai":0,"heats":2,
         "build":"aaa25bd6","build_label":"0.6.1-alpha","epoch":"alpha","board":null,"rules":{},"board_why":"a lobby",
         "riders":[
           {"slot":0,"ai":false,"name":"Zephyr","name_at_time":"Zephyr","deleted":false,"character":2,
            "character_name":"Kaori","place":2,"finished":true,"dnf":false,"auto":false,"time_ms":-1,"score":30000,
            "match_total":61000,"heats":[{"heat":1,"place":2,"value":30000,"dnf":false,"auto":false},
                                         {"heat":2,"place":1,"value":31000,"dnf":false,"auto":true}],"runs":[]},
           {"slot":1,"ai":false,"name":"Kestrel","name_at_time":"Kestrel","deleted":false,"character":1,
            "character_name":"Mac","place":1,"finished":true,"dnf":false,"auto":false,"time_ms":-1,"score":32000,
            "match_total":64000,"heats":[{"heat":1,"place":1,"value":32000,"dnf":false,"auto":false},
                                         {"heat":2,"place":2,"value":0,"dnf":true,"auto":false}],"runs":[]}]}}
        """;

    private static HubRaceDetail Race(string json) => JsonSerializer.Deserialize(json, HubJson.Default.HubRaceReply)!.Race;

    [Fact]
    public void A_race_lists_places_then_dnfs_with_the_winners_time_and_gaps()
    {
        var rows = RaceResult.Rows(Race(RaceJson), null, "zephyr");

        Assert.Equal(["Zephyr", "AI rider", "Deleted rider", "Twelve_Chars"], rows.Select(r => r.Name));
        Assert.Equal([1, 2, 3, (int?)null], rows.Select(r => r.Place));
        Assert.Equal(["1:56.83", "+0:01.37", "+0:02.17", "DNF"], rows.Select(r => r.Value));
        Assert.Equal([false, true, true, false], rows.Select(r => r.Gap));
        Assert.Equal([1, 4, 2, 3], rows.Select(r => r.Slot));
        Assert.True(rows[0].You);
        Assert.Equal(["riders/Zephyr", null, null, "riders/Twelve_Chars"], rows.Select(r => r.Href));
        Assert.True(rows[1].Ai);
        Assert.True(rows[2].Auto);

        var times = RaceResult.Rows(Race(RaceJson), RaceResult.Times, null);
        Assert.Equal(["1:56.83", "1:58.20", "1:59.00", "DNF"], times.Select(r => r.Value));
        Assert.DoesNotContain(times, r => r.You);
    }

    [Fact]
    public void A_match_shows_its_totals_and_each_heat()
    {
        var race = Race(MatchJson);
        var rows = RaceResult.Rows(race, null, null);
        Assert.Equal(["Kestrel", "Zephyr"], rows.Select(r => r.Name));
        Assert.Equal([HubFormatScore(64000), HubFormatScore(61000)], rows.Select(r => r.Value));
        Assert.Equal("#1 · " + HubFormatScore(31000) + " (AUTO)", RaceResult.Heat("bigair", race.Riders[0].Heats[1]));
        Assert.Equal("DNF", RaceResult.Heat("bigair", race.Riders[1].Heats[1]));
    }

    private static string HubFormatScore(long points) => Ssx3Web.Components.Hub.HubFormat.Score(points);

    [Fact]
    public async Task Old_website_choices_are_read_for_the_export_and_dropped()
    {
        // Round R4: the choice is the hub's; web.db's old rows stay until the rider chooses on the site (0.9.0's
        // deployment imports them first: web/deploy/README.md).
        var store = Services.GetRequiredService<ProfileStore>();
        Assert.Null(await store.OldChoiceAsync(1007, Cancel));
        await using (var connection = await Db.OpenAsync(Cancel))
        {
            await using var write = connection.CreateCommand();
            write.CommandText = "INSERT INTO profile_prefs (account_id, races_public, updated_at) VALUES (1007, 0, 'x');";
            await write.ExecuteNonQueryAsync(Cancel);
        }
        Assert.False(await store.OldChoiceAsync(1007, Cancel));
        Assert.Null(await store.OldChoiceAsync(1001, Cancel));
        Assert.True(await store.ForgetAsync(1007, Cancel));
        Assert.False(await store.ForgetAsync(1007, Cancel));
        Assert.Null(await store.OldChoiceAsync(1007, Cancel));
    }

    [Fact]
    public void The_race_page_shows_the_card_with_badges_links_and_the_view_tabs()
    {
        SignIn(1001, "Zephyr");
        UseHubPath("/i/v1/races/r1", RaceJson);
        var page = Render<RacePage>(p => p.Add(x => x.RunKey, "r1"));

        var rows = page.FindAll("[data-test=result] .hub-row");
        Assert.Equal(4, rows.Count);
        Assert.Contains("hub-row--you", rows[0].ClassName, StringComparison.Ordinal);
        Assert.Equal("riders/Zephyr", rows[0].QuerySelector("a")!.GetAttribute("href"));
        Assert.Null(rows[1].QuerySelector("a"));
        Assert.Contains("hub-row--ai", rows[1].ClassName, StringComparison.Ordinal);
        Assert.Equal(["Gaps", "Times"], page.FindAll(".hub-tab").Select(t => t.TextContent));
        Assert.Equal("page", page.FindAll(".hub-tab")[0].GetAttribute("aria-current"));
        Assert.Empty(page.FindAll("[data-test=heats]"));
        Assert.Contains("counts on the boards", page.Markup, StringComparison.Ordinal);
    }

    [Fact]
    public void A_showoff_match_names_its_winner_and_lists_the_heats()
    {
        SignIn(1001, "Zephyr");
        UseHubPath("/i/v1/races/m1", MatchJson);
        var page = Render<RacePage>(p => p.Add(x => x.RunKey, "m1"));

        Assert.Contains("Winner: Kestrel", page.Find("[data-test=result]").TextContent, StringComparison.Ordinal);
        Assert.Empty(page.FindAll(".hub-tab"));
        var heats = page.FindAll("[data-test=heats] tbody tr");
        Assert.Equal(["Kestrel", "Zephyr"], heats.Select(r => r.QuerySelector("td")!.TextContent));
        Assert.Contains("(AUTO)", heats[1].TextContent, StringComparison.Ordinal);
    }

    [Fact]
    public void An_events_page_says_event_and_lives_under_events()
    {
        // Round WE (WEB.md 6.19): "event" for a match of any kind (a race is only the Race mode); the address moved.
        SignIn(1001, "Zephyr");
        UseHubPath("/i/v1/races/m1", MatchJson.Replace("\"outcome\":\"finished\"", "\"outcome\":\"ended\"",
            StringComparison.Ordinal));
        var match = Render<RacePage>(p => p.Add(x => x.RunKey, "m1"));
        Assert.Equal("Event", match.Find(".hub-plate").TextContent);
        Assert.Equal("This event was ended early: the results are as they stood.",
            match.Find("[data-test=result] .site-notice").TextContent);
        Assert.Equal("events/a%20b%23c", RaceResult.Page("a b#c"));
        foreach (var outcome in new[] { "ended", "crashed", "called_off", "failed", "lost" })
        {
            Assert.DoesNotContain("race", RaceResult.Notice(outcome)!, StringComparison.OrdinalIgnoreCase);
        }

        UseHubPath("/i/v1/races/r1", RaceJson);
        var race = Render<RacePage>(p => p.Add(x => x.RunKey, "r1"));
        Assert.Equal(["events/r1?view=gaps", "events/r1?view=times"],
            race.FindAll(".hub-tab").Select(t => t.GetAttribute("href")));
    }

    private const string RacesJson = """
        {"items":[
          {"run_key":"r1","started_at":"2026-12-02T13:00:00Z","ended_at":"2026-12-02T13:04:07Z","outcome":"finished",
           "track":{"pack":-1,"location":0,"code":"ara1","title":"Snow Jam","type":"race","peak":null},"event":"race",
           "event_name":"Race","format":"","from_lobby":false,"humans":2,"ai":0,"heats":1,"build":"b","build_label":"",
           "epoch":"alpha","board":"race-ara1",
           "riders":[{"slot":0,"ai":false,"name":"Twelve_Chars","name_at_time":"Twelve_Chars","deleted":false,
             "character":1,"character_name":"Mac","place":2,"finished":true,"dnf":false,"auto":false,
             "time_ms":118000,"score":-1,"match_total":null},
             {"slot":1,"ai":false,"name":"Zephyr","name_at_time":"Zephyr","deleted":false,"character":2,
             "character_name":"Kaori","place":1,"finished":true,"dnf":false,"auto":false,"time_ms":116830,
             "score":-1,"match_total":null}]}],"next":null}
        """;

    private const string TwelveJson = """
        {"account":{"id":1007,"name":"Twelve_Chars","name_set":true,"provider":"discord",
         "created_at":"2026-12-01T10:07:00Z","invite":"fixture","banned":false,"ban_reason":"","lobby":null,
         "racing":false,"signed_in":false,"build":"","build_label":"","name_changed_at":null,
         "name_cooldown_until":null,"families":[{"id":"secret-family","device":"Discord","created_at":null,
         "last_used_at":"2026-12-11T10:00:00Z","expires_at":"2027-01-10T10:00:00Z"}]}}
        """;

    private void UseTwelve()
    {
        UseHubPath("/i/v1/accounts/by-name/Twelve_Chars", """{"status":"ok","id":1007,"name":"Twelve_Chars"}""");
        UseHubPath("/i/v1/accounts/by-name/twelve_chars", """{"status":"ok","id":1007,"name":"Twelve_Chars"}""");
        UseHubPath("/i/v1/accounts/1007", TwelveJson);
        UseHubPath("/i/v1/races", RacesJson);
        UseHubPath("/i/v1/accounts/1007/profile", ProfileJson.Profile("Twelve_Chars"));       // round R4
        UseHubPath("/i/v1/accounts/1007/records", ProfileJson.Bests());
    }

    [Fact]
    public void A_profile_shows_public_fields_and_recent_races_only()
    {
        SignIn(1030, "Slope23");
        UseTwelve();
        var page = Render<RiderPage>(p => p.Add(x => x.Name, "Twelve_Chars"));

        Assert.Contains("Twelve_Chars", page.Find("[data-test=rider] h2").TextContent, StringComparison.Ordinal);
        Assert.Contains("Member since 1 Dec 2026", page.Find("[data-test=rider]").TextContent, StringComparison.Ordinal);
        var row = page.Find("[data-test=recent] .hub-row");
        Assert.Equal("2", row.QuerySelector(".hub-place")!.TextContent.Replace("Place ", "", StringComparison.Ordinal));
        Assert.Equal("Snow Jam", row.QuerySelector(".hub-row__name")!.TextContent);
        Assert.Equal("Race · 2 riders · 2 Dec 2026", row.QuerySelector(".hub-row__detail")!.TextContent);
        Assert.Equal("1:58.00", row.QuerySelector(".hub-row__value")!.TextContent);
        Assert.NotNull(row.QuerySelector(".hub-slot-1"));
        Assert.Equal("events/r1", row.QuerySelector("a")!.GetAttribute("href"));
        Assert.DoesNotContain("secret-family", page.Markup, StringComparison.Ordinal);
        Assert.DoesNotContain("fixture", page.Markup, StringComparison.Ordinal);
        Assert.DoesNotContain("Discord", page.Markup, StringComparison.Ordinal);
    }

    [Fact]
    public void Hidden_stats_stay_hidden_from_others_and_shown_to_their_rider()
    {
        // Round R4: the hub decides ("Hide my stats", RANKED.md 7.4): for others it sends no totals, courses or
        // recent matches, and the page reads no races; the rider sees theirs, marked.
        UseTwelve();
        UseHubPath("/i/v1/accounts/1007/profile?viewer=1030", ProfileJson.Profile("Twelve_Chars", hidden: true));
        UseHubPath("/i/v1/accounts/1007/profile?viewer=1007", ProfileJson.Profile("Twelve_Chars", hidden: true,
            you: true));

        SignIn(1030, "Slope23");
        var other = Render<RiderPage>(p => p.Add(x => x.Name, "Twelve_Chars"));
        Assert.Equal("Twelve_Chars keeps their stats private.", other.Find("[data-test=private] p").TextContent.Trim());
        Assert.Empty(other.FindAll("[data-test=recent]"));
        Assert.Empty(other.FindAll("[data-test=totals]"));
        Assert.Empty(other.FindAll("[data-test=courses]"));
        Assert.DoesNotContain(Requests, r => r.Path.StartsWith("/i/v1/races", StringComparison.Ordinal));
        Assert.NotEmpty(other.FindAll("[data-test=bests] .hub-row"));      // records stay public
        Assert.NotNull(other.Find("[data-test=ranked]"));                  // and ranks

        SignIn(1007, "Twelve_Chars");
        var own = Render<RiderPage>(p => p.Add(x => x.Name, "Twelve_Chars"));
        Assert.Contains("Only you see your totals, courses and recent events", own.Find("[data-test=only-you]").TextContent,
            StringComparison.Ordinal);
        Assert.Single(own.FindAll("[data-test=recent] .hub-row"));
        Assert.NotNull(own.Find("[data-test=totals]"));
        Assert.Empty(own.FindAll("[data-test=private]"));
    }

    [Fact]
    public void Others_see_no_stats_when_the_profile_cant_be_read()
    {
        // Round R4: never what the rider may have hidden: the races aren't read either.
        UseTwelve();
        UseHubPath("/i/v1/accounts/1007/profile", """{"error":"internal","message":"x"}""",
            System.Net.HttpStatusCode.InternalServerError);
        SignIn(1030, "Slope23");
        var page = Render<RiderPage>(p => p.Add(x => x.Name, "Twelve_Chars"));
        Assert.NotNull(page.Find("[data-test=profile-unread]"));
        Assert.Contains("stats couldn't be read", page.Find("[data-test=private]").TextContent, StringComparison.Ordinal);
        Assert.Empty(page.FindAll("[data-test=recent]"));
        Assert.Equal(2, page.FindAll("[data-test=bests] .hub-row").Count);   // the bests from their own read
    }

    [Fact]
    public void A_name_in_another_case_goes_to_its_canonical_spelling()
    {
        SignIn(1030, "Slope23");
        UseTwelve();
        Render<RiderPage>(p => p.Add(x => x.Name, "twelve_chars"));
        Assert.EndsWith("/riders/Twelve_Chars", Services.GetRequiredService<NavigationManager>().Uri,
            StringComparison.Ordinal);
    }

    [Fact]
    public void Home_shows_a_signed_in_riders_last_race()
    {
        SignIn(1007, "Twelve_Chars");
        UseHub(FakeHub.StatusJson);
        UseTwelve();
        var home = Render<Home>();

        // Round WHB: a small card in the Online section; the profile and the download are the hero's buttons.
        var tile = home.Find("[data-test=last-race]");
        Assert.Equal("Snow Jam", tile.QuerySelector("h3")!.TextContent);
        Assert.Equal(["events/r1"], tile.QuerySelectorAll("a").Select(a => a.GetAttribute("href")));
        Assert.Equal(["get", "riders/Twelve_Chars"],
            home.FindAll("[data-test=hero] .home-actions a").Select(a => a.GetAttribute("href")));
    }

    [Fact]
    public void Home_says_when_a_rider_has_no_races_yet()
    {
        SignIn(1007, "Twelve_Chars");
        UseHub(FakeHub.StatusJson);
        UseHubPath("/i/v1/races", """{"items":[],"next":null}""");
        Assert.Contains("No events yet.", Render<Home>().Find("[data-test=last-race]").TextContent,
            StringComparison.Ordinal);
    }

    [Fact]
    public void Home_says_when_a_riders_races_cant_be_read()
    {
        SignIn(1007, "Twelve_Chars");
        Assert.Contains("couldn't be read", Render<Home>().Find("[data-test=last-race]").TextContent,
            StringComparison.Ordinal);
    }

    [Fact]
    public void Home_shows_guests_how_to_get_the_game()
    {
        UseHub(FakeHub.StatusJson);
        var home = Render<Home>();
        Assert.Equal(["Get SSX3+", "Sign in"],                                   // round WHB: the hero's buttons
            home.FindAll("[data-test=hero] .home-actions a").Select(a => a.TextContent.Trim()));
        Assert.Empty(home.FindAll("[data-test=last-race]"));
    }

    [Fact]
    public void A_profile_shows_the_riders_list_first_pick_first_when_the_hub_sends_one()
    {
        SignIn(1030, "Slope23");
        UseTwelve();
        UseHubPath("/i/v1/accounts/1007", TwelveJson.Replace("\"families\":", """
            "riders":[{"character":1,"name":"Kaori"},{"character":3,"name":"Mac"},{"character":8,"name":"Psymon"}],"families":
            """.Trim(), StringComparison.Ordinal));
        var page = Render<RiderPage>(p => p.Add(x => x.Name, "Twelve_Chars"));
        Assert.Equal("Riders: Kaori · Mac · Psymon", page.Find("[data-test=riders]").TextContent);
    }

    [Fact]
    public void A_profile_from_an_older_hub_has_no_riders_line()
    {
        SignIn(1030, "Slope23");
        UseTwelve();
        Assert.Empty(Render<RiderPage>(p => p.Add(x => x.Name, "Twelve_Chars")).FindAll("[data-test=riders]"));
    }

    [Fact]
    public void A_race_links_its_seasons_board_only()
    {
        // Round WT: the track pages are gone, so a race links its board and nothing more; a race off the boards none.
        SignIn(1001, "Zephyr");
        UseHubPath("/i/v1/races/r1", RaceJson);
        var page = Render<RacePage>(p => p.Add(x => x.RunKey, "r1"));
        var links = page.Find("[data-test=board-link]").ParentElement!.QuerySelectorAll("a");
        Assert.Equal(["leaderboards/race-ara1?epoch=alpha"], links.Select(a => a.GetAttribute("href")));
        Assert.Equal("Its board", links[0].TextContent);
        Assert.Empty(page.FindAll("a[href^='tracks']"));

        UseHubPath("/i/v1/races/r2",
            RaceJson.Replace("\"board\":\"race-ara1\",", "\"board\":null,", StringComparison.Ordinal));
        Assert.Empty(Render<RacePage>(p => p.Add(x => x.RunKey, "r2")).FindAll("[data-test=board-link]"));
    }
}
