using Bunit;
using Microsoft.AspNetCore.Components;
using Microsoft.Extensions.DependencyInjection;
using Ssx3Web.Components.Layout;
using Ssx3Web.Components.Pages;
using Ssx3Web.Components.Site;
using Ssx3Web.Data;
using Ssx3Web.Hub;
using Ssx3Web.Shots;
using Xunit;
using static Ssx3Web.Components.Tests.FakeHub;

namespace Ssx3Web.Components.Tests;

/// <summary>
/// Round WHB (the user's pick: review/home/B3, "SSX3+"; WEB.md 6.11, 6.11): home as built: the
/// hero (the box's course pictures in turn for whoever may see them, else the art; the name, the lines, the buttons),
/// the "on PC" row, the Online section's states (online, maintenance, unreachable), the last race card, the boards'
/// tiles (pack courses, one rider, the viewer's rows, the pictures and their fallback), the news, and the brand in
/// the header and the footer. Every picture here is three made-up bytes, never a screenshot.
/// </summary>
public sealed class HomeTests : HubTestContext
{
    private static CancellationToken Cancel => Xunit.TestContext.Current.CancellationToken;

    private const string BoardsJson = """
        {"epoch":"alpha","epochs":[{"id":"alpha","label":"Alpha","started_at":"2026-12-10T08:00:00Z","ended_at":null,"current":true}],
         "boards":[
          {"id":"race-ara1","game":"ssx3","pack":-1,"location":0,"code":"ARA1","type":"race","peak":1,"event":"race",
           "event_name":"Race","format":"","title":"Snow Jam","name":"Snow Jam - Race","kind":"time_ms","better":"lower",
           "entries":3,"updated_at":"2026-12-10T09:00:00Z"},
          {"id":"slopestyle-tricky-3f9a1c2b7d10","game":"tricky","pack":0,"location":22,"code":"GARI","type":"",
           "peak":null,"event":"slopestyle","event_name":"Slopestyle","format":"","title":"Garibaldi",
           "name":"Garibaldi (SSX Tricky) - Slopestyle","kind":"score","better":"higher","entries":1,
           "updated_at":"2026-12-10T11:00:00Z","current":true,"hash":"3f9a1c2b7d10"},
          {"id":"bigair-aba1","game":"ssx3","pack":-1,"location":8,"code":"ABA1","type":"bigair","peak":1,"event":"bigair",
           "event_name":"Big Air","format":"jam","title":"Crow's Nest","name":"Crow's Nest - Big Air","kind":"score",
           "better":"higher","entries":2,"updated_at":"2026-12-10T10:00:00Z"},
          {"id":"race-bra2","game":"ssx3","pack":-1,"location":3,"code":"BRA2","type":"race","peak":2,"event":"race",
           "event_name":"Race","format":"","title":"Metro-City","name":"Metro-City - Race","kind":"time_ms",
           "better":"lower","entries":1,"updated_at":"2026-12-09T09:00:00Z"},
          {"id":"race-cra3","game":"ssx3","pack":-1,"location":2,"code":"CRA3","type":"race","peak":2,"event":"race",
           "event_name":"Race","format":"","title":"Ruthless Ridge","name":"Ruthless Ridge - Race","kind":"time_ms",
           "better":"lower","entries":0,"updated_at":null}]}
        """;

    private static string Row(int rank, long runId, string name, long value, string at = "2026-12-10T09:00:00Z",
        bool you = false) => $$"""
        {"rank":{{rank}},"run_id":{{runId}},"name":"{{name}}","deleted":false,"character":4,"character_name":"Zoe",
         "value":{{value}},"at":"{{at}}","build":"0.8.0-alpha+783b1b9a","build_label":"ALPHA 0.8.0 (783b1b9a)",
         "epoch":"alpha","run_key":"race{{runId}}_1_20261210-090000","heat":1,"format":"race",
         "you":{{(you ? "true" : "false")}}}
        """;

