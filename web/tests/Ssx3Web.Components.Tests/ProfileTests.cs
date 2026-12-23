using System.Net;
using Bunit;
using Microsoft.AspNetCore.Components;
using Microsoft.Extensions.DependencyInjection;
using Ssx3Web.Components.Pages.Account;
using Ssx3Web.Components.Pages.Legal;
using Ssx3Web.Components.Pages.Ranked;
using Ssx3Web.Components.Pages.Riders;
using Ssx3Web.Components.Site;
using Ssx3Web.Data;
using Xunit;
using static Ssx3Web.Components.Tests.FakeHub;
using static Ssx3Web.Components.Tests.ProfileJson;

namespace Ssx3Web.Components.Tests;

/// <summary>
/// Round R4 (RANKED.md 3.1, 5.5, 6.5, 7.4; SOCIAL.md 8; WEB.md 6.12): a rider profile's parts (the header, each
/// ladder's state: ranked, placement, Champion and its gate, the small ladder's note; the seasons, records,
/// courses and their order, totals, recent races' rank points), the ladder page (podium, places, around you, seasons,
/// the empty Freestyle ladder, addresses), the account's "Hide my stats" through the hub, and the privacy page's words.
/// Round UR (RANKED.md 19; WEB.md 6.13): Race and Freestyle, every rated match's points (a private lobby's too), no
/// level gate, /ranked/showoff and /ranked/trick gone (SiteEndpoints' 301s: the e2e). Round LM: the divisions count
/// upward (III the best). Round K19: the career's medals per rider. Made-up riders only.
/// </summary>
public sealed class ProfileTests : HubTestContext
{
    private static CancellationToken Cancel => Xunit.TestContext.Current.CancellationToken;

    private const string TwelveAccount = """
        {"account":{"id":1007,"name":"Twelve_Chars","name_set":true,"provider":"discord",
         "created_at":"2026-12-01T10:07:00Z","invite":"x","banned":false,"ban_reason":"","lobby":null,
         "racing":false,"signed_in":false,"build":"","build_label":"","name_changed_at":null,
         "name_cooldown_until":null,"families":[]}}
        """;

    private const string Races = """
        {"items":[
          {"run_key":"r1","started_at":"2026-12-02T13:00:00Z","ended_at":"2026-12-02T13:04:07Z","outcome":"finished",
           "track":{"pack":-1,"location":0,"code":"ara1","title":"Snow Jam","type":"race","peak":null},"event":"race",
           "event_name":"Race","format":"","from_lobby":false,"humans":2,"ai":0,"heats":1,"build":"b","build_label":"",
           "epoch":"alpha","board":"race-ara1",
           "riders":[{"slot":0,"ai":false,"name":"Twelve_Chars","name_at_time":"Twelve_Chars","deleted":false,
             "character":1,"character_name":"Mac","place":2,"finished":true,"dnf":false,"auto":false,
             "time_ms":118000,"score":-1,"match_total":null}]},
          {"run_key":"r2","started_at":"2026-12-02T12:50:00Z","ended_at":"2026-12-02T12:53:00Z","outcome":"finished",
           "track":{"pack":-1,"location":3,"code":"aba1","title":"Crow's Nest","type":"bigair","peak":null},
           "event":"bigair","event_name":"Big Air","format":"jam","from_lobby":true,"humans":3,"ai":0,"heats":1,
           "build":"b","build_label":"","epoch":"alpha","board":"bigair-aba1",
           "riders":[{"slot":0,"ai":false,"name":"Twelve_Chars","name_at_time":"Twelve_Chars","deleted":false,
             "character":1,"character_name":"Mac","place":1,"finished":true,"dnf":false,"auto":false,
             "time_ms":-1,"score":35000,"match_total":null}]},
          {"run_key":"r3","started_at":"2026-12-02T12:40:00Z","ended_at":"2026-12-02T12:44:00Z","outcome":"finished",
           "track":{"pack":-1,"location":0,"code":"ara1","title":"Snow Jam","type":"race","peak":null},"event":"race",
           "event_name":"Race","format":"","from_lobby":false,"humans":1,"ai":5,"heats":1,"build":"b","build_label":"",
           "epoch":"alpha","board":"race-ara1",
           "riders":[{"slot":0,"ai":false,"name":"Twelve_Chars","name_at_time":"Twelve_Chars","deleted":false,
             "character":1,"character_name":"Mac","place":1,"finished":true,"dnf":false,"auto":false,
             "time_ms":117000,"score":-1,"match_total":null}]}],"next":null}
        """;

