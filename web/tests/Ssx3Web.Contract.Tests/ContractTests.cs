using System.Text.Json;
using Ssx3Web.Hub;

namespace Ssx3Web.Contract.Tests;

/// <summary>
/// Round WB1 (WEB.md 3.5 H2, 8): every call of web/contracts/internal-api.json against the real hub on its fixture
/// (HUB.md 40.7): each reply's status and shape. The fixture's ids are HUB.md 40.7's.
/// </summary>
public sealed class ContractTests(ReadHub read, WriteHub write, CtmHub ctm)
    : IClassFixture<ReadHub>, IClassFixture<WriteHub>, IClassFixture<CtmHub>
{
    private const string CareerRace = "ctm1_02_event0_37490_20261202-140000";    // round K8: the --ctm fixture's
    private const string HeatsRace = "race14_37414_20261202-130600";
    private const string AiRace = "race1_37401_20261201-130100";
    private const string DeletedRace = "race15_37415_20261202-131600";
    private const string SavedReplay = "4CN7SPTU";      // round RP2: the alpha's first Snow Jam's (saved, checked)
    private const string ChangedReplay = "PZNTJ8ZU";    // the Metro-City tie's (changed on 0.6.1)
    private const string RemovedReplay = "J2SNSGUB";    // HeatsRace's (removed by a moderator)

    /// <summary>The reads, on the hub without writes.</summary>
    internal static readonly Case[] Reads =
    [
        new("getStatus", "GET", "/i/v1/status", 200),
        new("listAccounts", "GET", "/i/v1/accounts?limit=3", 200),
        new("listAccounts", "GET", "/i/v1/accounts?query=zeph", 200),
        new("listAccounts", "GET", "/i/v1/accounts?after=not-a-cursor", 400),
        new("listAccounts", "GET", "/i/v1/accounts?limit=101", 400),
        new("getAccount", "GET", "/i/v1/accounts/1001", 200),
        new("getAccount", "GET", "/i/v1/accounts/1005", 200),
        new("getAccount", "GET", "/i/v1/accounts/99", 404),
        new("getAccount", "GET", "/i/v1/accounts/abc", 400),
        new("getAccountByDiscord", "GET", "/i/v1/accounts/by-discord/100000000000001001", 200),
        new("getAccountByDiscord", "GET", "/i/v1/accounts/by-discord/100000000000009999", 200),
        new("getAccountByDiscord", "GET", "/i/v1/accounts/by-discord/100000000000001006", 200),
        new("getAccountByDiscord", "GET", "/i/v1/accounts/by-discord/x1", 400),
        new("getAccountByName", "GET", "/i/v1/accounts/by-name/zephyr", 200),
        new("getAccountByName", "GET", "/i/v1/accounts/by-name/Hailstorm", 200),
        new("getAccountByName", "GET", "/i/v1/accounts/by-name/Gone_Rider", 200),
        new("checkName", "GET", "/i/v1/names/Zephyr", 200),
        new("checkName", "GET", "/i/v1/names/Newrider?account=1002", 200),
        new("checkName", "GET", "/i/v1/names/Newname?account=1004", 200),
        new("checkName", "GET", "/i/v1/names/a", 200),
        new("checkName", "GET", "/i/v1/names/Newrider?account=99", 404),
        new("getAccountRecords", "GET", "/i/v1/accounts/1001/records", 200),
        new("getAccountProfile", "GET", "/i/v1/accounts/1001/profile", 200),
        new("getAccountProfile", "GET", "/i/v1/accounts/1001/profile?viewer=1001", 200),
        new("getAccountProfile", "GET", "/i/v1/accounts/1003/profile?viewer=1001", 200),
        new("getAccountProfile", "GET", "/i/v1/accounts/1005/profile", 200),
        new("getAccountProfile", "GET", "/i/v1/accounts/1008/profile?viewer=1008", 200),     // round R4: ranked
        new("getAccountProfile", "GET", "/i/v1/accounts/1009/profile?viewer=1001", 200),
        new("getAccountProfile", "GET", "/i/v1/accounts/1001/profile?season=nope", 404),
        new("getAccountProfile", "GET", "/i/v1/accounts/99/profile", 404),
        new("getAccountProfile", "GET", "/i/v1/accounts/1001/profile?viewer=abc", 400),
        new("getRankedLadder", "GET", "/i/v1/ranked/race", 200),
        new("getRankedLadder", "GET", "/i/v1/ranked/race?viewer=1009&around=me", 200),            // round R4
        new("getRankedLadder", "GET", "/i/v1/ranked/freestyle?viewer=1001&around=me&page=2&limit=10", 200),     // UR
        new("getRankedLadder", "GET", "/i/v1/ranked/race?season=nope", 404),
        new("getRankedLadder", "GET", "/i/v1/ranked/nope", 404),
        new("getRankedLadder", "GET", "/i/v1/ranked/race?limit=0", 400),
        new("getAccountRecords", "GET", "/i/v1/accounts/1001/records?epoch=preview", 200),
        new("getAccountRecords", "GET", "/i/v1/accounts/1007/records", 200),
        new("exportAccount", "GET", "/i/v1/accounts/1001/export", 200),
        new("exportAccount", "GET", "/i/v1/accounts/1004/export", 200),
        new("exportAccount", "GET", "/i/v1/accounts/99/export", 404),
        new("listInvites", "GET", "/i/v1/invites", 200),
        new("listLiveRaces", "GET", "/i/v1/races/live", 200),
        new("listRaces", "GET", "/i/v1/races?limit=2", 200),
        new("listRaces", "GET", "/i/v1/races?outcome=all&limit=100", 200),
        new("listRaces", "GET", "/i/v1/races?account=1001&track=ara1", 200),
        new("listRaces", "GET", "/i/v1/races?event=bigair", 200),
        new("listRaces", "GET", "/i/v1/races?board=race-ara1", 200),                   // round TO (0.7.0)
        new("listRaces", "GET", "/i/v1/races?board=race-tricky-000000000000", 404),
        new("getRace", "GET", "/i/v1/races/" + HeatsRace, 200),
        new("getRace", "GET", "/i/v1/races/" + AiRace, 200),
        new("getRace", "GET", "/i/v1/races/" + DeletedRace, 200),
        new("getRace", "GET", "/i/v1/races/race99_37499_20260101-000000", 404),
        new("listBoards", "GET", "/i/v1/records", 200),
        new("listBoards", "GET", "/i/v1/records?epoch=preview", 200),
        new("listBoards", "GET", "/i/v1/records?epoch=nope", 404),
        new("listBoards", "GET", "/i/v1/records?top=3", 200),               // round WLB: each board's top 3
        new("listBoards", "GET", "/i/v1/records?top=3&epoch=preview", 200),
        new("listBoards", "GET", "/i/v1/records?top=4", 400),
        new("getBoard", "GET", "/i/v1/records/race-ara1?limit=50&viewer=1001", 200),
        new("getBoard", "GET", "/i/v1/records/race-ara1?page=3&limit=25", 200),
        new("getBoard", "GET", "/i/v1/records/race-ara1?around=1030&limit=5", 200),
        new("getBoard", "GET", "/i/v1/records/race-bra2?epoch=preview", 200),
        new("getBoard", "GET", "/i/v1/records/superpipe-ehp3", 200),
        new("getBoard", "GET", "/i/v1/records/race-ara1?limit=51", 400),
        new("getBoard", "GET", "/i/v1/records/nope", 404),
        new("listRuns", "GET", "/i/v1/runs?limit=100", 200),
        new("listRuns", "GET", "/i/v1/runs?removed=true", 200),
        new("listRuns", "GET", "/i/v1/runs?account=1001&board=race-ara1", 200),
        new("listModeration", "GET", "/i/v1/runs/log", 200),
        new("getRun", "GET", "/i/v1/runs/63", 200),
        new("getRun", "GET", "/i/v1/runs/62", 200),
        new("getRun", "GET", "/i/v1/runs/9999", 404),
        new("listCrashes", "GET", "/i/v1/crashes", 200),
        new("getCrash", "GET", "/i/v1/crashes/20261202-130000_acc1001_1", 200),
        new("getCrash", "GET", "/i/v1/crashes/nope", 404),
        new("getReplay", "GET", "/i/v1/replays/" + SavedReplay, 200),          // round RP2
        new("getReplay", "GET", "/i/v1/replays/pznt-j8zu", 200),
        new("getReplay", "GET", "/i/v1/replays/" + RemovedReplay, 200),
        new("getReplay", "GET", "/i/v1/replays/ABCDEFGH", 404),
        new("getReplay", "GET", "/i/v1/replays/nope", 404),
    ];

    /// <summary>The writes, in order, on the hub with writes (each changes what the next sees).</summary>
    internal static readonly Case[] Writes =
    [
        new("renameAccount", "PUT", "/i/v1/accounts/1002/name", 200, """{"name": "Kestrel2"}"""),
        new("renameAccount", "PUT", "/i/v1/accounts/1002/name", 200, """{"name": "Kestrel2"}"""),
        new("putAccountProfilePrefs", "PUT", "/i/v1/accounts/1002/profile-prefs", 200, """{"hidden": true}"""),
        new("putAccountProfilePrefs", "PUT", "/i/v1/accounts/1002/profile-prefs", 200, """{"hidden": true}"""),
        new("putAccountProfilePrefs", "PUT", "/i/v1/accounts/1002/profile-prefs", 200,
            """{"title": "fresh-tracks", "banner": 2}"""),
        new("putAccountProfilePrefs", "PUT", "/i/v1/accounts/1002/profile-prefs", 400, """{"title": "summit"}"""),
        new("putAccountProfilePrefs", "PUT", "/i/v1/accounts/1002/profile-prefs", 400, """{"colour": 1}"""),
        new("putAccountProfilePrefs", "PUT", "/i/v1/accounts/99/profile-prefs", 404, """{"hidden": true}"""),
        new("renameAccount", "PUT", "/i/v1/accounts/1003/name", 409, """{"name": "Zephyr"}"""),
        new("renameAccount", "PUT", "/i/v1/accounts/1003/name", 400, """{"name": "a"}"""),
        new("renameAccount", "PUT", "/i/v1/accounts/1004/name", 409, """{"name": "Glacier2"}"""),
        new("renameAccount", "PUT", "/i/v1/accounts/1004/name", 200, """{"name": "Glacier2", "force": true}"""),
        new("renameAccount", "PUT", "/i/v1/accounts/1003/name", 400, """{"name": "Nimbus2", "extra": 1}"""),
        new("renameAccount", "PUT", "/i/v1/accounts/99/name", 404, """{"name": "Nobody"}"""),
        new("kickAccount", "POST", "/i/v1/accounts/1003/kick", 200),
        new("revokeAccount", "POST", "/i/v1/accounts/1003/revoke", 200),
        new("banAccount", "POST", "/i/v1/accounts/1008/ban", 200),
        new("banAccount", "POST", "/i/v1/accounts/1008/ban", 200),
        new("unbanAccount", "POST", "/i/v1/accounts/1008/unban", 200),
        new("banAccount", "POST", "/i/v1/accounts/99/ban", 404),
        new("banDiscord", "POST", "/i/v1/accounts/discord:100000000000007777/ban", 200),
        new("unbanDiscord", "POST", "/i/v1/accounts/discord:100000000000007777/unban", 200),
        new("signOutDevice", "DELETE", "/i/v1/accounts/1001/families/fx1001b", 200),
        new("signOutDevice", "DELETE", "/i/v1/accounts/1001/families/fx1001b", 200),
        new("signOutDevice", "DELETE", "/i/v1/accounts/1001/families/nope", 404),
        new("makeInvite", "POST", "/i/v1/invites", 200, """{"note": "contract"}"""),
        new("withdrawInvites", "DELETE", "/i/v1/invites/contract", 200),
        new("setMaintenance", "PUT", "/i/v1/maintenance", 200, """{"message": "Back soon"}"""),
        new("setMaintenance", "PUT", "/i/v1/maintenance", 400, """{"message": ""}"""),
        new("clearMaintenance", "DELETE", "/i/v1/maintenance", 200),
        new("endRace", "POST", "/i/v1/races/1/end", 404),
        new("endAllRaces", "POST", "/i/v1/races/all/end", 200),
        new("removeRun", "POST", "/i/v1/runs/5/remove", 200),
        new("restoreRun", "POST", "/i/v1/runs/5/restore", 200),
        new("removeRun", "POST", "/i/v1/runs/9999/remove", 404),
        new("removeAccountRuns", "POST", "/i/v1/accounts/1003/runs/remove", 200, """{"board": "all"}"""),
        new("restoreAccountRuns", "POST", "/i/v1/accounts/1003/runs/restore", 200, """{"board": "race-ara1"}"""),
        new("removeAccountRuns", "POST", "/i/v1/accounts/1003/runs/remove", 404, """{"board": "nope"}"""),
        new("removeReplay", "POST", "/i/v1/replays/" + ChangedReplay + "/remove", 200),      // round RP2
        new("removeReplay", "POST", "/i/v1/replays/" + ChangedReplay + "/remove", 200),
        new("restoreReplay", "POST", "/i/v1/replays/" + ChangedReplay + "/restore", 200),
        new("restoreReplay", "POST", "/i/v1/replays/" + RemovedReplay + "/restore", 200),
        new("removeReplay", "POST", "/i/v1/replays/ABCDEFGH/remove", 404),
        new("voidRace", "POST", "/i/v1/races/" + AiRace + "/void", 200),
        new("voidRace", "POST", "/i/v1/races/" + AiRace + "/void", 200, """{"undo": true}"""),
        new("voidRace", "POST", "/i/v1/races/" + AiRace + "/void", 200, """{"account": 1001}"""),
        new("voidRace", "POST", "/i/v1/races/" + AiRace + "/void", 400, """{"account": "1001"}"""),
        new("voidRace", "POST", "/i/v1/races/race99_37499_20260101-000000/void", 404),
        new("deleteAccount", "POST", "/i/v1/accounts/1009/delete", 200),
        new("deleteAccount", "POST", "/i/v1/accounts/1009/delete", 404),
        // Round WR: redeem's refusals and an id that has an account (the made account: Redeem_makes_an_account_...)
        new("redeemAccount", "POST", "/i/v1/accounts/redeem", 400,
            """{"discord_id": "200000000000000001", "invite": "AAAAA-BBBBB", "name": "Newbie_1"}"""),
        new("redeemAccount", "POST", "/i/v1/accounts/redeem", 400,
            """{"discord_id": "200000000000000001", "invite": "AAAAA-BBBBB", "name": "Newbie_1", "x": 1}"""),
        new("redeemAccount", "POST", "/i/v1/accounts/redeem", 403,
            """{"discord_id": "100000000000009999", "invite": "AAAAA-BBBBB", "name": "Newbie_1"}"""),
        new("redeemAccount", "POST", "/i/v1/accounts/redeem", 200,
            """{"discord_id": "100000000000001001", "invite": "AAAAA-BBBBB", "name": "Newbie_1"}"""),
    ];

    /// <summary>Round K8: the reads of a hub with --ctm (HUB.md 77): the career progress boards, and the records with
    /// their career tag.</summary>
    internal static readonly Case[] CtmReads =
    [
        new("listProgress", "GET", "/i/v1/progress", 200),
        new("listProgress", "GET", "/i/v1/progress?top=3", 200),
        new("listProgress", "GET", "/i/v1/progress?top=9", 400),
        new("getProgressBoard", "GET", "/i/v1/progress/medals", 200),
        new("getProgressBoard", "GET", "/i/v1/progress/medals?viewer=1001&around=1001&limit=1&page=2", 200),
        new("getProgressBoard", "GET", "/i/v1/progress/collectibles?viewer=1003", 200),
        new("getProgressBoard", "GET", "/i/v1/progress/nope", 404),
        new("getProgressBoard", "GET", "/i/v1/progress/medals?limit=0", 400),
        new("getBoard", "GET", "/i/v1/records/race-ara1?viewer=1001", 200),
        new("listBoards", "GET", "/i/v1/records?top=3", 200),
        new("getAccountRecords", "GET", "/i/v1/accounts/1001/records", 200),
        new("listRuns", "GET", "/i/v1/runs?board=race-ara1", 200),
        new("getRace", "GET", "/i/v1/races/" + CareerRace, 200),
        new("exportAccount", "GET", "/i/v1/accounts/1001/export", 200),    // round K17: with an online career
        new("getAccountProfile", "GET", "/i/v1/accounts/1001/profile?viewer=1001", 200),   // round K19: medals won
    ];

    /// <summary>The contract uses only its keyword subset, and every reference resolves.</summary>
    [Fact]
    public void Contract_is_well_formed()
    {
        Assert.Empty(Expect.Contract.SelfCheck());
        var ids = Expect.Contract.Operations().Select(o => o.Id).ToList();
        Assert.Equal(ids.Count, ids.Distinct().Count());
        var text = File.ReadAllText(Expect.Contract.Path);
        Assert.All(text.Split('\n'), line => Assert.True(line.Length <= 120 && line.All(char.IsAscii), line));
    }

    /// <summary>Every operation the contract lists is called by a case here.</summary>
    [Fact]
    public void Every_operation_is_tested()
    {
        var tested = Reads.Concat(Writes).Concat(CtmReads).Select(c => c.Op).ToHashSet();
        var all = Expect.Contract.Operations().Select(o => o.Id).ToHashSet();
        Assert.Empty(all.Except(tested));
        Assert.Empty(tested.Except(all));
    }

    /// <summary>Each case's operation is the one its method and path name in the contract.</summary>
    [Fact]
    public void Cases_name_their_operations()
    {
        var ops = Expect.Contract.Operations().ToList();
        foreach (var c in Reads.Concat(Writes).Concat(CtmReads))
        {
            var path = c.Path.Split('?')[0];
            var matches = ops.Where(o => o.Method == c.Method && PathMatches(o.Path, path)).ToList();
            var literal = matches.Where(o => !o.Path.Contains('{', StringComparison.Ordinal)).ToList();
            var op = (literal.Count > 0 ? literal : matches).Select(o => o.Id).ToList();
            Assert.True(op.Contains(c.Op), $"{c}: the contract's operations for it: {string.Join(", ", op)}");
        }
    }

    /// <summary>Every read's reply has the contract's shape.</summary>
    [Fact]
    public async Task Reads_match_the_contract()
    {
        var problems = new List<string>();
        foreach (var c in Reads)
        {
            problems.AddRange(Expect.Matches(c, await read.CallAsync(c.Method, c.Path)));
        }
        Assert.True(problems.Count == 0, string.Join("\n", problems));
    }

    /// <summary>Round K8: every read of a hub with --ctm has the contract's shape; the career run is tagged solo
    /// beside the open runs (null), and a hub without --ctm has neither the tag nor the progress calls.</summary>
    [Fact]
    public async Task Ctm_reads_match_the_contract_and_tag_career_runs()
    {
        var problems = new List<string>();
        foreach (var c in CtmReads)
        {
            problems.AddRange(Expect.Matches(c, await ctm.CallAsync(c.Method, c.Path)));
        }
        Assert.True(problems.Count == 0, string.Join("\n", problems));
        var runs = (await ctm.CallAsync("GET", "/i/v1/runs?board=race-ara1")).Json!.Value.GetProperty("items")
            .EnumerateArray().ToList();
        Assert.Contains(runs, r => r.GetProperty("run_key").GetString() == CareerRace
                                   && r.GetProperty("career").GetString() == "solo");
        Assert.Contains(runs, r => r.GetProperty("career").ValueKind == JsonValueKind.Null);
        var race = (await ctm.CallAsync("GET", "/i/v1/races/" + CareerRace)).Json!.Value.GetProperty("race");
        Assert.Equal("solo", race.GetProperty("career").GetString());
        var medals = (await ctm.CallAsync("GET", "/i/v1/progress/medals?viewer=1001")).Json!.Value;
        Assert.Equal(["Kestrel", "Zephyr"], medals.GetProperty("rows").EnumerateArray()
            .Select(r => r.GetProperty("name").GetString()));
        Assert.True(medals.GetProperty("viewer_row").GetProperty("you").GetBoolean());
        var career = (await ctm.CallAsync("GET", "/i/v1/accounts/1001/export")).Json!.Value.GetProperty("export")
            .GetProperty("career");
        Assert.Equal(JsonValueKind.Object, career.ValueKind);       // round K17: the data export holds the career
        Assert.NotEmpty(career.GetProperty("summary").EnumerateObject());
        Assert.True(career.GetProperty("summary").GetProperty("account").TryGetProperty("money", out _));   // K18
        Assert.NotEmpty(career.GetProperty("progress").EnumerateArray());

        // Round K19: the medals each rider has won, the rider with the most first; in the profile and the export
        var profile = (await ctm.CallAsync("GET", "/i/v1/accounts/1001/profile?viewer=1001")).Json!.Value;
        var won = profile.GetProperty("medals_won");
        Assert.Equal(["Zoe", "Griff"], won.EnumerateArray().Select(r => r.GetProperty("character_name").GetString()));
        Assert.Equal(2, won[0].GetProperty("race").GetProperty("gold").GetInt32());
        Assert.Equal(1, won[0].GetProperty("freestyle").GetProperty("platinum").GetInt32());
        Assert.Equal(1, won[0].GetProperty("peak_runs").GetProperty("bronze").GetInt32());
        Assert.Equal(1, won[1].GetProperty("rivals").GetProperty("gold").GetInt32());
        Assert.Equal(won.GetRawText(), career.GetProperty("medals_won").GetRawText());
        Assert.Empty((await ctm.CallAsync("GET", "/i/v1/accounts/1002/profile?viewer=1002")).Json!.Value
            .GetProperty("medals_won").EnumerateArray());
        Assert.False((await read.CallAsync("GET", "/i/v1/accounts/1001/profile?viewer=1001")).Json!.Value
            .TryGetProperty("medals_won", out _));

        Assert.Equal(404, (await read.CallAsync("GET", "/i/v1/progress")).Status);
        var plain = (await read.CallAsync("GET", "/i/v1/runs?board=race-ara1")).Json!.Value.GetProperty("items");
        Assert.All(plain.EnumerateArray(), r => Assert.False(r.TryGetProperty("career", out _)));
    }

    /// <summary>Every write's reply has the contract's shape; a repeated write answers changed: false.</summary>
    [Fact]
    public async Task Writes_match_the_contract()
    {
        var problems = new List<string>();
        var changed = new List<bool>();
        foreach (var c in Writes)
        {
            var reply = await write.CallAsync(c.Method, c.Path, c.Body);
            problems.AddRange(Expect.Matches(c, reply));
            if (reply is { Status: 200, Json: { } json } && json.TryGetProperty("changed", out var ch))
            {
                changed.Add(ch.GetBoolean());
            }
        }
        Assert.True(problems.Count == 0, string.Join("\n", problems));
        // The second rename and the second ban changed nothing (HUB.md 40.3).
        Assert.Equal([true, false], changed.Take(2));
    }

    /// <summary>Round WR (HUB.md 40.5): an invite redeemed: the account made with its name (changed true), the code
    /// used once, a taken name refused with nothing spent; and the site's client reads the made account.</summary>
    [Fact]
    public async Task Redeem_makes_an_account_by_the_hubs_rules()
    {
        async Task<string> InviteAsync(string note) => (await write.CallAsync("POST", "/i/v1/invites",
            $$"""{"note": "{{note}}"}""")).Json!.Value.GetProperty("invite").GetProperty("code").GetString()!;
        async Task<Reply> RedeemAsync(string discordId, string code, string name, int status)
        {
            var body = JsonSerializer.Serialize(new Dictionary<string, string>
            {
                ["discord_id"] = discordId, ["discord_username"] = "Contract", ["invite"] = code, ["name"] = name,
            });
            var reply = await write.CallAsync("POST", "/i/v1/accounts/redeem", body, actor: "0",
                reason: "redeem%20an%20invite%20on%20the%20website");
            Assert.Empty(Expect.Matches(new Case("redeemAccount", "POST", "/i/v1/accounts/redeem", status, body),
                reply));
            return reply;
        }
        var code = await InviteAsync("contract-redeem");
        var made = (await RedeemAsync("200000000000000071", code.ToLowerInvariant().Replace("-", ""), "Redeemer",
            200)).Json!.Value;
        Assert.True(made.GetProperty("changed").GetBoolean());
        var account = made.GetProperty("account");
        Assert.Equal(("Redeemer", true, "contract-redeem"), (account.GetProperty("name").GetString(),
            account.GetProperty("name_set").GetBoolean(), account.GetProperty("invite").GetString()));
        Assert.Equal("invite_used", (await RedeemAsync("200000000000000072", code, "Redeemer2", 409)).Json!.Value
            .GetProperty("error").GetString());
        var other = await InviteAsync("contract-redeem-2");
        Assert.Equal("taken", (await RedeemAsync("200000000000000072", other, "redeemer", 409)).Json!.Value
            .GetProperty("error").GetString());
        var client = await write.Client().RedeemAsync("200000000000000072", "Contract", other, "Redeemer2", "192.0.2.9",
            TestContext.Current.CancellationToken);
        Assert.Equal((HubOutcome.Ok, true, "Redeemer2"), (client.Outcome, client.Value!.Changed,
            client.Value.Account.Name));
    }

    /// <summary>The bearer, and a write's headers, are checked before anything else (HUB.md 40.2).</summary>
    [Fact]
    public async Task Auth_and_write_headers_are_checked()
    {
        var errors = Expect.Contract.Schemas.GetProperty("Error");
        async Task Check(HubFixture hub, int status, string word, string method, string path, string? secret = "",
            string? actor = "1001", string? reason = "contract%20test", string? body = null)
        {
            var reply = await hub.CallAsync(method, path, body, secret, actor, reason);
            Assert.Equal(status, reply.Status);
            Assert.Empty(Expect.Contract.Validate(reply.Json!.Value, errors));
            Assert.Equal(word, reply.Json!.Value.GetProperty("error").GetString());
        }
        await Check(read, 401, "unauthorized", "GET", "/i/v1/status", secret: null);
        await Check(read, 401, "unauthorized", "GET", "/i/v1/status", secret: new string('0', 64));
        await Check(read, 403, "writes_off", "POST", "/i/v1/accounts/1003/kick");
        await Check(read, 404, "not_found", "GET", "/i/v1/nope");
        await Check(write, 400, "actor_required", "POST", "/i/v1/accounts/1003/kick", actor: null);
        await Check(write, 400, "actor_required", "POST", "/i/v1/accounts/1003/kick", reason: null);
        await Check(write, 400, "bad_request", "POST", "/i/v1/accounts/1003/kick", actor: "admin");
        await Check(write, 400, "bad_request", "POST", "/i/v1/accounts/1003/kick", reason: "%FF");
    }

    /// <summary>Reads with an ETag answer 304 to it (HUB.md 40.3).</summary>
    [Fact]
    public async Task ETags_give_304()
    {
        foreach (var path in new[] { "/i/v1/records", "/i/v1/records/race-ara1", "/i/v1/races/" + HeatsRace,
                                     "/i/v1/accounts/1001/records", "/i/v1/ranked/race" })
        {
            var first = await read.CallAsync("GET", path);
            var tag = first.Headers.ETag?.ToString();
            Assert.False(string.IsNullOrEmpty(tag), path);
            var again = await read.CallAsync("GET", path, etag: tag);
            Assert.Equal(304, again.Status);
            Assert.Equal("", again.Text);
        }
    }

    /// <summary>A keyset list's pages, followed to the end, hold each account once.</summary>
    [Fact]
    public async Task Account_pages_cover_every_account_once()
    {
        var ids = new List<int>();
        string? next = null;
        do
        {
            var reply = await read.CallAsync("GET", "/i/v1/accounts?limit=7" + (next is null ? "" : "&after=" + next));
            var json = reply.Json!.Value;
            ids.AddRange(json.GetProperty("items").EnumerateArray().Select(a => a.GetProperty("id").GetInt32()));
            next = json.GetProperty("next").GetString();
        }
        while (next is not null);
        Assert.Equal(60, ids.Count);
        Assert.Equal(ids.Count, ids.Distinct().Count());
        Assert.DoesNotContain(1006, ids);
    }

    /// <summary>The site's client reads the status; a wrong secret or no socket is never a status.</summary>
    [Fact]
    public async Task Client_reads_the_status()
    {
        var cancel = TestContext.Current.CancellationToken;
        var ok = await read.Client().GetStatusAsync(cancel);
        Assert.Equal(HubOutcome.Ok, ok.Outcome);
        Assert.False(ok.Value!.InternalWrites);
        Assert.True(ok.Value.Records.On);
        Assert.Equal("alpha", ok.Value.Records.Epoch);
        Assert.False(ok.Value.Maintenance.On);
        var wrong = await read.Client(new string('0', 64)).GetStatusAsync(cancel);
        Assert.Equal((HubOutcome.Error, 401, "unauthorized"), (wrong.Outcome, wrong.Status, wrong.Error));
        var gone = new HubClient(new HttpClient(HubConnection.CreateHandler("/nonexistent/internal.sock",
                TimeSpan.FromSeconds(1))) { BaseAddress = HubConnection.BaseAddress },
            HubSecrets.Parse($"{HubSecrets.InternalSecretName}={read.Hub.Secret}"),
            Microsoft.Extensions.Logging.Abstractions.NullLogger<HubClient>.Instance);
        Assert.Equal(HubOutcome.Unreachable, (await gone.GetStatusAsync(cancel)).Outcome);
    }

    /// <summary>Round R4: the site's client reads a ranked rider's profile (their own and as others see it), a hidden
    /// one, and the ladder with its seasons; the fixture's ranked matches (HUB.md 40.7) give the states. Round UR
    /// (RANKED.md 19): Race and Freestyle; every fixture match of 2 or more humans is rated (no one locked).</summary>
    [Fact]
    public async Task Client_reads_profiles_and_ladders()
    {
        var cancel = TestContext.Current.CancellationToken;
        var client = read.Client();
        var own = (await client.GetProfileAsync(1008, 1008, null, cancel)).Value!;
        Assert.Equal(("Slope01", true, false), (own.Rider.Name, own.Rider.You, own.Rider.Hidden));
        Assert.Equal(("ranked", "Platinum III", 1187, 7, 4), (own.Ranked!.Race.State, own.Ranked.Race.Label,
            own.Ranked.Race.Rp, own.Ranked.Race.Matches, own.Ranked.Race.Wins));
        Assert.Equal(("placement", 2, 5), (own.Ranked.Freestyle.State, own.Ranked.Freestyle.Placement!.Played,
            own.Ranked.Freestyle.Placement.Of));
        Assert.Equal((3, 0), (own.Ranked.Season!.Riders.Race, own.Ranked.Season.Riders.Freestyle));
        Assert.NotNull(own.Level.Xp);
        Assert.NotNull(own.Private);
        Assert.Contains(own.Recent!, r => r is { Ranked: "race", RpChange: not null });
        Assert.Contains(own.Recent!, r => r is { Ranked: "freestyle", Placement: not null });
        var seen = (await client.GetProfileAsync(1008, 1001, null, cancel)).Value!;
        Assert.Equal((false, (long?)null, false), (seen.Rider.You, seen.Level.Xp, seen.Private is not null));
        var hidden = (await client.GetProfileAsync(1003, 1001, null, cancel)).Value!;
        Assert.True(hidden.Rider.Hidden);
        Assert.Equal((true, true, true), (hidden.Totals is null, hidden.Courses is null, hidden.Recent is null));
        var lobby = (await client.GetProfileAsync(1001, null, null, cancel)).Value!;     // lobbies' matches: rated
        Assert.Equal(("placement", "placement"), (lobby.Ranked!.Race.State, lobby.Ranked.Freestyle.State));
        var ladder = (await client.GetLadderAsync("race", null, 1, 25, 1009, true, cancel)).Value!;
        Assert.Equal((3, true), (ladder.Total, ladder.Few));
        Assert.Equal(["Slope01", "Slope02", "Slope03"], ladder.Rows.Select(r => r.Name));
        Assert.Equal("Slope02", Assert.Single(ladder.Around!, r => r.You).Name);
        Assert.Contains(ladder.Seasons!, s => s.Current && s.Id == ladder.Season.Id);
        var trick = (await client.GetLadderAsync("freestyle", null, 1, 25, null, false, cancel)).Value!;
        Assert.Equal(("freestyle", 0, true), (trick.Ladder, trick.Total, trick.Few));
    }

    /// <summary>Round RP4 (REPLAYS.md 7, 13): the site's client reads the fixture's replay codes where the site shows
    /// them (a race and its replay in any state, the board's rows, a rider's races, the profile's recent matches; none
    /// for others when the rider hides their stats) and moderates one through the hub (removed, its code gone from
    /// the race; restored, back).</summary>
    [Fact]
    public async Task Client_reads_and_moderates_replays()
    {
        var cancel = TestContext.Current.CancellationToken;
        var client = read.Client();
        var code = new System.Text.RegularExpressions.Regex("^[A-HJKMNP-Z2-9]{8}$");

        var saved = (await client.GetReplayAsync("4cn7-sptu", cancel)).Value!.Replay;
        Assert.Equal((SavedReplay, "ready", 1, true), (saved.Code, saved.State, saved.Saves, saved.Kept));
        var snow = (await client.GetRaceAsync(saved.RunKey, cancel)).Value!.Race;
        Assert.Equal((SavedReplay, "ready"), (snow.Replay, snow.ReplayInfo!.State));
        var removed = (await client.GetRaceAsync(HeatsRace, cancel)).Value!.Race;
        Assert.Null(removed.Replay);
        Assert.Equal(("removed", RemovedReplay, "ops"), (removed.ReplayInfo!.State, removed.ReplayInfo.Code,
            removed.ReplayInfo.Removed!.By));

        var board = (await client.GetBoardAsync("race-ara1", cancel: cancel)).Value!;
        Assert.NotEmpty(board.Rows);
        Assert.All(board.Rows, r => Assert.Matches(code, r.Replay!));
        var races = (await client.GetRacesAsync(1001, null, null, false, null, 100, cancel)).Value!.Items;
        Assert.Contains(races, r => r.Replay == SavedReplay);
        Assert.Contains(races, r => r.RunKey == HeatsRace && r.Replay is null);
        var bests = (await client.GetBestsAsync(1001, null, cancel)).Value!.Bests;
        Assert.Contains(bests, b => b.Replay is not null && code.IsMatch(b.Replay));
        var recent = (await client.GetProfileAsync(1001, 1001, null, cancel)).Value!.Recent!;
        Assert.Contains(recent, r => r.Replay is not null && code.IsMatch(r.Replay));
        Assert.Null((await client.GetProfileAsync(1003, 1001, null, cancel)).Value!.Recent);    // hidden: none

        var writer = write.Client();
        var victim = (await writer.GetRaceAsync(DeletedRace, cancel)).Value!.Race.Replay!;
        Assert.Matches(code, victim);
        var off = (await writer.ModerateReplayAsync(victim, true, new HubWrite(1002, "contract: remove"), cancel))
            .Value!;
        Assert.Equal((true, "removed", "1002", "contract: remove"),
            (off.Changed, off.Replay.State, off.Replay.Removed!.By, off.Replay.Removed.Reason));
        Assert.Null((await writer.GetRaceAsync(DeletedRace, cancel)).Value!.Race.Replay);
        var log = (await writer.GetModLogAsync(null, 5, cancel)).Value!.Items;
        Assert.Contains(log, e => e.Replay == victim && e.Action == "remove");
        var back = (await writer.ModerateReplayAsync(victim, false, new HubWrite(1002, "contract: restore"), cancel))
            .Value!;
        Assert.Equal((true, "ready"), (back.Changed, back.Replay.State));
        Assert.Equal(victim, (await writer.GetRaceAsync(DeletedRace, cancel)).Value!.Race.Replay);
        Assert.Equal(404, (await writer.ModerateReplayAsync("ABCDEFGH", true, new HubWrite(1002, "x"), cancel)).Status);
    }

    /// <summary>Round R4 (SOCIAL.md 7.6): the export's <c>social</c>: the six parts and the prefs with their
    /// defaults, names and times only. The fixture has no friends, so a block in the hub's shape checks the entries'
    /// schemas, and an account id in one fails.</summary>
    [Fact]
    public async Task Export_social_is_checked()
    {
        var social = (await read.CallAsync("GET", "/i/v1/accounts/1001/export")).Json!.Value
            .GetProperty("export").GetProperty("social");
        Assert.Equal(["friends", "requests_in", "requests_out", "blocks", "declines", "prefs"],
            social.EnumerateObject().Select(p => p.Name));
        Assert.Equal("anyone", social.GetProperty("prefs").GetProperty("requests").GetString());
        var schema = Expect.Contract.Schemas.GetProperty("ExportSocial");
        const string at = "2026-12-02T12:00:00Z";
        using var sample = JsonDocument.Parse($$$"""
            {"friends": [{"name": "Kestrel", "since": "{{{at}}}"}], "requests_in": [{"name": "Nimbus", "at": "{{{at}}}"}],
             "requests_out": [{"name": "Deleted rider", "at": "{{{at}}}"}], "blocks": [{"name": "Glacier", "at": "{{{at}}}"}],
             "declines": [{"name": "Zephyr", "until": "{{{at}}}"}],
             "prefs": {"requests": "friends_of_friends", "appear_offline": true, "party_open": false}}
            """);
        Assert.Empty(Expect.Contract.Validate(sample.RootElement, schema));
        using var leak = JsonDocument.Parse($$$"""
            {"friends": [{"name": "Kestrel", "since": "{{{at}}}", "id": 1002}], "requests_in": [], "requests_out": [],
             "blocks": [], "declines": [], "prefs": {"requests": "everyone", "appear_offline": false, "party_open": true}}
            """);
        Assert.Equal(2, Expect.Contract.Validate(leak.RootElement, schema).Count);
    }

    /// <summary>The client's ETag path: a matching tag gives NotModified, with no body read.</summary>
    [Fact]
    public async Task Client_handles_not_modified()
    {
        var cancel = TestContext.Current.CancellationToken;
        var client = read.Client();
        var info = JsonSerializerOptionsFor.Element;
        var first = await client.GetAsync("i/v1/records", info, null, cancel);
        Assert.Equal(HubOutcome.Ok, first.Outcome);
        var again = await client.GetAsync("i/v1/records", info, first.ETag, cancel);
        Assert.Equal(HubOutcome.NotModified, again.Outcome);
    }

    private static bool PathMatches(string template, string path)
    {
        var t = template.Split('/');
        var p = path.Split('/');
        return t.Length == p.Length && t.Zip(p).All(x =>
        {
            var open = x.First.IndexOf('{', StringComparison.Ordinal);
            return open < 0 ? x.First == x.Second : x.Second.StartsWith(x.First[..open], StringComparison.Ordinal);
        });
    }
}

/// <summary>Round WB1: reads a reply as a plain JSON element (for the client's generic path).</summary>
internal static class JsonSerializerOptionsFor
{
    internal static readonly System.Text.Json.Serialization.Metadata.JsonTypeInfo<JsonElement> Element =
        (System.Text.Json.Serialization.Metadata.JsonTypeInfo<JsonElement>)
        JsonSerializerOptions.Default.GetTypeInfo(typeof(JsonElement));
}