    private static string Page(string id, string game, string title, string eventName, string kind, int entries,
        params string[] rows) => $$"""
        {"board":{"id":"{{id}}","game":"{{game}}","pack":{{(game == "ssx3" ? -1 : 0)}},"location":0,"code":"X",
          "type":"","peak":null,"event":"race","event_name":"{{eventName}}","format":"","title":"{{title}}",
          "name":"{{title}} - {{eventName}}","kind":"{{kind}}","better":"{{(kind == "time_ms" ? "lower" : "higher")}}",
          "entries":{{entries}},"updated_at":"2026-12-10T09:00:00Z"},
         "epoch":"alpha","total":{{entries}},"offset":0,"limit":3,"rows":[{{string.Join(",", rows)}}],"around":null,
         "viewer_row":null}
        """;

    private static string Race(string riders, string eventKind = "race", string eventName = "Race", int heats = 1,
        string track = """{"pack":-1,"location":3,"code":"bra2","title":"Metro-City","type":"race","peak":2}""") =>
        $$"""
        {"items":[{"run_key":"race9_1_20261210-100000","started_at":"2026-12-10T09:56:00Z",
          "ended_at":"2026-12-10T10:00:00Z","outcome":"finished","track":{{track}},"event":"{{eventKind}}",
          "event_name":"{{eventName}}","format":"","from_lobby":true,"humans":2,"ai":0,"heats":{{heats}},"build":"b",
          "build_label":"","epoch":"alpha","board":null,"riders":[{{riders}}]}],"next":null}
        """;

    private static string Rider(int slot, string name, int place, long time, long score = -1, bool dnf = false,
        bool ai = false) => $$"""
        {"slot":{{slot}},"ai":{{(ai ? "true" : "false")}},"name":"{{name}}","name_at_time":"{{name}}","deleted":false,
         "character":1,"character_name":"Mac","place":{{place}},"finished":{{(dnf ? "false" : "true")}},
         "dnf":{{(dnf ? "true" : "false")}},"auto":false,"time_ms":{{time}},"score":{{score}},"match_total":null}
        """;

    /// <summary>The boards three tiles read: Garibaldi's Slopestyle (one rider), Crow's Nest's Big Air, Snow Jam's
    /// Race (the viewer second).</summary>
    private void UseBoards()
    {
        UseHubPath("/i/v1/records", BoardsJson);
        UseHubPath("/i/v1/records/slopestyle-tricky-3f9a1c2b7d10", Page("slopestyle-tricky-3f9a1c2b7d10", "tricky",
            "Garibaldi", "Slopestyle", "score", 1, Row(1, 70, "Kestrel", 1084320, "2026-12-10T11:00:00Z")));
        UseHubPath("/i/v1/records/bigair-aba1", Page("bigair-aba1", "ssx3", "Crow's Nest", "Big Air", "score", 2,
            Row(1, 50, "aurora", 41000), Row(2, 51, "drift", 38500)));
        UseHubPath("/i/v1/records/race-ara1", Page("race-ara1", "ssx3", "Snow Jam", "Race", "time_ms", 3,
            Row(1, 41, "frostbyte", 221270, "2026-12-10T09:00:00Z"), Row(2, 42, "Zephyr", 249820, you: true),
            Row(3, 43, "drift", 412400)));
    }

    /// <summary>A picture set holding <paramref name="keys"/> at every width (three bytes each), in use; removed by
    /// the returned handle.</summary>
    private Folder UseShots(params string[] keys)
    {
        var root = Directory.CreateTempSubdirectory("ssx3shots").FullName;
        const string set = "20261215-120000-0123abcd";
        var dir = Directory.CreateDirectory(Path.Combine(root, set)).FullName;
        foreach (var key in keys)
        {
            foreach (var w in TrackShots.Widths)
            {
                File.WriteAllBytes(Path.Combine(dir, $"{key}-{w}.webp"), [1, 2, 3]);
            }
        }
        Directory.CreateSymbolicLink(Path.Combine(root, "current"), set);
        Configuration["Site:ShotsPath"] = root;
        return new Folder(root);
    }

    private sealed class Folder(string path) : IDisposable
    {
        public void Dispose() => Directory.Delete(path, true);
    }

    private static string Squash(string text) =>
        string.Join(' ', text.Split((char[]?)null, StringSplitOptions.RemoveEmptyEntries));