    private IRenderedComponent<RiderPage> Open(string profile, string? address = null, long viewer = 1030)
    {
        SignIn(viewer, viewer == 1007 ? "Twelve_Chars" : "Slope23");
        UseHubPath("/i/v1/accounts/by-name/Twelve_Chars", """{"status":"ok","id":1007,"name":"Twelve_Chars"}""");
        UseHubPath("/i/v1/accounts/1007", TwelveAccount);
        UseHubPath("/i/v1/races", Races);
        UseHubPath("/i/v1/accounts/1007/records", Bests());
        UseHubPath("/i/v1/accounts/1007/profile", profile);
        if (address is not null)
        {
            NavigateTo(address);
        }
        return Render<RiderPage>(p => p.Add(x => x.Name, "Twelve_Chars"));
    }

    private static string Text(IRenderedComponent<RiderPage> page, string test) =>
        string.Join(' ', page.Find($"[data-test={test}]").TextContent.Split((char[]?)null,
            StringSplitOptions.RemoveEmptyEntries));

    [Fact]
    public void The_header_has_the_level_in_its_frame_the_title_main_rider_featured_record_and_ranks()
    {
        var page = Open(Profile("Twelve_Chars", level: 23, frame: "ice",
            race: Ladder("ranked", "Gold II", 842, 42, matches: 14, wins: 3, peak: "Gold III", peakRp: 905),
            freestyle: Ladder("placement", played: 2, matches: 2, wins: 1)));

        var hex = page.Find("[data-test=rider] .hub-hex");
        Assert.Equal("Level 23, Ice frame", hex.GetAttribute("aria-label"));
        Assert.Contains("hub-hex--ice", hex.ClassName, StringComparison.Ordinal);
        Assert.Equal("23", hex.QuerySelector(".hub-hex__value")!.TextContent);
        Assert.Equal("Fresh Tracks", page.Find("[data-test=title]").TextContent);
        Assert.Equal("Level 23", page.Find("[data-test=level]").TextContent);
        Assert.Equal("Main rider: Zoe", page.Find("[data-test=main]").TextContent);
        Assert.Contains("prof-banner--3", page.Find(".prof-head").ClassName, StringComparison.Ordinal);
        var featured = page.Find("[data-test=featured]");
        Assert.Equal(["leaderboards/race-ara1", "events/race41_1_20261202-130000"],
            featured.QuerySelectorAll("a").Select(a => a.GetAttribute("href")));
        Assert.Contains("#1 of 30", featured.TextContent, StringComparison.Ordinal);
        Assert.Equal(["Race: Gold II , Peak Gold III", "Freestyle: Placement 2 / 5"],
            page.FindAll("[data-test=head-ranks] li").Select(li => string.Join(' ', li.Children.Select(c => c.TextContent.Trim()))));
        Assert.Empty(page.FindAll("[data-test=xp]"));            // others never see XP numbers
    }

    [Fact]
    public void The_rider_sees_their_own_xp_and_next_unlock()
    {
        var page = Open(Profile("Twelve_Chars", you: true), viewer: 1007);
        Assert.StartsWith("336 / 900 XP to level 7 · next: Carver at level 7", Text(page, "xp"), StringComparison.Ordinal);
        // Round UR: no level gate, so a hub that still names Ranked as an unlock isn't echoed.
        var gate = Open(Profile("Twelve_Chars", you: true, level: 3, nextKind: "ranked"), viewer: 1007);
        Assert.DoesNotContain("next:", Text(gate, "xp"), StringComparison.Ordinal);
    }

    private static string WithMedals(string profile, string medals) => profile[..^1] + $",\"medals_won\":{medals}}}";

    [Fact]
    public void Career_medals_are_a_table_per_rider_and_hide_with_the_stats()
    {
        const string won = """
            [{"character":4,"character_name":"Zoe","race":{"platinum":0,"gold":12,"silver":3,"bronze":0},
              "freestyle":{"platinum":2,"gold":1104,"silver":0,"bronze":0},
              "rivals":{"platinum":0,"gold":5,"silver":1,"bronze":0},
              "peak_runs":{"platinum":0,"gold":0,"silver":0,"bronze":7}},
             {"character":5,"character_name":"Griff","race":{"platinum":0,"gold":1,"silver":0,"bronze":0},
              "freestyle":{"platinum":0,"gold":0,"silver":0,"bronze":0},
              "rivals":{"platinum":0,"gold":0,"silver":0,"bronze":0},
              "peak_runs":{"platinum":0,"gold":0,"silver":0,"bronze":0}}]
            """;
        var page = Open(WithMedals(Profile("Twelve_Chars"), won));
        var riders = page.FindAll("[data-test=medals] table");
        Assert.Equal(["Zoe", "Griff"], riders.Select(t => t.QuerySelector("caption")!.TextContent));
        Assert.Equal(["Platinum", "Gold", "Silver", "Bronze"],
            riders[0].QuerySelectorAll("thead th").Select(h => h.TextContent));
        Assert.Equal(["Race 0 12 3 0", "Freestyle 2 1,104 0 0", "Rivals 0 5 1 0", "Peak runs 0 0 0 7"],
            riders[0].QuerySelectorAll("tbody tr")
                .Select(r => string.Join(' ', r.Children.Select(c => c.TextContent))));

        Assert.Empty(Open(Profile("Twelve_Chars")).FindAll("[data-test=medals]"));     // a hub without the mode
        Assert.Empty(Open(WithMedals(Profile("Twelve_Chars"), "[]")).FindAll("[data-test=medals]"));       // none won
        Assert.Empty(Open(WithMedals(Profile("Twelve_Chars", hidden: true), "null")).FindAll("[data-test=medals]"));
    }

