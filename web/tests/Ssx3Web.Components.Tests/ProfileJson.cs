using System.Text.Json.Nodes;

namespace Ssx3Web.Components.Tests;

/// <summary>
/// Round R4: the hub's profile and ladder replies (the contract's Profile and RankedLadder) for the component tests,
/// made-up riders only: a profile with each ladder's state set by the test, hidden or shown, and a ladder of rows.
/// Round UR (RANKED.md 19): the ladders are race and freestyle (round LM: was trick); no level gate; every match of 2
/// or more humans is rated.
/// </summary>
internal static class ProfileJson
{
    /// <summary>A ladder's state: <c>ranked</c> with a label and points, <c>placement</c> or <c>unranked</c> (an old
    /// hub's <c>locked</c> too); Champion's place and gate, and the peak, when given.</summary>
    public static JsonObject Ladder(string state, string? label = null, int? rp = null, int? inDivision = null,
        int played = 0, int matches = 0, int wins = 0, int? championPlace = null, JsonObject? gate = null,
        string? peak = null, int? peakRp = null)
    {
        var tier = label?.Split(' ')[0].ToLowerInvariant();
        return new JsonObject
        {
            ["state"] = state,
            ["placement"] = state == "placement" ? new JsonObject { ["played"] = played, ["of"] = 5 } : null,
            ["matches"] = matches,
            ["wins"] = wins,
            ["tier"] = state == "ranked" ? tier : null,
            ["division"] = state == "ranked" && tier != "champion" ? 1 : null,
            ["label"] = state == "ranked" ? label : null,
            ["rp"] = rp,
            ["in_division"] = inDivision,
            ["champion_place"] = championPlace,
            ["champion_gate"] = gate,
            ["peak"] = peak is null ? null
                : new JsonObject { ["label"] = peak, ["rp"] = peakRp ?? rp ?? 0, ["at"] = "2026-12-02T12:30:00Z" },
        };
    }

    /// <summary>Champion's gate: <paramref name="opponents"/> of 8 and <paramref name="matches"/> of 20.</summary>
    public static JsonObject Gate(int opponents, int matches) =>
        new() { ["opponents"] = opponents, ["of"] = 8, ["matches"] = matches, ["matches_of"] = 20 };