    [Fact]
    public void A_guest_on_a_private_site_sees_the_name_the_lines_and_the_art_never_the_pictures()
    {
        using var shots = UseShots("ssx3-snow-jam", "ssx3-peak-1");
        UseHub(StatusJson);
        var home = Render<Home>();

        var hero = home.Find("[data-test=hero]");
        Assert.Equal("SSX3+", hero.QuerySelector("h1")!.TextContent);
        Assert.Equal("", hero.QuerySelector("h1 img")!.GetAttribute("alt"));
        Assert.Equal(["SSX 3 as a native PC game, rebuilt from the original game's code.",
            "An invite-only alpha for Windows. You need your own SSX 3 disc (PS2, North America); nothing from it is "
            + "shared."], hero.QuerySelectorAll(".home-lead, .home-need").Select(p => Squash(p.TextContent)));
        var media = hero.QuerySelector(".home-stage__media")!;
        Assert.Equal("true", media.GetAttribute("aria-hidden"));
        var slides = media.QuerySelectorAll(".home-slide");
        Assert.Single(slides);
        Assert.Contains("home-slide--still", slides[0].ClassList);
        Assert.Equal("art", slides[0].QuerySelector("img")!.GetAttribute("data-shot"));    // the shots need a viewer
        Assert.EndsWith("snow-jam.svg", slides[0].QuerySelector("img")!.GetAttribute("src"), StringComparison.Ordinal);
        Assert.Equal([("Get SSX3+", "get"), ("Sign in", "signin")],
            hero.QuerySelectorAll(".home-actions a").Select(a => (a.TextContent.Trim(), a.GetAttribute("href"))));
        Assert.Empty(home.FindAll("[data-test=highlights]"));                  // the boards: signed in while private
        Assert.Empty(home.FindAll("[data-test=news]"));
        Assert.Empty(home.FindAll("[data-test=last-race]"));
    }

    [Fact]
    public void The_hero_shows_the_courses_the_box_has_in_turn_the_first_at_once()
    {
        using var shots = UseShots("ssx3-snow-jam", "tricky-garibaldi", "ssx3-metro-city", "ssx-elysium-alps",
            "ssx3-peak-1");
        SignIn(1001, "Zephyr");
        UseHub(StatusJson);
        var hero = Render<Home>().Find("[data-test=hero]");

        var media = hero.QuerySelector(".home-stage__media")!;
        Assert.Contains("home-stage__media--n5", media.ClassList);
        var slides = media.QuerySelectorAll(".home-slide");
        Assert.Equal(["Snow Jam", "Garibaldi · SSX Tricky", "Metro-City", "Elysium Alps · SSX (2000)", "Peak 1"],
            slides.Select(s => s.QuerySelector("figcaption")!.TextContent));
        var pics = slides.Select(s => s.QuerySelector("img")!).ToList();
        Assert.All(pics, p => Assert.Equal("photo", p.GetAttribute("data-shot")));
        Assert.Equal("shots/20261215-120000-0123abcd/tricky-garibaldi-960.webp", pics[1].GetAttribute("src"));
        Assert.Null(pics[0].GetAttribute("loading"));                          // the first: at once
        Assert.All(pics.Skip(1), p => Assert.Equal("lazy", p.GetAttribute("loading")));
        Assert.Equal([("Get SSX3+", "get"), ("Your profile", "riders/Zephyr")],
            hero.QuerySelectorAll(".home-actions a").Select(a => (a.TextContent.Trim(), a.GetAttribute("href"))));
    }

    [Fact]
    public void A_set_with_some_of_the_courses_turns_those_and_one_shows_still()
    {
        using (UseShots("ssx3-snow-jam", "ssx3-peak-1"))
        {
            SignIn(1001, "Zephyr");
            var two = Render<Home>().Find(".home-stage__media");
            Assert.Contains("home-stage__media--n2", two.ClassList);
            Assert.Equal(["Snow Jam", "Peak 1"], two.QuerySelectorAll("figcaption").Select(c => c.TextContent));
        }
        Clock.Advance(TimeSpan.FromSeconds(31));                               // the set is read again
        using (UseShots("ssx-elysium-alps"))
        {
            var one = Render<Home>().Find(".home-stage__media");
            Assert.DoesNotContain(one.ClassList, c => c.StartsWith("home-stage__media--n", StringComparison.Ordinal));
            var slide = Assert.Single(one.QuerySelectorAll(".home-slide"));
            Assert.Contains("home-slide--still", slide.ClassList);
            Assert.Equal("photo", slide.QuerySelector("img")!.GetAttribute("data-shot"));
            Assert.Equal("Elysium Alps · SSX (2000)", slide.QuerySelector("figcaption")!.TextContent);
        }
    }

