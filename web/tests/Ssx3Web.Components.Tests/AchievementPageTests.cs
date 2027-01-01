using System.Text.Json.Nodes;
using Bunit;
using Ssx3Web.Components.Pages.Achievements;
using Ssx3Web.Components.Pages.Riders;
using Ssx3Web.Components.Site;
using Ssx3Web.Hub;
using Xunit;
using static Ssx3Web.Components.Tests.ProfileJson;

namespace Ssx3Web.Components.Tests;

/// <summary>Round ACWEB (HUB.md 96, 97): the achievements on the site: a rider's page (order, groups, Track Packs,
/// Special, hidden), the profile's part and what the rider wears, the page of all, the marks beside names, and a hub
/// that sends none. Made-up riders only.</summary>
public sealed class AchievementPageTests : HubTestContext
{
    private const long Day = 86400, Start = 1796083200;

    private static JsonObject Bar(int done, int of, int steps, int ofSteps) => new()
    {
        ["done"] = done, ["of"] = of, ["steps"] = steps, ["of_steps"] = ofSteps,
    };

    private static JsonObject State(long n, int step, params long[] at) => new()
    {
        ["n"] = n, ["step"] = step, ["at"] = new JsonArray([.. at.Select(t => (JsonNode)t)]),
    };

    /// <summary>A rider's: one done on the 1st, one on the 3rd, Podium Regular 131 / 200 and Hours Aloft under way.</summary>
    private static JsonObject Some(bool hidden = false, int tricky = 0)
    {
        var list = new JsonObject
        {
            ["first-chair"] = hidden ? State(1, 1) : State(1, 1, Start),
            ["going-up"] = hidden ? State(3, 2) : State(3, 2, Start, Start + 2 * Day),
            ["podium-regular"] = hidden ? State(50, 2) : State(131, 2, Start, Start + Day),
        };
        if (!hidden)
        {
            list["hours-aloft"] = State(60000, 0);
            list["postcards"] = State(0, 0);
        }
        return new JsonObject
        {
            ["set"] = 1,
            ["bars"] = new JsonObject { ["main"] = Bar(2, 49, 5, 98), ["tricky"] = Bar(0, 2, tricky, 4), ["ssx"] = Bar(0, 2, 0, 4) },
            ["list"] = list,
            ["special"] = new JsonObject { ["alpha-tester"] = hidden ? 0 : Start },
            ["shown"] = new JsonArray("going-up", "alpha-tester", "from-a-newer-hub"),
        };
    }

    private static string With(string profile, JsonObject? achievements, JsonObject? look = null, JsonArray? xp = null)
    {
        var p = JsonNode.Parse(profile)!.AsObject();
        if (achievements is not null)
        {
            p["achievements"] = achievements;
        }
        if (look is not null)
        {
            p["rider"]!["look"] = look;
        }
        if (xp is not null)
        {
            p["private"]!["xp_lines"] = xp;
        }
        return p.ToJsonString();
    }

    private void Hub(string profile, long viewer)
    {
        SignIn(viewer, viewer == 1007 ? "Twelve_Chars" : "Slope23");
        UseHubPath("/i/v1/accounts/by-name/Twelve_Chars", """{"status":"ok","id":1007,"name":"Twelve_Chars"}""");
        UseHubPath("/i/v1/accounts/1007", """
            {"account":{"id":1007,"name":"Twelve_Chars","name_set":true,"provider":"discord",
             "created_at":"2026-12-01T10:07:00Z","invite":"x","banned":false,"ban_reason":"","lobby":null,
             "racing":false,"signed_in":false,"build":"","build_label":"","name_changed_at":null,
             "name_cooldown_until":null,"families":[]}}
            """);
        UseHubPath("/i/v1/races", """{"items":[],"next":null}""");
        UseHubPath("/i/v1/accounts/1007/records", Bests());
        UseHubPath("/i/v1/accounts/1007/profile", profile);
    }

    private IRenderedComponent<RiderPage> Profile(string profile, long viewer = 1030)
    {
        Hub(profile, viewer);
        return Render<RiderPage>(p => p.Add(x => x.Name, "Twelve_Chars"));
    }

    private IRenderedComponent<RiderAchievementsPage> Page(string profile, string? group = null, long viewer = 1030)
    {
        Hub(profile, viewer);
        NavigateTo("/riders/Twelve_Chars/achievements" + (group is null ? "" : "?group=" + group));
        return Render<RiderAchievementsPage>(p => p.Add(x => x.Name, "Twelve_Chars"));
    }

    private static string Words(AngleSharp.Dom.IElement e) =>
        string.Join(' ', e.TextContent.Split((char[]?)null, StringSplitOptions.RemoveEmptyEntries));