    [Fact]
    public void A_ranked_ladder_shows_its_points_bar_matches_wins_and_peak()
    {
        var page = Open(Profile("Twelve_Chars",
            race: Ladder("ranked", "Gold II", 842, 42, matches: 14, wins: 3, peak: "Gold III", peakRp: 905)));
        var race = page.Find("[data-test=ladder-race]");
        Assert.Equal("Gold II", race.QuerySelector("[data-test=rank]")!.TextContent.Trim());
        Assert.Contains("hub-rank--gold", race.QuerySelector("[data-test=rank]")!.ClassName, StringComparison.Ordinal);
        Assert.Equal("842 RP", race.QuerySelector("[data-test=rp]")!.TextContent);
        Assert.Equal("42", race.QuerySelector(".prof-bar__fill")!.GetAttribute("width"));
        Assert.Contains("42 / 100 in Gold II", race.TextContent, StringComparison.Ordinal);
        Assert.Contains("Matches14", race.QuerySelector(".prof-ladder__facts")!.TextContent.Replace(" ", "",
            StringComparison.Ordinal), StringComparison.Ordinal);
        Assert.Equal("Gold III (905 RP)", race.QuerySelector("[data-test=peak]")!.TextContent);
        Assert.Contains("Wins3", race.QuerySelector(".prof-ladder__facts")!.TextContent.Replace(" ", "",
            StringComparison.Ordinal), StringComparison.Ordinal);
        var trick = page.Find("[data-test=ladder-freestyle]");
        Assert.Equal("Freestyle", trick.QuerySelector("h3")!.TextContent);
        Assert.Contains("No rated Freestyle matches this season.", trick.TextContent, StringComparison.Ordinal);
        Assert.Equal(["ranked", "ranked/freestyle"],
            page.FindAll(".prof-ladder-links a").Select(a => a.GetAttribute("href")));
        Assert.Equal(["The Race ladder", "The Freestyle ladder"],
            page.FindAll(".prof-ladder-links a").Select(a => a.TextContent));
        Assert.Equal("Ranks", page.Find("[data-test=ranked] h2").TextContent.Trim());
    }

    [Fact]
    public void Placement_counts_the_matches_left()
    {
        var page = Open(Profile("Twelve_Chars", freestyle: Ladder("placement", played: 2, matches: 2, wins: 1)));
        var trick = page.Find("[data-test=ladder-freestyle]");
        Assert.Equal("Placement 2 / 5", trick.QuerySelector("[data-test=placement]")!.TextContent);
        Assert.Contains("3 more rated matches place this rider.", trick.TextContent, StringComparison.Ordinal);
        Assert.Empty(trick.QuerySelectorAll("[data-test=rp]"));
        var own = Open(Profile("Twelve_Chars", you: true, freestyle: Ladder("placement", played: 4, matches: 4)),
            viewer: 1007);
        Assert.Contains("One more rated match places you.", own.Find("[data-test=ladder-freestyle]").TextContent,
            StringComparison.Ordinal);
    }

    [Fact]
    public void No_level_gate_an_old_hubs_locked_reads_as_unranked()
    {
        var page = Open(Profile("Twelve_Chars", level: 3, race: Ladder("locked"), freestyle: Ladder("locked")));
        Assert.Empty(page.FindAll("[data-test=locked]"));
        Assert.Equal(2, page.FindAll("[data-test=unranked]").Count);
        Assert.Contains("prof-ladder--unranked", page.Find("[data-test=ladder-race]").ClassName,
            StringComparison.Ordinal);
        Assert.Equal(["Race:Unranked", "Freestyle:Unranked"],
            page.FindAll("[data-test=head-ranks] li").Select(li => li.TextContent.Trim()));
        Assert.DoesNotContain("level 5", page.Markup, StringComparison.Ordinal);
        Assert.DoesNotContain("Locked", page.Markup, StringComparison.Ordinal);
    }