    [Fact]
    public void The_pc_row_lists_what_the_pc_version_does_today()
    {
        var row = Render<Home>().Find("[data-test=pc]");
        Assert.Equal("On PC", row.QuerySelector("h2")!.TextContent);
        Assert.Equal(["Any resolution: Widescreen up to 32:9, the HUD kept in shape",
            "High frame rates: Up to 360 fps or unlimited, smoothed between game ticks", "Controller or keyboard: ",
            "Track Packs: SSX Tricky's and SSX (2000)'s courses, converted from your own discs",
            "Online events: Up to six riders"],
            row.QuerySelectorAll("li").Select(li => li.QuerySelector("b")!.TextContent + ": "
                + (li.QuerySelector("span")?.TextContent ?? "")));
    }

    [Fact]
    public void Online_shows_the_state_the_riders_and_when_it_was_checked()
    {
        UseHub(StatusJson);
        var online = Render<Home>().Find("[data-test=online]");
        Assert.Equal("Online", online.QuerySelector("h2")!.TextContent);
        Assert.Equal("Online", online.QuerySelector(".hub-chip")!.TextContent.Trim());
        Assert.Equal("2 riders online", Squash(online.QuerySelector("[data-test=riders]")!.TextContent));
        Assert.Equal("Checked at 12:00:00 UTC · Server status",
            Squash(online.QuerySelector(".home-online__checked")!.TextContent));
        Assert.Equal("status", online.QuerySelector(".home-online__checked a")!.GetAttribute("href"));
        Assert.Empty(online.QuerySelectorAll(".home-msg"));
        Assert.Equal("rider online", HomeText.RidersWord(1));
    }

    [Fact]
    public void Maintenance_shows_its_message_and_the_riders_still()
    {
        SignIn(1001, "Zephyr");
        UseHub(MaintenanceJson("Back at 20:00"));
        UseHubPath("/i/v1/races", """{"items":[],"next":null}""");
        UseBoards();
        var online = Render<Home>().Find("[data-test=online]");
        Assert.Equal("Maintenance", online.QuerySelector(".hub-chip")!.TextContent.Trim());
        Assert.Equal("Back at 20:00", online.QuerySelector("[data-test=maintenance]")!.TextContent);
        Assert.NotNull(online.QuerySelector("[data-test=riders]"));
        Assert.Equal(3, online.QuerySelectorAll("[data-test=tile]").Length);
    }

    [Fact]
    public void Unreachable_says_so_and_hides_the_riders_the_boards_and_the_race()
    {
        SignIn(1001, "Zephyr");
        UseBoards();
        var home = Render<Home>();
        var online = home.Find("[data-test=online]");
        Assert.Equal("Unreachable", online.QuerySelector(".hub-chip")!.TextContent.Trim());
        Assert.Contains("hub-chip--bad", online.QuerySelector(".hub-chip")!.ClassList);
        Assert.Contains("can't reach the game server", online.QuerySelector(".home-msg--down")!.TextContent,
            StringComparison.Ordinal);
        Assert.Empty(online.QuerySelectorAll("[data-test=riders]"));
        Assert.Empty(home.FindAll("[data-test=highlights]"));
        Assert.Empty(home.FindAll("[data-test=tile]"));
        Assert.Contains("couldn't be read", home.Find("[data-test=last-race]").TextContent, StringComparison.Ordinal);
        Assert.DoesNotContain(Requests, r => r.Path.StartsWith("/i/v1/records", StringComparison.Ordinal));
        Assert.NotNull(home.Find("[data-test=hero]"));                         // the hero stays
    }