    [Fact]
    public void The_rows_go_nearest_first_then_later_then_done_newest_first()
    {
        var page = Page(With(ProfileJson.Profile("Twelve_Chars"), Some()));
        var rows = page.FindAll(".ach-row");
        Assert.Equal(49, rows.Count);
        Assert.Equal("ach-podium-regular", rows[0].GetAttribute("data-test"));
        Assert.Contains("131 / 200", Words(rows[0]), StringComparison.Ordinal);
        Assert.Equal("65", rows[0].QuerySelector(".prof-bar__fill")!.GetAttribute("width"));
        Assert.Contains("2 of 3 steps done", Words(rows[0]), StringComparison.Ordinal);
        Assert.Equal("Coming later", Words(page.Find("[data-test=ach-postcards] .ach-row__state")));
        Assert.Equal(["ach-postcards", "ach-going-up", "ach-first-chair"], rows.TakeLast(3).Select(r => r.GetAttribute("data-test")));
        Assert.Equal("3 Dec 2026", Words(rows[47].QuerySelector(".ach-row__state")!));
        Assert.Equal("2 / 49 achievements", Words(page.Find("[data-test=ach-bar] .ach-bar__count")));
        Assert.Equal("5 %", Words(page.Find("[data-test=ach-bar] .ach-bar__percent")));
        Assert.DoesNotContain("Track Packs", Words(page.Find("[data-test=ach-groups]")), StringComparison.Ordinal);
    }

    [Fact]
    public void A_group_the_packs_and_the_special_ones()
    {
        var profile = With(ProfileJson.Profile("Twelve_Chars"), Some(tricky: 1));
        var page = Page(profile, "packs");
        Assert.Equal("SSX Tricky", Words(Assert.Single(page.FindAll("[data-test=ach-pack] .ach-bar__name"))));
        Assert.Equal(2, page.FindAll(".ach-row").Count);            // the SSX (2000) ones: no such pack
        var special = Page(profile, "special");
        Assert.Equal("ach-alpha-tester", special.Find(".ach-row").GetAttribute("data-test"));
        Assert.Equal("1 Dec 2026", Words(special.Find(".ach-row .ach-row__state")));
        Assert.Empty(special.FindAll("[data-test=crest]"));
    }

    [Fact]
    public void A_hidden_rider_shows_the_done_ones_without_dates()
    {
        var profile = With(ProfileJson.Profile("Twelve_Chars", hidden: true), Some(hidden: true));
        var page = Page(profile);
        Assert.Equal(3, page.FindAll(".ach-row").Count);
        Assert.All(page.FindAll(".ach-row__state"), s => Assert.Equal("Done", Words(s)));
        Assert.Contains("Podium Regular Finish in the top", Words(page.Find("[data-test=ach-podium-regular]")), StringComparison.Ordinal);
        Assert.DoesNotContain("2026", page.Find(".ach-rows").TextContent, StringComparison.Ordinal);
        Assert.Single(Page(profile, "special").FindAll(".ach-row"));
    }

    [Fact]
    public void The_profile_shows_the_bar_the_chosen_and_what_the_rider_wears()
    {
        var look = new JsonObject { ["nameplate"] = "rope", ["mark"] = "two-up", ["banner"] = "snowfall" };
        var page = Profile(With(ProfileJson.Profile("Twelve_Chars", frame: "everest"), Some(), look));
        Assert.Contains("ach-plate--rope", page.Find("[data-test=rider]").ClassName, StringComparison.Ordinal);
        Assert.Equal("Name mark: Two Up", page.Find(".prof-head__name .hub-mark").GetAttribute("alt"));
        Assert.Contains("ach-stripe--snowfall", page.Find("[data-test=ach-banner]").ClassName, StringComparison.Ordinal);
        Assert.Contains("hub-hex--everest", page.Find("[data-test=rider] .hub-hex").ClassName, StringComparison.Ordinal);
        Assert.Equal(["Going Up", "Alpha Tester"], page.FindAll("[data-test=ach-chosen] li").Select(Words));
        Assert.Empty(page.FindAll("[data-test=achievements] .ach-row"));       // the nearest: the rider's own only
    }