    [Fact]
    public void Champion_shows_its_number_and_the_gate_what_is_left()
    {
        var champion = Open(Profile("Twelve_Chars", placedRace: 14,
            race: Ladder("ranked", "Champion", 1637, 137, matches: 40, wins: 19, championPlace: 2)));
        var race = champion.Find("[data-test=ladder-race]");
        Assert.Equal("Champion #2", race.QuerySelector("[data-test=rank]")!.TextContent.Trim());
        Assert.Contains("hub-rank--champion", race.QuerySelector("[data-test=rank]")!.ClassName, StringComparison.Ordinal);
        Assert.Equal("100", race.QuerySelector(".prof-bar__fill")!.GetAttribute("width"));
        Assert.Contains("137 RP into Champion", race.TextContent, StringComparison.Ordinal);
        Assert.Empty(champion.FindAll("[data-test=few]"));       // 14 placed: no note

        var gated = Open(Profile("Twelve_Chars",
            race: Ladder("ranked", "Diamond III", 1530, 100, matches: 9, wins: 6, gate: Gate(3, 9))));
        Assert.Equal("Diamond III: Champion at 8 opponents, 3 so far and 20 matches, 9 so far.",
            gated.Find("[data-test=gate]").TextContent);
    }

    [Fact]
    public void A_small_ladder_says_how_few_it_ranks()
    {
        var page = Open(Profile("Twelve_Chars", placedRace: 3, placedFreestyle: 0,
            race: Ladder("ranked", "Gold III", 879, 79, matches: 6, wins: 3)));
        Assert.Equal("Alpha: ranks among 3 riders", page.Find("[data-test=ladder-race] [data-test=few]").TextContent);
        Assert.Empty(page.FindAll("[data-test=ladder-freestyle] [data-test=few]"));       // nobody placed: no note
        var one = Open(Profile("Twelve_Chars", placedRace: 1, race: Ladder("ranked", "Gold III", 879, 79)));
        Assert.Equal("Alpha: ranks among 1 rider", one.Find("[data-test=few]").TextContent);
    }

    [Fact]
    public void A_banned_rider_shows_without_ranks()
    {
        var page = Open(Profile("Twelve_Chars", banned: true));
        Assert.Empty(page.FindAll("[data-test=ranked]"));
        Assert.Empty(page.FindAll("[data-test=head-ranks]"));
        Assert.NotNull(page.Find("[data-test=bests]"));
    }

    [Fact]
    public void Past_seasons_are_a_table_whose_rows_open_that_season()
    {
        var page = Open(Profile("Twelve_Chars", pastSeason: true,
            race: Ladder("ranked", "Gold III", 879, 79, peak: "Gold III")), "riders/Twelve_Chars?sort=name");
        var rows = page.FindAll("[data-test=seasons] tbody tr");
        Assert.Equal(["Alpha", "Preseason"], rows.Select(r => r.QuerySelector("th")!.TextContent));
        Assert.Equal("riders/Twelve_Chars?sort=name", rows[0].QuerySelector("a")!.GetAttribute("href"));
        Assert.Equal("page", rows[0].QuerySelector("a")!.GetAttribute("aria-current"));
        Assert.Equal("riders/Twelve_Chars?season=preseason&sort=name", rows[1].QuerySelector("a")!.GetAttribute("href"));
        Assert.Equal(["Peak Gold III so far", "-"], rows[0].QuerySelectorAll("td").Select(d => d.TextContent));
        Assert.Equal("Final Silver III · peak Gold I", rows[1].QuerySelector("td")!.TextContent);
        Assert.Equal(["Season", "Race", "Freestyle"],
            page.FindAll("[data-test=seasons] thead th").Select(h => h.TextContent));
        var plain = Open(Profile("Twelve_Chars"));
        Assert.Empty(plain.FindAll("[data-test=seasons]"));      // one season: no table
    }

    [Fact]
    public void A_season_the_hub_doesnt_know_is_404_and_a_known_one_is_asked_for()
    {
        UseHubPath("/i/v1/accounts/1007/profile?viewer=1030&season=nope", """{"error":"not_found","message":"x"}""",
            HttpStatusCode.NotFound);
        var gone = Open(Profile("Twelve_Chars"), "riders/Twelve_Chars?season=nope");
        Assert.Empty(gone.FindAll("[data-test=rider]"));         // the page answers 404 (e2e checks the status)
        Assert.DoesNotContain(Requests, r => r.Path.StartsWith("/i/v1/races", StringComparison.Ordinal));

        Open(Profile("Twelve_Chars"), "riders/Twelve_Chars?season=preseason");
        Assert.Contains(Requests, r => r.Path == "/i/v1/accounts/1007/profile?viewer=1030&season=preseason");
    }