    [Fact]
    public void The_tiles_are_the_three_boards_changed_last_on_their_pictures()
    {
        using var shots = UseShots("ssx3-snow-jam");
        SignIn(1001, "Zephyr");
        UseHub(StatusJson);
        UseHubPath("/i/v1/races", """{"items":[],"next":null}""");
        UseBoards();
        var home = Render<Home>();

        Assert.Equal("All leaderboards", home.Find("[data-test=highlights] a").TextContent);
        Assert.Equal("leaderboards", home.Find("[data-test=highlights] a").GetAttribute("href"));
        var tiles = home.FindAll("[data-test=highlights] [data-test=tile]");
        Assert.Equal(["Garibaldi", "Crow's Nest", "Snow Jam"], tiles.Select(t => t.QuerySelector("h4")!.TextContent));
        Assert.Equal(["Slopestyle · SSX Tricky", "Big Air", "Race"],
            tiles.Select(t => t.QuerySelector(".home-rec__event")!.TextContent));

        var pack = tiles[0];
        Assert.Equal("leaderboards/slopestyle-tricky-3f9a1c2b7d10", pack.QuerySelector("a")!.GetAttribute("href"));
        Assert.Equal("1,084,320", pack.QuerySelector(".home-rec__value")!.FirstChild!.TextContent);
        Assert.Equal("pts", pack.QuerySelector(".home-rec__value .u")!.TextContent);
        Assert.Equal(": Garibaldi, Slopestyle, the board", pack.QuerySelector("a .hub-visually-hidden")!.TextContent);
        Assert.Equal("art", pack.QuerySelector("img")!.GetAttribute("data-shot"));          // not in the set
        Assert.Equal(("Place 1", "Kestrel", "1 h ago"), (pack.QuerySelector(".home-rec__who .hub-place")!.TextContent,
            pack.QuerySelector(".home-rec__name")!.TextContent, pack.QuerySelector(".home-rec__when")!.TextContent));
        Assert.Null(pack.QuerySelector(".home-rec__who .hub-badge"));
        Assert.Equal("Second place is open.", pack.QuerySelector(".home-rec__rest")!.TextContent.Trim());

        var snow = tiles[2];
        Assert.Equal("photo", snow.QuerySelector("img")!.GetAttribute("data-shot"));
        Assert.Equal("lazy", snow.QuerySelector("img")!.GetAttribute("loading"));
        Assert.Equal("3:41.27", Squash(snow.QuerySelector(".home-rec__value")!.TextContent));
        var rest = snow.QuerySelectorAll(".home-rec__rest li");
        Assert.Equal([("Place 2", "Zephyr", "4:09.82"), ("Place 3", "drift", "6:52.40")],
            rest.Select(li => (li.QuerySelector(".hub-place")!.TextContent, li.QuerySelector(".home-rec__rname")!.TextContent,
                li.QuerySelector(".home-rec__rval")!.TextContent)));
        Assert.Equal("You", rest[0].QuerySelector(".hub-badge--you")!.TextContent);
        Assert.Contains("home-you", rest[0].ClassList);
        Assert.Null(rest[1].QuerySelector(".hub-badge"));
        Assert.Equal("2nd and 3rd", snow.QuerySelector(".home-rec__rest")!.GetAttribute("aria-label"));
    }

    [Fact]
    public void No_runs_yet_says_so()
    {
        SignIn(1001, "Zephyr");
        UseHub(StatusJson);
        UseHubPath("/i/v1/races", """{"items":[],"next":null}""");
        UseHubPath("/i/v1/records", """{"epoch":"alpha","epochs":[],"boards":[]}""");
        var home = Render<Home>();
        Assert.Contains("No runs on the boards yet.", home.Find(".home-empty").TextContent, StringComparison.Ordinal);
        Assert.Empty(home.FindAll("[data-test=tile]"));
    }