    [Fact]
    public void The_riders_own_profile_has_the_nearest_and_their_xp()
    {
        var xp = new JsonArray(
            new JsonObject { ["at"] = "2026-12-03T13:00:00Z", ["run_key"] = null, ["reason"] = "achievement", ["xp"] = 200,
                ["achievement"] = new JsonObject { ["id"] = "going-up", ["step"] = 2 } },
            new JsonObject { ["at"] = "2026-12-03T12:00:00Z", ["run_key"] = "r1", ["reason"] = "ride", ["xp"] = 1100 });
        var page = Profile(With(ProfileJson.Profile("Twelve_Chars", you: true), Some(), xp: xp), 1007);
        Assert.Equal(["ach-podium-regular", "ach-hours-aloft"],
            page.FindAll("[data-test=achievements] .ach-row").Take(2).Select(r => r.GetAttribute("data-test")));
        Assert.Equal(["Going Up 3 Dec 2026 +200", "Riding 3 Dec 2026 +1,100"],
            page.FindAll("[data-test=xp-lines] tbody tr").Select(Words));
    }

    [Fact]
    public void A_hub_without_achievements_leaves_the_parts_out()
    {
        var page = Profile(ProfileJson.Profile("Twelve_Chars", you: true), 1007);
        Assert.Empty(page.FindAll("[data-test=achievements], [data-test=xp-lines], .hub-mark, .ach-plated"));
        Assert.NotEmpty(page.FindAll(".prof-head__banner"));
        Assert.Empty(Page(ProfileJson.Profile("Twelve_Chars")).FindAll(".ach-row"));
    }

    [Fact]
    public void The_page_of_all_has_every_one_its_steps_and_rewards()
    {
        var page = Render<AchievementsPage>();
        Assert.Equal(54 + 7 + 3, page.FindAll(".ach-row").Count);
        var club = page.Find("[data-test=ach-podium-regular]");
        Assert.Equal(AchievementList.All.Single(a => a.Id == "podium-regular").Steps.Count, club.QuerySelectorAll(".ach-step").Length);
        foreach (var id in new[] { "postcards", "last-chair" })
        {
            Assert.Contains("Coming later", Words(page.Find($"[data-test=ach-{id}]")), StringComparison.Ordinal);
        }
        Assert.DoesNotContain("Coming later", Words(page.Find("[data-test=group-races]")), StringComparison.Ordinal);
        Assert.All(AchievementText.Rewards, r => Assert.Contains(r.Name, page.Markup.Replace("&#x27;", "'", StringComparison.Ordinal), StringComparison.Ordinal));
    }

    [Fact]
    public void Every_reward_has_its_picture()
    {
        var web = Path.GetFullPath(Path.Combine(AppContext.BaseDirectory, "..", "..", "..", "..", "..", "src", "Ssx3Web", "wwwroot"));
        var css = File.ReadAllText(Path.Combine(web, "css", "achievements.css"));
        foreach (var r in AchievementText.Rewards.Where(r => r.Kind != "title"))
        {
            string[] files = r.Kind switch
            {
                "banner" => [$"banners/{r.Id}", $"banners/{r.Id}-stripe"],
                "trail" => [],
                _ => [$"{r.Kind}s/{r.Id}"],
            };
            Assert.All(files, f => Assert.True(File.Exists(Path.Combine(web, "art", f + ".svg")), f));
            var rule = r.Kind switch { "banner" => "ach-stripe--", "trail" => "ach-trail--", "nameplate" => "ach-plate--", "card" => "ach-card--", _ => null };
            Assert.True(rule is null || css.Contains($".{rule}{r.Id} {{", StringComparison.Ordinal), r.Id);
        }
    }

    [Theory]
    [InlineData(1559999, "cm", "15.5 km")]
    [InlineData(3599999, "ms", "59 min")]
    [InlineData(9000000, "ms", "2 h 30 min")]
    [InlineData(3194, "cm/s", "114 km/h")]
    [InlineData(99999999, "points", "99,999,999")]
    [InlineData(8848, "m", "8,848 m")]
    public void Numbers_read_as_in_the_game_and_never_round_up(long n, string unit, string text) =>
        Assert.Equal(text, AchievementText.Number(n, unit));

    [Fact]
    public void A_mark_goes_beside_the_name_only_when_the_hub_sends_one()
    {
        var row = new HubRecordRow(1, 41, "WWWWMMMMWWWW", false, 4, "Zoe", 113333, DateTimeOffset.UnixEpoch, "b", "", "alpha",
            "r1", 1, false);
        var rows = new[] { row with { Look = new HubLook(Mark: "lightning") }, row, row with { Look = new HubLook(Mark: "new-one") } };
        var table = Render<BoardTable>(p => p.Add(x => x.Rows, rows).Add(x => x.Kind, "time_ms").Add(x => x.Caption, "c"));
        var mark = Assert.Single(table.FindAll(".hub-mark"));
        Assert.Equal("", mark.GetAttribute("alt"));
        Assert.Equal("WWWWMMMMWWWW", mark.PreviousElementSibling!.TextContent);
    }
}