    [Fact]
    public void Records_show_the_top_five_then_all_of_them()
    {
        var page = Open(Profile("Twelve_Chars"));
        Assert.Single(page.FindAll("[data-test=bests] .hub-rows")[0].Children);
        var all = page.Find("[data-test=all-records]");
        Assert.Equal("All 2 records", all.QuerySelector("summary")!.TextContent);
        Assert.Equal("Crow's Nest - Big Air", all.QuerySelector(".hub-row__name a")!.TextContent);
    }

    [Fact]
    public void Courses_are_a_table_ordered_by_links()
    {
        var page = Open(Profile("Twelve_Chars"));
        var rows = page.FindAll("[data-test=courses] tbody tr");
        Assert.Equal(["Snow Jam", "Garibaldi"], rows.Select(r => r.QuerySelector(".prof-courses__name a")!.TextContent));
        Assert.Equal(["leaderboards#tile-ssx3-snow-jam", "leaderboards?game=tricky#tile-tricky-garibaldi"],    // WT
            rows.Select(r => r.QuerySelector(".prof-courses__name a")!.GetAttribute("href")));
        Assert.Contains("Race · SSX Tricky", rows[1].TextContent, StringComparison.Ordinal);
        var cells = rows[0].QuerySelectorAll("td").Select(d => d.TextContent.Trim()).ToList();
        Assert.Equal("20", cells[0]);
        Assert.StartsWith("1:56.83", cells[3], StringComparison.Ordinal);
        Assert.Contains("#3 of 30", cells[3], StringComparison.Ordinal);
        Assert.Equal("4 h 3 min", cells[4]);
        Assert.Equal("-", rows[1].QuerySelectorAll("td")[3].TextContent.Trim());
        Assert.Equal("leaderboards/race-ara1", rows[0].QuerySelector("td a")!.GetAttribute("href"));
        var sorts = page.FindAll("[data-test=sort] a");
        Assert.Equal(["riders/Twelve_Chars#courses", "riders/Twelve_Chars?sort=best#courses",
            "riders/Twelve_Chars?sort=time#courses", "riders/Twelve_Chars?sort=name#courses"],
            sorts.Select(a => a.GetAttribute("href")));
        Assert.Equal("page", sorts[0].GetAttribute("aria-current"));

        var byName = Open(Profile("Twelve_Chars"), "riders/Twelve_Chars?sort=name");
        Assert.Equal(["Garibaldi", "Snow Jam"],
            byName.FindAll("[data-test=courses] tbody tr .prof-courses__name a").Select(a => a.TextContent));
        Assert.Equal("page", byName.FindAll("[data-test=sort] a")[3].GetAttribute("aria-current"));
        var unknown = Open(Profile("Twelve_Chars"), "riders/Twelve_Chars?sort=evil");
        Assert.Equal("page", unknown.FindAll("[data-test=sort] a")[0].GetAttribute("aria-current"));
    }

    [Fact]
    public void Totals_and_recent_races_with_their_rank_points()
    {
        var page = Open(Profile("Twelve_Chars"));
        Assert.Equal(["Events 31", "Finished 29", "Wins 7", "Podiums 15", "Riding 6 h 36 min", "Free Ride 45 min",
            "Courses 2", "Heats 34"], page.FindAll("[data-test=totals] .prof-tile").Select(t =>
                t.QuerySelector("dt")!.TextContent + " " + t.QuerySelector("dd")!.TextContent));
        Assert.Equal("Snow Jam · Race", page.Find("[data-test=favourite] dd").TextContent);
        // Round UR: every rated match carries its ladder and points (a private lobby's too), with no "Ranked" tag;
        // a solo race (1 human) isn't rated, so it carries none.
        var rows = page.FindAll("[data-test=recent] .hub-row");
        Assert.Equal(3, rows.Count);
        var change = rows[0].QuerySelector("[data-test=ranked-change]")!;
        Assert.Equal("Race · +20 RP (place +23, catch-up -3)", change.TextContent);
        Assert.Contains("prof-change--up", change.ClassName, StringComparison.Ordinal);
        Assert.Equal("Freestyle · Placement 2 / 5", rows[1].QuerySelector("[data-test=ranked-change]")!.TextContent);
        Assert.Null(rows[2].QuerySelector("[data-test=ranked-change]"));
        Assert.DoesNotContain("Ranked", page.Find("[data-test=recent]").TextContent, StringComparison.Ordinal);
    }