    [Fact]
    public void The_last_race_card_shows_the_course_the_place_the_time_and_the_gap()
    {
        using var shots = UseShots("ssx3-metro-city");
        SignIn(1001, "Zephyr");
        UseHub(StatusJson);
        UseHubPath("/i/v1/races", Race(Rider(0, "frostbyte", 1, 116830) + "," + Rider(1, "Zephyr", 2, 118120) + ","
            + Rider(2, "AI", 3, 0, dnf: true, ai: true)));
        var card = Render<Home>().Find("[data-test=last-race]");

        Assert.Equal("Metro-City", card.QuerySelector("h3")!.TextContent);
        Assert.Equal("photo", card.QuerySelector("img")!.GetAttribute("data-shot"));
        Assert.Equal("Your last event · 2 h ago", Squash(card.QuerySelector(".home-mine__when")!.TextContent));
        Assert.Equal("Race · 3 riders · +0:01.29 behind frostbyte", Squash(card.QuerySelector(".home-mine__line")!.TextContent));
        Assert.NotNull(card.QuerySelector(".home-gap"));
        Assert.Equal("Place 2nd, 1:58.12", Squash(card.QuerySelector(".home-mine__result")!.TextContent));
        Assert.Equal("true", card.QuerySelector(".home-mine__ord")!.GetAttribute("aria-hidden"));
        var link = card.QuerySelector(".home-mine__btn a")!;
        Assert.Equal(("See the result", "events/race9_1_20261210-100000"), (link.TextContent, link.GetAttribute("href")));
    }

    [Fact]
    public void The_card_says_what_a_winner_won_by_a_score_and_a_pack_course()
    {
        SignIn(1001, "Zephyr");
        UseHub(StatusJson);
        UseHubPath("/i/v1/races", Race(Rider(0, "Zephyr", 1, -1, 52000) + "," + Rider(1, "drift", 2, -1, 48210),
            "slopestyle", "Slopestyle",
            track: """{"pack":0,"location":22,"code":"GARI","title":"Garibaldi","type":"","peak":null,"game":"tricky"}"""));
        var card = Render<Home>().Find("[data-test=last-race]");
        Assert.Equal("Garibaldi · SSX Tricky", card.QuerySelector("h3")!.TextContent);
        Assert.Equal("art", card.QuerySelector("img")!.GetAttribute("data-shot"));
        Assert.Equal("Slopestyle · 2 riders · won by 3,790 pts", Squash(card.QuerySelector(".home-mine__line")!.TextContent));
        Assert.Null(card.QuerySelector(".home-gap"));
        Assert.Equal("Place 1st,", Squash(card.QuerySelector(".home-mine__place")!.TextContent));
        Assert.Equal("52,000", card.QuerySelector(".home-mine__value")!.FirstChild!.TextContent);
        Assert.Equal("pts", card.QuerySelector(".home-mine__value .u")!.TextContent);
    }

    [Fact]
    public void The_card_words_a_lone_ride_and_a_dnf()
    {
        var alone = HomeText.LastRace(Parse(Race(Rider(0, "Zephyr", 1, 116830))), "zephyr");
        Assert.Equal(("rode alone", false, 1, "1:56.83"), (alone.Gap, alone.Behind, alone.Place, alone.Value));
        Assert.Equal("Race · 1 rider", alone.Line);
        var dnf = HomeText.LastRace(Parse(Race(Rider(0, "frostbyte", 1, 116830) + "," + Rider(1, "Zephyr", 0, -1,
            dnf: true))), "Zephyr");
        Assert.Equal((null, null, true, "DNF", false), (dnf.Gap, dnf.Place, dnf.Dnf, dnf.Value, dnf.Points));
        var gone = HomeText.LastRace(Parse(Race(Rider(0, "frostbyte", 1, 116830))), "Zephyr");   // renamed since
        Assert.Equal((null, null, "-"), (gone.Gap, gone.Place, gone.Value));
        Assert.Equal(["st", "nd", "rd", "th", "th", "th", "st"],
            new[] { 1, 2, 3, 4, 11, 13, 21 }.Select(HomeText.Ordinal));
    }

    private static HubRace Parse(string json) =>
        System.Text.Json.JsonSerializer.Deserialize(json, HubJson.Default.HubRaceList)!.Items[0];

    [Fact]
    public void A_rider_without_races_or_whose_races_cant_be_read_is_told_so()
    {
        SignIn(1001, "Zephyr");
        UseHub(StatusJson);
        UseHubPath("/i/v1/races", """{"items":[],"next":null}""");
        Assert.Contains("No events yet.", Render<Home>().Find("[data-test=last-race]").TextContent,
            StringComparison.Ordinal);
        UseHubPath("/i/v1/races", "{}", System.Net.HttpStatusCode.InternalServerError);
        Assert.Contains("couldn't be read", Render<Home>().Find("[data-test=last-race]").TextContent,
            StringComparison.Ordinal);
    }