    /// <summary>A profile of <paramref name="name"/>: stats shown (totals, a course, recent matches: a rated race, a
    /// Freestyle placement match in a private lobby and an unrated solo race) unless <paramref name="hidden"/> for
    /// another viewer; <paramref name="you"/> adds the rider's own part (<paramref name="nextKind"/>: its next unlock's kind).
    /// </summary>
    public static string Profile(string name, JsonObject? race = null, JsonObject? freestyle = null,
        bool hidden = false, bool you = false, bool banned = false, int level = 6, string? frame = null,
        int placedRace = 3, int placedFreestyle = 0, bool pastSeason = false, string? title = "Fresh Tracks", bool own = false,
        string nextKind = "title")
    {
        var showStats = !hidden || you;
        var seasons = new JsonArray();
        if (pastSeason)
        {
            seasons.Add(new JsonObject
            {
                ["id"] = "preseason", ["label"] = "Preseason", ["current"] = false,
                ["race"] = new JsonObject { ["final"] = "Silver III", ["peak"] = "Gold I" },
                ["freestyle"] = new JsonObject { ["final"] = null, ["peak"] = null },
            });
        }
        seasons.Add(new JsonObject
        {
            ["id"] = "alpha", ["label"] = "Alpha", ["current"] = true,
            ["race"] = new JsonObject { ["final"] = null, ["peak"] = race?["peak"]?["label"]?.GetValue<string>() },
            ["freestyle"] = new JsonObject { ["final"] = null, ["peak"] = null },
        });
        var season = new JsonObject
        {
            ["id"] = "alpha", ["label"] = "Alpha", ["current"] = true,
            ["riders"] = new JsonObject { ["race"] = placedRace, ["freestyle"] = placedFreestyle },
        };
        var profile = new JsonObject
        {
            ["rider"] = new JsonObject
            {
                ["name"] = name, ["deleted"] = false, ["you"] = you, ["member_since"] = "2026-12-01T10:07:00Z",
                ["title"] = title is null ? null : new JsonObject { ["id"] = "fresh-tracks", ["name"] = title },
                ["frame"] = frame ?? "plain", ["banner"] = 2, ["main_character"] = 4, ["main_character_name"] = "Zoe",
                ["featured"] = new JsonObject { ["board"] = "race-ara1", ["run_id"] = 41 },
                ["hidden"] = hidden,
            },
            ["level"] = you || own
                ? new JsonObject
                {
                    ["level"] = level, ["xp"] = 3136, ["into_level"] = 336, ["level_xp"] = 900,
                    ["next_unlock"] = nextKind == "ranked"
                        ? new JsonObject { ["level"] = 5, ["kind"] = "ranked", ["id"] = "ranked", ["name"] = "Ranked" }
                        : new JsonObject { ["level"] = level + 1, ["kind"] = nextKind, ["id"] = "carver",
                            ["name"] = "Carver" },
                }
                : new JsonObject { ["level"] = level },
            ["ranked"] = banned ? null : new JsonObject
            {
                ["season"] = season,
                ["race"] = race ?? Ladder("unranked"),
                ["freestyle"] = freestyle ?? Ladder("unranked"),
                ["seasons"] = seasons,
            },
            ["totals"] = showStats ? new JsonObject
            {
                ["races"] = 31, ["heats"] = 34, ["finished"] = 29, ["wins"] = 7, ["podiums"] = 15,
                ["ride_minutes"] = 396, ["free_ride_minutes"] = 45, ["courses"] = 2,
                ["first_race_at"] = "2026-12-01T13:00:00Z", ["last_race_at"] = "2026-12-02T13:00:00Z",
                ["favourite"] = new JsonObject { ["board"] = "race-ara1", ["title"] = "Snow Jam", ["event"] = "race" },
            } : null,
            ["records"] = new JsonObject
            {
                ["top"] = new JsonArray(Best(41, 1, "race-ara1", "Snow Jam - Race", "time_ms", 113333, 30)),
                ["total"] = 2,
            },
            ["courses"] = showStats ? new JsonArray(
                Course("ssx3", "ara1", "Snow Jam", "race", "race-ara1", 20, 5, 9, 242.5, 116830, "time_ms", 3),
                Course("tricky", "t1", "Garibaldi", "race", null, 11, 2, 6, 61, null, null, null)) : null,
            ["recent"] = showStats ? new JsonArray(new JsonObject
            {
                ["run_key"] = "r1", ["at"] = "2026-12-02T13:00:00Z", ["title"] = "Snow Jam", ["event"] = "race",
                ["format"] = "", ["ranked"] = "race", ["place"] = 2, ["humans"] = 2, ["riders"] = 2,
                ["value"] = 118000, ["kind"] = "time_ms", ["rp_change"] = 20, ["rp_place"] = 23, ["rp_catch_up"] = -3,
            }, new JsonObject
            {
                ["run_key"] = "r2", ["at"] = "2026-12-02T12:50:00Z", ["title"] = "Crow's Nest", ["event"] = "bigair",
                ["format"] = "jam", ["ranked"] = "freestyle", ["place"] = 1, ["humans"] = 3, ["riders"] = 3,
                ["value"] = 35000, ["kind"] = "score", ["rp_change"] = null, ["rp_place"] = null,
                ["rp_catch_up"] = null, ["placement"] = new JsonObject { ["played"] = 2, ["of"] = 5 },
            }, new JsonObject
            {
                ["run_key"] = "r3", ["at"] = "2026-12-02T12:40:00Z", ["title"] = "Snow Jam", ["event"] = "race",
                ["format"] = "", ["ranked"] = null, ["place"] = 1, ["humans"] = 1, ["riders"] = 6,
                ["value"] = 117000, ["kind"] = "time_ms", ["rp_change"] = null, ["rp_place"] = null,
                ["rp_catch_up"] = null,
            }) : null,
        };
        if (you)
        {
            profile["private"] = new JsonObject
            {
                ["xp_lines"] = new JsonArray(), ["cooldowns"] = new JsonObject(), ["owned"] = new JsonArray(),
                ["prefs"] = new JsonObject { ["hidden"] = hidden, ["title"] = "fresh-tracks", ["frame"] = null,
                    ["banner"] = 2, ["featured_run"] = 41 },
            };
        }
        return profile.ToJsonString();
    }