    [Fact]
    public void Profile_words_and_orders()
    {
        Assert.Equal("ranked/freestyle?season=preseason&page=2", ProfileText.LadderPage("freestyle", "preseason", 2));
        Assert.Equal("ranked", ProfileText.LadderPage("race"));
        Assert.Equal(("Race", "Freestyle"), (ProfileText.LadderName("race"), ProfileText.LadderName("freestyle")));
        Assert.Equal(["race", "freestyle"], ProfileText.Ladders.Select(l => l.Id));
        Assert.Equal("6 h", ProfileText.Hours(360));
        Assert.Equal("-11", ProfileText.Change(-11));
        Assert.Equal("plain", ProfileText.Frame("summit\"><script>"));
        Assert.Equal("Champion at 8 opponents, 7 so far", ProfileText.Gate(new Ssx3Web.Hub.HubChampionGate(7, 8, 20, 20)));
        Assert.Null(ProfileText.Tier("Locked"));
    }

    [Fact]
    public void Round_R5A_the_art_and_the_placement_row()
    {
        Assert.Equal("art/ranks/gold-2.svg", ProfileText.BadgeArt("Gold II"));
        Assert.Equal("art/ranks/diamond-3.svg", ProfileText.BadgeArt("Diamond III"));   // (round LM: III the best)
        Assert.Equal("art/ranks/silver-1.svg", ProfileText.BadgeArt("Silver I"));
        Assert.Equal("art/ranks/bronze-1.svg", ProfileText.BadgeArt("Bronze"));
        Assert.Equal("art/ranks/champion.svg", ProfileText.BadgeArt("Champion #2"));
        Assert.Equal("art/ranks/unranked.svg", ProfileText.BadgeArt("Placement 3 / 5"));
        Assert.Equal("art/frames/plain.svg", ProfileText.FrameArt("../x"));
        Assert.Equal("art/frames/peak.svg", ProfileText.FrameArt("peak"));
        Assert.Equal("art/banners/9.svg", ProfileText.BannerArt(9));
        Assert.Equal("art/banners/0.svg", ProfileText.BannerArt(10));
        Assert.Equal("prof-banner--10", ProfileText.Banner(9));
        var placing = new Ssx3Web.Hub.HubProfileRecent("r1", null, "Big Air", "bigair", "showoff", "freestyle", 1, 2, 2,
            null, null, null, null, null, new Ssx3Web.Hub.HubPlacement(3, 5));
        Assert.Equal("Placement 3 / 5", ProfileText.RecentChange(placing));
        Assert.Equal("Rated", ProfileText.RecentChange(placing with { Placement = null }));
        Assert.Equal("-4 RP", ProfileText.RecentChange(placing with { Placement = null, RpChange = -4 }));
        Assert.Null(ProfileText.RecentChange(placing with { Ranked = null }));
    }

    // ---- the ladder page ----

    private IRenderedComponent<RankedPage> OpenLadder(string? ladder, string? address = null, long viewer = 1009)
    {
        SignIn(viewer, "Slope02");
        if (address is not null)
        {
            NavigateTo(address);
        }
        return Render<RankedPage>(p => p.Add(x => x.Ladder, ladder));
    }