    [Fact]
    public async Task The_news_shows_dates_and_titles_and_a_patch_notes_version_quietly()
    {
        SignIn(1001, "Zephyr");
        UseHubPath("/i/v1/races", """{"items":[],"next":null}""");
        var store = Services.GetRequiredService<NewsStore>();
        var version = NewsText.EmbeddedReleases[0].Version;
        var patch = await store.CreateAsync(new NewsDraft(NewsText.PatchSlug(version), NewsStore.Patch, version,
            $"{version}: backcountry races", "- x"), 1030, "Slope23", Cancel);
        await store.SetPublishedAsync(patch, true, Cancel);
        var post = await store.CreateAsync(new NewsDraft("open", NewsStore.News, null, "Track Packs are online", "Ride."),
            1030, "Slope23", Cancel);
        await store.SetPublishedAsync(post, true, Cancel);
        var news = Render<Home>().Find("[data-test=news]");

        Assert.Equal(("All news", "news"), (news.QuerySelector(".home-head a")!.TextContent,
            news.QuerySelector(".home-head a")!.GetAttribute("href")));
        var posts = news.QuerySelectorAll(".home-post");
        Assert.Equal(2, posts.Length);
        var patchCard = posts.Single(p => p.ClassList.Contains("home-post--patch"));
        var numerals = patchCard.QuerySelector(".home-post__ver")!;
        Assert.Equal((HomeText.Numerals(version), "true"), (numerals.TextContent, numerals.GetAttribute("aria-hidden")));
        Assert.DoesNotContain("alpha", numerals.TextContent, StringComparison.Ordinal);
        Assert.Equal("10 Dec 2026 · Patch notes", Squash(patchCard.QuerySelector(".home-post__date")!.TextContent));
        Assert.NotNull(patchCard.QuerySelector(".home-post__date time[datetime]"));
        var plain = posts.Single(p => !p.ClassList.Contains("home-post--patch"));
        Assert.Null(plain.QuerySelector(".home-post__ver"));
        Assert.Equal("10 Dec 2026", Squash(plain.QuerySelector(".home-post__date")!.TextContent));
        Assert.Equal(("Track Packs are online", "news/open"), (plain.QuerySelector("h3 a")!.TextContent,
            plain.QuerySelector("h3 a")!.GetAttribute("href")));
        Assert.Equal("0.8.2", HomeText.Numerals("0.8.2-alpha"));
    }

    [Fact]
    public void The_header_and_footer_carry_the_brand_and_the_riders_chip()
    {
        UseHub(StatusJson);
        var guest = Render<SiteLayout>(p => p.Add(l => l.Body, (RenderFragment)(b => b.AddContent(0, "page"))));
        var brand = guest.Find(".site-brand");
        Assert.Equal("SSX3+", brand.TextContent);
        Assert.Equal("", brand.QuerySelector("img")!.GetAttribute("alt"));
        Assert.EndsWith("ssx3plus_32.png", brand.QuerySelector("img")!.GetAttribute("src"), StringComparison.Ordinal);
        Assert.Contains("ssx3plus_64.png 2x", brand.QuerySelector("img")!.GetAttribute("srcset"), StringComparison.Ordinal);
        Assert.StartsWith("SSX3+ is a fan project. Not affiliated with or endorsed by Electronic Arts.",
            Squash(guest.Find(".site-footer__note").TextContent), StringComparison.Ordinal);
        Assert.Empty(guest.FindAll("[data-test=rider-chip]"));

        SignIn(1001, "Zephyr");
        var rider = Render<SiteLayout>(p => p.Add(l => l.Body, (RenderFragment)(b => b.AddContent(0, "page"))));
        var chip = rider.Find("[data-test=rider-chip]");
        Assert.Equal(("riders/Zephyr", "Zephyr: your profile"), (chip.GetAttribute("href"), Squash(chip.TextContent)));
        Assert.Equal("true", chip.QuerySelector(".hub-hex")!.GetAttribute("aria-hidden"));
        Assert.NotNull(rider.Find(".site-header__state"));                     // the server's chip stays
    }
}