    /// <summary>A best's row (BestRow).</summary>
    public static JsonObject Best(long runId, int rank, string board, string boardName, string kind, long value,
        int entries) => new()
    {
        ["rank"] = rank, ["run_id"] = runId, ["name"] = "Twelve_Chars", ["deleted"] = false, ["character"] = 4,
        ["character_name"] = "Zoe", ["value"] = value, ["at"] = "2026-12-02T13:00:00Z", ["build"] = "b",
        ["build_label"] = "", ["epoch"] = "alpha", ["run_key"] = $"race{runId}_1_20261202-130000", ["heat"] = 1,
        ["you"] = false, ["board"] = board, ["board_name"] = boardName, ["kind"] = kind, ["entries"] = entries,
        ["format"] = null,
    };

    /// <summary>The rider's bests reply (both the profile's top and one more).</summary>
    public static string Bests() => new JsonObject
    {
        ["epoch"] = "alpha",
        ["bests"] = new JsonArray(Best(41, 1, "race-ara1", "Snow Jam - Race", "time_ms", 113333, 30),
            Best(52, 4, "bigair-aba1", "Crow's Nest - Big Air", "score", 35000, 9)),
    }.ToJsonString();

    private static JsonObject Course(string game, string code, string title, string eventKind, string? board,
        int races, int wins, int podiums, double minutes, long? best, string? kind, int? rank) => new()
    {
        ["game"] = game, ["pack"] = game == "ssx3" ? null : 1, ["location"] = 0, ["code"] = code, ["title"] = title,
        ["event"] = eventKind, ["board"] = board, ["races"] = races, ["finished"] = races, ["wins"] = wins,
        ["podiums"] = podiums, ["minutes"] = minutes,
        ["best"] = best is { } v ? new JsonObject { ["value"] = v, ["kind"] = kind, ["rank"] = rank, ["entries"] = 30,
            ["run_id"] = 41 } : null,
        ["last_at"] = "2026-12-02T13:00:00Z",
    };

    /// <summary>A ladder's row.</summary>
    public static JsonObject Row(int place, string name, string label, int rp, int matches = 6, int wins = 2,
        bool you = false) => new()
    {
        ["place"] = place, ["name"] = name, ["deleted"] = false, ["label"] = label, ["rp"] = rp,
        ["matches"] = matches, ["wins"] = wins, ["you"] = you,
    };

    /// <summary>A ladder reply: <paramref name="rows"/> on the page, <paramref name="total"/> placed, the rows
    /// around the viewer, two seasons.</summary>
    public static string LadderReply(string ladder, int total, JsonObject[] rows, JsonObject[]? around = null,
        int page = 1, bool twoSeasons = true) => new JsonObject
    {
        ["ladder"] = ladder,
        ["season"] = new JsonObject
        {
            ["id"] = "alpha", ["label"] = "Alpha", ["current"] = true,
            ["riders"] = new JsonObject { ["race"] = ladder == "race" ? total : 0,
                ["freestyle"] = ladder == "freestyle" ? total : 0 },
        },
        ["total"] = total, ["page"] = page, ["limit"] = 25,
        ["rows"] = new JsonArray([.. rows]),
        ["few"] = total < 10,
        ["around"] = around is null ? null : new JsonArray([.. around]),
        ["seasons"] = twoSeasons
            ? new JsonArray(new JsonObject { ["id"] = "preseason", ["label"] = "Preseason", ["current"] = false },
                new JsonObject { ["id"] = "alpha", ["label"] = "Alpha", ["current"] = true })
            : new JsonArray(new JsonObject { ["id"] = "alpha", ["label"] = "Alpha", ["current"] = true }),
    }.ToJsonString();
}