    [Fact]
    public void The_ladder_has_a_podium_the_places_seasons_and_the_small_ladders_note()
    {
        UseHubPath("/i/v1/ranked/race", LadderReply("race", 5, [Row(1, "Slope01", "Champion #1", 1612),
            Row(2, "Slope03", "Diamond III", 1490), Row(3, "Slope02", "Gold III", 879, you: true),
            Row(4, "Kestrel", "Silver II", 520), Row(5, "Nimbus", "Bronze III", 270, matches: 1, wins: 0)]));
        var page = OpenLadder(null);

        var podium = page.FindAll("[data-test=podium-place]");
        Assert.Equal(["Slope01", "Slope03", "Slope02"], podium.Select(p => p.QuerySelector(".podium__name a")!.TextContent));
        Assert.Contains("podium__step--you", podium[2].ClassName, StringComparison.Ordinal);
        Assert.Equal("Champion #1", podium[0].QuerySelector("[data-test=rank]")!.TextContent.Trim());
        Assert.Equal("1,612RP", podium[0].QuerySelector(".podium__value")!.TextContent);
        var rows = page.FindAll("[data-test=places] tbody tr");
        Assert.Equal(["Kestrel", "Nimbus"], rows.Select(r => r.QuerySelector(".bp-table__name a")!.TextContent));
        Assert.Contains("Silver II · 6 matches · 2 wins", rows[0].TextContent, StringComparison.Ordinal);
        Assert.Contains("1 match · 0 wins", rows[1].TextContent, StringComparison.Ordinal);
        Assert.Equal("Places 4 to 5 of 5", page.Find("#places-title").TextContent);
        Assert.Contains("Alpha: ranks among 5 riders.", page.Find("[data-test=few]").TextContent, StringComparison.Ordinal);
        Assert.Equal("Alpha · 5 riders placed", page.Find("[data-test=season]").TextContent);
        var seasons = page.FindAll("[data-test=seasons] a");
        Assert.Equal(["ranked", "ranked?season=preseason"], seasons.Select(a => a.GetAttribute("href")));
        Assert.Equal("page", seasons[0].GetAttribute("aria-current"));
        var ladders = page.FindAll("[data-test=ladders] a");
        Assert.Equal(["ranked", "ranked/freestyle"], ladders.Select(a => a.GetAttribute("href")));
        Assert.Equal(["Race Every race", "Freestyle Jam and Showoff"], ladders.Select(a => string.Join(' ',
            a.TextContent.Split((char[]?)null, StringSplitOptions.RemoveEmptyEntries))));
        Assert.Equal("page", ladders[0].GetAttribute("aria-current"));
        Assert.Equal("The Race ladder", page.Find(".rk-hero h2").TextContent);
        Assert.StartsWith("Rated: every race with 2 or more human riders", page.Find("[data-test=what]").TextContent,
            StringComparison.Ordinal);
        Assert.Equal("6 matches · 2 wins", podium[0].QuerySelector(".podium__meta")!.TextContent);
        Assert.Empty(page.FindAll("[data-test=around]"));        // the viewer is on the page
        Assert.Contains(Requests, r => r.Path == "/i/v1/ranked/race?page=1&limit=25&viewer=1009&around=me");
    }

    [Fact]
    public void Around_you_shows_a_rider_placed_past_the_page()
    {
        UseHubPath("/i/v1/ranked/race?page=2&limit=25&viewer=1009&around=me", LadderReply("race", 40,
            [Row(26, "Slope26", "Gold I", 700), Row(27, "Slope27", "Gold I", 690)],
            [Row(33, "Slope30", "Silver III", 640), Row(34, "Slope02", "Silver III", 630, you: true),
             Row(35, "Slope31", "Silver III", 620)], page: 2, twoSeasons: false));
        var page = OpenLadder(null, "ranked?page=2");
        Assert.Empty(page.FindAll("[data-test=podium]"));
        Assert.Equal("Places 26 to 27 of 40", page.Find("#places-title").TextContent);
        Assert.Contains("· place 34 of 40", page.Find("#around-title").TextContent, StringComparison.Ordinal);
        Assert.Equal(3, page.FindAll("[data-test=around] tbody tr").Count);
        Assert.Empty(page.FindAll("[data-test=few]"));
        Assert.Empty(page.FindAll("[data-test=seasons]"));       // one season: no chips
        Assert.NotNull(page.Find("[data-test=pager]"));
    }

    [Fact]
    public void An_empty_ladder_says_so_and_other_addresses_are_handled()
    {
        UseHubPath("/i/v1/ranked/freestyle", LadderReply("freestyle", 0, []));
        var empty = OpenLadder("freestyle");
        Assert.Contains("No one is placed on the Freestyle ladder yet this season. A rider shows here after 5 rated "
            + "matches.", empty.Find("[data-test=empty]").TextContent, StringComparison.Ordinal);
        Assert.Contains("Jam or Showoff", empty.Find("[data-test=what]").TextContent, StringComparison.Ordinal);
        Assert.Empty(empty.FindAll("[data-test=podium]"));
        Assert.Empty(empty.FindAll("[data-test=few]"));
        Assert.Equal("page", empty.FindAll("[data-test=ladders] a")[1].GetAttribute("aria-current"));

        OpenLadder("race", "ranked/race?season=preseason");
        Assert.EndsWith("/ranked?season=preseason", Services.GetRequiredService<NavigationManager>().Uri,
            StringComparison.Ordinal);
        OpenLadder("nope");
        Assert.DoesNotContain(Requests, r => r.Path.StartsWith("/i/v1/ranked/nope", StringComparison.Ordinal));
        OpenLadder("showoff");                       // SiteEndpoints' 301 answers first (the e2e); the page: 404
        Assert.DoesNotContain(Requests, r => r.Path.StartsWith("/i/v1/ranked/showoff", StringComparison.Ordinal));

        UseHubPath("/i/v1/ranked/race", """{"error":"records_off","message":"x"}""", HttpStatusCode.ServiceUnavailable);
        var off = OpenLadder(null);
        Assert.Contains("The ladders are off on the game server right now.", off.Markup, StringComparison.Ordinal);
    }

    // ---- the account's choice ----

    [Fact]
    public void The_account_reads_hide_my_stats_from_the_hub()
    {
        SignIn(1001, "Zephyr");
        UseHubPath("/i/v1/accounts/1001", AccountJson());
        UseHubPath("/i/v1/accounts/1001/profile", Profile("Zephyr", hidden: true, you: true));
        var page = Render<AccountPage>();
        page.WaitForAssertion(() => page.Find("[data-test=profile] input[name=HideStats]"));
        var box = page.Find("[data-test=profile] input[name=HideStats]");
        Assert.True(box.HasAttribute("checked"));
        Assert.Contains("Zephyr keeps their stats private", page.Find("#hide-help").TextContent, StringComparison.Ordinal);
        Assert.Contains(Requests, r => r.Path == "/i/v1/accounts/1001/profile?viewer=1001");
    }

    [Fact]
    public async Task Saving_writes_the_choice_to_the_hub_and_drops_the_old_row()
    {
        await using (var connection = await Db.OpenAsync(Cancel))
        {
            await using var write = connection.CreateCommand();
            write.CommandText = "INSERT INTO profile_prefs (account_id, races_public, updated_at) VALUES (1001, 0, 'x');";
            await write.ExecuteNonQueryAsync(Cancel);
        }
        SignIn(1001, "Zephyr");
        UseHubPath("/i/v1/accounts/1001", AccountJson());
        UseHubPath("/i/v1/accounts/1001/profile", Profile("Zephyr", hidden: true, you: true));
        UseHubPath("/i/v1/accounts/1001/profile-prefs", """
            {"prefs":{"hidden":false,"title":null,"frame":null,"banner":0,"featured_run":null},"changed":true}
            """);
        var page = Render<AccountPage>();
        page.WaitForAssertion(() => page.Find("form[name=privacy], [data-test=profile] form"));
        // bUnit posts no form fields: an unticked box, "show my stats".
        await page.Find("[data-test=profile] form").SubmitAsync();

        var put = Assert.Single(Requests, r => r.Method == "PUT");
        Assert.Equal(("/i/v1/accounts/1001/profile-prefs", """{"hidden":false}""", "hide my stats on the website"),
            (put.Path, put.Body, put.Reason));
        Assert.Null(await Services.GetRequiredService<ProfileStore>().OldChoiceAsync(1001, Cancel));
        Assert.Contains(Ssx3Web.SiteCache.HubTag, CacheStore.Evicted);
        Assert.EndsWith("/account?done=privacy", Services.GetRequiredService<NavigationManager>().Uri,
            StringComparison.Ordinal);
    }

    [Fact]
    public async Task A_hub_without_writes_keeps_the_choice_unsaved_and_says_why()
    {
        SignIn(1001, "Zephyr");
        UseHubPath("/i/v1/accounts/1001", AccountJson());
        UseHubPath("/i/v1/accounts/1001/profile", Profile("Zephyr", you: true));
        UseHubPath("/i/v1/accounts/1001/profile-prefs", """{"error":"writes_off","message":"x"}""",
            HttpStatusCode.Forbidden);
        var page = Render<AccountPage>();
        page.WaitForAssertion(() => page.Find("[data-test=profile] form"));
        await page.Find("[data-test=profile] form").SubmitAsync();
        page.WaitForAssertion(() => Assert.Equal("The game server isn't taking changes right now. Try again later.",
            page.Find("[data-test=profile] [role=alert]").TextContent));
        Assert.Empty(CacheStore.Evicted);
    }

    [Fact]
    public void An_unread_choice_offers_no_form()
    {
        SignIn(1001, "Zephyr");
        UseHubPath("/i/v1/accounts/1001", AccountJson());
        var page = Render<AccountPage>();
        page.WaitForAssertion(() => page.Find("[data-test=hide-unread]"));
        Assert.Empty(page.FindAll("[data-test=profile] form"));
    }

    // ---- the privacy page ----

    [Fact]
    public void The_privacy_page_names_levels_ranks_stats_and_social()
    {
        var text = string.Join(' ', string.Concat(Render<Privacy>().Nodes.Select(n => n.TextContent))
            .Split((char[]?)null, StringSplitOptions.RemoveEmptyEntries));
        foreach (var words in new[]
        {
            "a rough public measure of how many hours you have played",
            "Your XP numbers are yours alone",
            "Hide my stats",
            "friend lists are never public",
            "no history of who was online when",
            "never their names",
            "In a small alpha, that number can tell a friend who you are with",
            "still counts you in searches and events",
            "every online match with 2 or more human riders is rated",
            "Show ranks, in the game's settings, hides ranks on your own screen in the game only",
        })
        {
            Assert.Contains(words, text, StringComparison.Ordinal);
        }
    }
}
