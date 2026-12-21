using System.Globalization;
using System.Net;
using System.Net.Http.Headers;
using System.Text.Json;
using System.Text.Json.Serialization.Metadata;
using Microsoft.Extensions.Logging;

namespace Ssx3Web.Hub;

/// <summary>
/// Round WB1 (WEB.md 3.5 H2): the hub's internal API. Every call carries the bearer secret; none throws for a hub
/// that is down or answers badly: the result says so (<see cref="HubResult{T}"/>), and the site shows it honestly.
/// Reads only in WB1. Round WB2 (HUB.md 40.2): the account calls web sign-in and /account need, and writes: each
/// names its actor (a hub account id: the signed-in owner, later an admin) and its reason, percent-encoded. Round WB3:
/// the admin panel's reads and writes; every write can carry a request id, which both audit logs record.
/// </summary>
public sealed partial class HubClient
{
    /// <summary>The largest reply read (an export with its crash texts is the biggest).</summary>
    public const int MaxReplyBytes = 8 * 1024 * 1024;

    private readonly HttpClient? http;
    private readonly string? secret;
    private readonly string? off;
    private readonly ILogger<HubClient> log;
    private readonly IHubFaultSink? faults;

    /// <summary>A client over <paramref name="http"/> (based at the hub), with the bearer secret; round WB7c:
    /// <paramref name="faults"/> hears of each call the hub didn't answer.</summary>
    public HubClient(HttpClient? http, HubSecrets secrets, ILogger<HubClient> log, IHubFaultSink? faults = null)
    {
        this.log = log;
        this.faults = faults;
        this.http = http;
        secret = secrets.InternalSecret;
        off = http is null ? "no hub socket is configured" : secrets.Problem;
    }

    /// <summary>The hub's state (GET /i/v1/status).</summary>
    public Task<HubResult<HubStatus>> GetStatusAsync(CancellationToken cancel = default) =>
        GetAsync("i/v1/status", HubJson.Default.HubStatus, null, cancel);

    /// <summary>Web sign-in's lookup (GET /i/v1/accounts/by-discord/{id}): ok, banned or none.</summary>
    public Task<HubResult<HubByDiscord>> GetByDiscordAsync(string discordId, CancellationToken cancel = default) =>
        GetAsync("i/v1/accounts/by-discord/" + Uri.EscapeDataString(discordId), HubJson.Default.HubByDiscord, null,
            cancel);

    /// <summary>A query string of the pairs whose value isn't null or empty ("" when none), each value escaped.</summary>
    private static string Query(params (string Name, string? Value)[] pairs)
    {
        var parts = pairs.Where(p => !string.IsNullOrEmpty(p.Value))
            .Select(p => p.Name + "=" + Uri.EscapeDataString(p.Value!)).ToList();
        return parts.Count == 0 ? "" : "?" + string.Join('&', parts);
    }

    /// <summary>Every board (GET /i/v1/records), in the hub's track order, and the epochs.</summary>
    public Task<HubResult<HubBoards>> GetBoardsAsync(string? epoch = null, CancellationToken cancel = default) =>
        GetAsync("i/v1/records" + Query(("epoch", epoch)), HubJson.Default.HubBoards, null, cancel);

    /// <summary>Round WLB: every board as <see cref="GetBoardsAsync"/>, each with its first <paramref name="top"/> rows
    /// (1-3: <see cref="HubBoard.Top"/>). A hub before WLB ignores the question and sends no rows (Top null).</summary>
    public Task<HubResult<HubBoards>> GetBoardsWithTopAsync(string? epoch, int top,
        CancellationToken cancel = default) =>
        GetAsync("i/v1/records" + Query(("epoch", epoch),
                ("top", Math.Clamp(top, 1, 3).ToString(CultureInfo.InvariantCulture))),
            HubJson.Default.HubBoards, null, cancel);

    /// <summary>One board's page (GET /i/v1/records/{board}): <paramref name="page"/> of <paramref name="limit"/>
    /// rows (1-50), <paramref name="viewer"/>'s rows marked, and the rows around <paramref name="around"/>'s.</summary>
    public Task<HubResult<HubBoardPage>> GetBoardAsync(string board, string? epoch = null, int page = 1, int limit = 25,
        long? viewer = null, long? around = null, CancellationToken cancel = default) =>
        GetAsync("i/v1/records/" + Uri.EscapeDataString(board) + Query(("epoch", epoch),
                ("page", Math.Max(page, 1).ToString(CultureInfo.InvariantCulture)),
                ("limit", Math.Clamp(limit, 1, 50).ToString(CultureInfo.InvariantCulture)),
                ("viewer", viewer?.ToString(CultureInfo.InvariantCulture)),
                ("around", around?.ToString(CultureInfo.InvariantCulture))),
            HubJson.Default.HubBoardPage, null, cancel);

    /// <summary>Round K8: the career progress boards, each with its first <paramref name="top"/> rows (1-3)
    /// (GET /i/v1/progress); 404 from a hub without online Conquer the Mountain.</summary>
    public Task<HubResult<HubProgress>> GetProgressAsync(int top = 3, CancellationToken cancel = default) =>
        GetAsync("i/v1/progress" + Query(("top", Math.Clamp(top, 1, 3).ToString(CultureInfo.InvariantCulture))),
            HubJson.Default.HubProgress, null, cancel);

    /// <summary>Round K8: one progress board's page (GET /i/v1/progress/{board}), as <see cref="GetBoardAsync"/>.
    /// </summary>
    public Task<HubResult<HubProgressPage>> GetProgressBoardAsync(string board, int page = 1, int limit = 25,
        long? viewer = null, long? around = null, CancellationToken cancel = default) =>
        GetAsync("i/v1/progress/" + Uri.EscapeDataString(board) + Query(
                ("page", Math.Max(page, 1).ToString(CultureInfo.InvariantCulture)),
                ("limit", Math.Clamp(limit, 1, 50).ToString(CultureInfo.InvariantCulture)),
                ("viewer", viewer?.ToString(CultureInfo.InvariantCulture)),
                ("around", around?.ToString(CultureInfo.InvariantCulture))),
            HubJson.Default.HubProgressPage, null, cancel);

    /// <summary>An account's best on each board it has a row on (GET /i/v1/accounts/{id}/records).</summary>
    public Task<HubResult<HubBests>> GetBestsAsync(long account, string? epoch = null, CancellationToken cancel = default) =>
        GetAsync("i/v1/accounts/" + account.ToString(CultureInfo.InvariantCulture) + "/records" + Query(("epoch", epoch)),
            HubJson.Default.HubBests, null, cancel);

    /// <summary>Round R4 (RANKED.md 6.2): an account's profile as <paramref name="viewer"/> sees it (none: a visitor;
    /// the rider themselves: with their own part) in <paramref name="season"/> (none: the open one)
    /// (GET /i/v1/accounts/{id}/profile).</summary>
    public Task<HubResult<HubProfile>> GetProfileAsync(long account, long? viewer, string? season = null,
        CancellationToken cancel = default) =>
        GetAsync("i/v1/accounts/" + account.ToString(CultureInfo.InvariantCulture) + "/profile"
                 + Query(("viewer", viewer?.ToString(CultureInfo.InvariantCulture)), ("season", season)),
            HubJson.Default.HubProfile, null, cancel);

    /// <summary>Round R4 (RANKED.md 6.2): a ladder (<c>race</c> or <c>freestyle</c>) in <paramref name="season"/>:
    /// <paramref name="page"/> of <paramref name="limit"/> rows (1-100), <paramref name="viewer"/>'s row marked, and
    /// with <paramref name="around"/> the rows around it (GET /i/v1/ranked/{ladder}).</summary>
    public Task<HubResult<HubLadder>> GetLadderAsync(string ladder, string? season, int page, int limit, long? viewer,
        bool around, CancellationToken cancel = default) =>
        GetAsync("i/v1/ranked/" + Uri.EscapeDataString(ladder) + Query(("season", season),
                ("page", Math.Max(page, 1).ToString(CultureInfo.InvariantCulture)),
                ("limit", Math.Clamp(limit, 1, 100).ToString(CultureInfo.InvariantCulture)),
                ("viewer", viewer?.ToString(CultureInfo.InvariantCulture)),
                ("around", around && viewer is not null ? "me" : null)),
            HubJson.Default.HubLadder, null, cancel);

    /// <summary>Round R4 (RANKED.md 6.5): the rider's "Hide my stats" choice, made as the rider
    /// (PUT /i/v1/accounts/{id}/profile-prefs).</summary>
    public Task<HubResult<HubProfilePrefsChanged>> SetHiddenAsync(long id, bool hidden, long actor, string reason,
        CancellationToken cancel = default) =>
        WriteAsync(HttpMethod.Put, FormattableString.Invariant($"i/v1/accounts/{id}/profile-prefs"),
            JsonSerializer.SerializeToUtf8Bytes(new HubHiddenBody(hidden), HubJson.Default.HubHiddenBody),
            new HubWrite(actor, reason), HubJson.Default.HubProfilePrefsChanged, cancel);

    /// <summary>Round WB5c: runs, removed ones too, newest first (GET /i/v1/runs): one account's, one board's, removed
    /// only (true) or none removed (false), in an epoch.</summary>
    public Task<HubResult<HubRunList>> GetRunsAsync(long? account, string? board, bool? removed, string? epoch,
        string? after, int limit, CancellationToken cancel = default) =>
        GetAsync("i/v1/runs" + Query(("account", account?.ToString(CultureInfo.InvariantCulture)), ("board", board),
                ("removed", removed is { } r ? (r ? "true" : "false") : null), ("epoch", epoch), ("after", after),
                ("limit", Math.Clamp(limit, 1, 100).ToString(CultureInfo.InvariantCulture))),
            HubJson.Default.HubRunList, null, cancel);

    /// <summary>Round WB5c: takes a run off the boards, or puts it back (POST /i/v1/runs/{id}/remove|restore).</summary>
    public Task<HubResult<HubRunChanged>> ModerateRunAsync(long runId, bool remove, HubWrite write,
        CancellationToken cancel = default) =>
        WriteAsync(HttpMethod.Post, FormattableString.Invariant($"i/v1/runs/{runId}/") + (remove ? "remove" : "restore"),
            null, write, HubJson.Default.HubRunChanged, cancel);

    /// <summary>Round WB5c: every run of an account off one board (or "all"), or back on
    /// (POST /i/v1/accounts/{id}/runs/remove|restore).</summary>
    public Task<HubResult<HubAccountRunsChanged>> ModerateAccountRunsAsync(long account, string board, bool remove,
        HubWrite write, CancellationToken cancel = default) =>
        WriteAsync(HttpMethod.Post, FormattableString.Invariant($"i/v1/accounts/{account}/runs/") + (remove ? "remove" : "restore"),
            JsonSerializer.SerializeToUtf8Bytes(new HubBoardBody(board), HubJson.Default.HubBoardBody), write,
            HubJson.Default.HubAccountRunsChanged, cancel);

    /// <summary>Round RP4: a replay as a moderator reads it, removed ones too (GET /i/v1/replays/{code}; the code in
    /// any case, dashes allowed).</summary>
    public Task<HubResult<HubReplayReply>> GetReplayAsync(string code, CancellationToken cancel = default) =>
        GetAsync("i/v1/replays/" + Uri.EscapeDataString(code), HubJson.Default.HubReplayReply, null, cancel);

    /// <summary>Round RP4: removes a replay (its code stops answering) or restores it
    /// (POST /i/v1/replays/{code}/remove|restore).</summary>
    public Task<HubResult<HubReplayChanged>> ModerateReplayAsync(string code, bool remove, HubWrite write,
        CancellationToken cancel = default) =>
        WriteAsync(HttpMethod.Post, "i/v1/replays/" + Uri.EscapeDataString(code) + (remove ? "/remove" : "/restore"),
            null, write, HubJson.Default.HubReplayChanged, cancel);

    /// <summary>Round WB5c: the moderation log, newest first (GET /i/v1/runs/log).</summary>
    public Task<HubResult<HubModLog>> GetModLogAsync(string? after, int limit, CancellationToken cancel = default) =>
        GetAsync("i/v1/runs/log" + Query(("after", after),
            ("limit", Math.Clamp(limit, 1, 100).ToString(CultureInfo.InvariantCulture))), HubJson.Default.HubModLog, null,
            cancel);

    /// <summary>A rider name's account (GET /i/v1/accounts/by-name/{name}): /riders/{name}'s lookup.</summary>
    public Task<HubResult<HubByName>> GetByNameAsync(string name, CancellationToken cancel = default) =>
        GetAsync("i/v1/accounts/by-name/" + Uri.EscapeDataString(name), HubJson.Default.HubByName, null, cancel);

    /// <summary>One account with its devices (GET /i/v1/accounts/{id}).</summary>
    public Task<HubResult<HubAccountReply>> GetAccountAsync(long id, CancellationToken cancel = default) =>
        GetAsync(FormattableString.Invariant($"i/v1/accounts/{id}"), HubJson.Default.HubAccountReply, null, cancel);

    /// <summary>The rider-name check (GET /i/v1/names/{name}), as the hub's own rules see it.</summary>
    public Task<HubResult<HubNameVerdict>> CheckNameAsync(string name, CancellationToken cancel = default) =>
        GetAsync("i/v1/names/" + Uri.EscapeDataString(name), HubJson.Default.HubNameVerdict, null, cancel);

    /// <summary>Everything the hub holds about an account (GET /i/v1/accounts/{id}/export), as it came.</summary>
    public Task<HubResult<JsonElement>> GetExportAsync(long id, CancellationToken cancel = default) =>
        GetAsync(FormattableString.Invariant($"i/v1/accounts/{id}/export"), HubJson.Default.JsonElement, null,
            cancel);

    /// <summary>Renames an account with the hub's rules (PUT /i/v1/accounts/{id}/name).</summary>
    public Task<HubResult<HubAccountChanged>> RenameAsync(long id, string name, long actor, string reason,
        CancellationToken cancel = default)
    {
        var body = JsonSerializer.SerializeToUtf8Bytes(new HubRenameBody(name), HubJson.Default.HubRenameBody);
        return WriteAsync(HttpMethod.Put, FormattableString.Invariant($"i/v1/accounts/{id}/name"), body,
            new HubWrite(actor, reason), HubJson.Default.HubAccountChanged, cancel);
    }

    /// <summary>
    /// Round WR (WEB.md 6.14; HUB.md 34.1): a new tester's account, made by the hub with the game's own rules
    /// (POST /i/v1/accounts/redeem): the Discord id with no account, the invite as typed, the rider name, and the
    /// caller's address (the hub's per-address invite limit). <c>changed</c> false: the Discord id already had an
    /// account (that one, untouched). The actor is 0: no account acts yet.
    /// </summary>
    public Task<HubResult<HubAccountChanged>> RedeemAsync(string discordId, string discordUsername, string invite,
        string name, string? address, CancellationToken cancel = default) =>
        WriteAsync(HttpMethod.Post, "i/v1/accounts/redeem",
            JsonSerializer.SerializeToUtf8Bytes(new HubRedeemBody(discordId, discordUsername, invite, name, address),
                HubJson.Default.HubRedeemBody),
            new HubWrite(0, "redeem an invite on the website"), HubJson.Default.HubAccountChanged, cancel);

    /// <summary>Signs one of an account's devices out (DELETE /i/v1/accounts/{id}/families/{family}).</summary>
    public Task<HubResult<HubAccountChanged>> SignOutDeviceAsync(long id, string family, long actor, string reason,
        CancellationToken cancel = default) =>
        WriteAsync(HttpMethod.Delete,
            FormattableString.Invariant($"i/v1/accounts/{id}/families/") + Uri.EscapeDataString(family), null,
            new HubWrite(actor, reason), HubJson.Default.HubAccountChanged, cancel);

    /// <summary>An admin's rename (PUT /i/v1/accounts/{id}/name with <c>force</c>): the hub's name rules, no cooldown.
    /// </summary>
    public Task<HubResult<HubAccountChanged>> ForceRenameAsync(long id, string name, HubWrite write,
        CancellationToken cancel = default) =>
        WriteAsync(HttpMethod.Put, FormattableString.Invariant($"i/v1/accounts/{id}/name"),
            JsonSerializer.SerializeToUtf8Bytes(new HubRenameBody(name, true), HubJson.Default.HubRenameBody),
            write, HubJson.Default.HubAccountChanged, cancel);

    /// <summary>One of an account's devices signed out by an admin (DELETE /i/v1/accounts/{id}/families/{family}).
    /// </summary>
    public Task<HubResult<HubAccountChanged>> SignOutDeviceAsync(long id, string family, HubWrite write,
        CancellationToken cancel = default) =>
        WriteAsync(HttpMethod.Delete,
            FormattableString.Invariant($"i/v1/accounts/{id}/families/") + Uri.EscapeDataString(family), null,
            write, HubJson.Default.HubAccountChanged, cancel);

    /// <summary>An account verb (POST /i/v1/accounts/{id}/kick, revoke, ban, unban): <paramref name="verb"/> is one
    /// of those four. A ban keeps the reason's first 80 characters as the ban's.</summary>
    public Task<HubResult<HubAccountChanged>> AccountVerbAsync(long id, string verb, HubWrite write,
        CancellationToken cancel = default) =>
        verb is "kick" or "revoke" or "ban" or "unban"
            ? WriteAsync(HttpMethod.Post, FormattableString.Invariant($"i/v1/accounts/{id}/{verb}"), null, write,
                HubJson.Default.HubAccountChanged, cancel)
            : throw new ArgumentOutOfRangeException(nameof(verb), verb, "kick, revoke, ban or unban");

    /// <summary>Deletes an account (POST /i/v1/accounts/{id}/delete); its runs stay as Deleted rider.</summary>
    public Task<HubResult<HubAccountDeleted>> DeleteAccountAsync(long id, HubWrite write,
        CancellationToken cancel = default) =>
        WriteAsync(HttpMethod.Post, FormattableString.Invariant($"i/v1/accounts/{id}/delete"), null, write,
            HubJson.Default.HubAccountDeleted, cancel);

    /// <summary>Bans or unbans a Discord id (POST /i/v1/accounts/discord:{id}/ban, unban). The reply is the hub's as
    /// it came: [DiscordBan] for an id with no account, the account's [AccountChanged] when one has it.</summary>
    public Task<HubResult<JsonElement>> DiscordBanAsync(string discordId, bool ban, HubWrite write,
        CancellationToken cancel = default) =>
        discordId.Length is > 0 and <= 25 && discordId.All(char.IsAsciiDigit)
            ? WriteAsync(HttpMethod.Post, "i/v1/accounts/discord:" + discordId + (ban ? "/ban" : "/unban"), null,
                write, HubJson.Default.JsonElement, cancel)
            : throw new ArgumentException("A Discord id is 1-25 digits.", nameof(discordId));

    /// <summary>The invites (GET /i/v1/invites): notes and who used them, never codes.</summary>
    public Task<HubResult<HubInviteList>> GetInvitesAsync(CancellationToken cancel = default) =>
        GetAsync("i/v1/invites", HubJson.Default.HubInviteList, null, cancel);

    /// <summary>Makes an invite (POST /i/v1/invites): its code comes back here, once.</summary>
    public Task<HubResult<HubInviteMade>> MakeInviteAsync(string note, HubWrite write,
        CancellationToken cancel = default) =>
        WriteAsync(HttpMethod.Post, "i/v1/invites",
            JsonSerializer.SerializeToUtf8Bytes(new HubInviteBody(note), HubJson.Default.HubInviteBody), write,
            HubJson.Default.HubInviteMade, cancel);

    /// <summary>Withdraws the unused invites with <paramref name="note"/> (DELETE /i/v1/invites/{note}).</summary>
    public Task<HubResult<HubInvitesWithdrawn>> WithdrawInvitesAsync(string note, HubWrite write,
        CancellationToken cancel = default) =>
        WriteAsync(HttpMethod.Delete, "i/v1/invites/" + Uri.EscapeDataString(note), null, write,
            HubJson.Default.HubInvitesWithdrawn, cancel);

    /// <summary>The account list (GET /i/v1/accounts): <paramref name="query"/> matches a rider or Discord name
    /// (any case) or an exact account or Discord id; <paramref name="after"/> is the previous page's next.</summary>
    public Task<HubResult<HubAccountList>> ListAccountsAsync(string? query, string? after, int limit,
        CancellationToken cancel = default)
    {
        var path = FormattableString.Invariant($"i/v1/accounts?limit={Math.Clamp(limit, 1, 100)}");
        if (!string.IsNullOrEmpty(query))
        {
            path += "&query=" + Uri.EscapeDataString(query);
        }
        if (!string.IsNullOrEmpty(after))
        {
            path += "&after=" + Uri.EscapeDataString(after);
        }
        return GetAsync(path, HubJson.Default.HubAccountList, null, cancel);
    }

    /// <summary>Recorded races (GET /i/v1/races), newest first: filtered by <paramref name="account"/>,
    /// <paramref name="track"/> (a location code), <paramref name="eventKind"/>, <paramref name="board"/> (a board
    /// id; round TO's hub, so only for Track Packs' boards until the box's hub has it); <paramref name="all"/> takes
    /// every outcome but under way (else finished and ended only).</summary>
    public Task<HubResult<HubRaceList>> GetRacesAsync(long? account, string? track, string? eventKind, bool all,
        string? after, int limit, CancellationToken cancel = default, string? board = null)
    {
        var path = FormattableString.Invariant($"i/v1/races?limit={Math.Clamp(limit, 1, 100)}");
        if (account is { } id)
        {
            path += FormattableString.Invariant($"&account={id}");
        }
        if (!string.IsNullOrEmpty(track))
        {
            path += "&track=" + Uri.EscapeDataString(track);
        }
        if (!string.IsNullOrEmpty(eventKind))
        {
            path += "&event=" + Uri.EscapeDataString(eventKind);
        }
        if (!string.IsNullOrEmpty(board))
        {
            path += "&board=" + Uri.EscapeDataString(board);
        }
        if (all)
        {
            path += "&outcome=all";
        }
        if (!string.IsNullOrEmpty(after))
        {
            path += "&after=" + Uri.EscapeDataString(after);
        }
        return GetAsync(path, HubJson.Default.HubRaceList, null, cancel);
    }

    /// <summary>One race's result (GET /i/v1/races/{run_key}).</summary>
    public Task<HubResult<HubRaceReply>> GetRaceAsync(string runKey, CancellationToken cancel = default) =>
        GetAsync("i/v1/races/" + Uri.EscapeDataString(runKey), HubJson.Default.HubRaceReply, null, cancel);

    /// <summary>Ends a race under way, as its host's End match (POST /i/v1/races/{id}/end).</summary>
    public Task<HubResult<HubRaceEnded>> EndRaceAsync(long id, HubWrite write, CancellationToken cancel = default) =>
        WriteAsync(HttpMethod.Post, FormattableString.Invariant($"i/v1/races/{id}/end"), null, write,
            HubJson.Default.HubRaceEnded, cancel);

    /// <summary>Ends every race under way (POST /i/v1/races/all/end).</summary>
    public Task<HubResult<HubRacesEnded>> EndAllRacesAsync(HubWrite write, CancellationToken cancel = default) =>
        WriteAsync(HttpMethod.Post, "i/v1/races/all/end", null, write, HubJson.Default.HubRacesEnded, cancel);

    /// <summary>Crash reports of the last 30 days (GET /i/v1/crashes), newest first.</summary>
    public Task<HubResult<HubCrashList>> GetCrashesAsync(string? after, int limit, CancellationToken cancel = default)
    {
        var path = FormattableString.Invariant($"i/v1/crashes?limit={Math.Clamp(limit, 1, 100)}");
        if (!string.IsNullOrEmpty(after))
        {
            path += "&after=" + Uri.EscapeDataString(after);
        }
        return GetAsync(path, HubJson.Default.HubCrashList, null, cancel);
    }

    /// <summary>One crash report with its text (GET /i/v1/crashes/{id}).</summary>
    public Task<HubResult<HubCrashReply>> GetCrashAsync(string id, CancellationToken cancel = default) =>
        GetAsync("i/v1/crashes/" + Uri.EscapeDataString(id), HubJson.Default.HubCrashReply, null, cancel);

    /// <summary>The races under way (GET /i/v1/races/live).</summary>
    public Task<HubResult<HubLiveRaceList>> GetLiveRacesAsync(CancellationToken cancel = default) =>
        GetAsync("i/v1/races/live", HubJson.Default.HubLiveRaceList, null, cancel);

    /// <summary>Maintenance on, with the message players see (PUT /i/v1/maintenance): the kill switch's level 1.
    /// </summary>
    public Task<HubResult<HubMaintenanceChanged>> SetMaintenanceAsync(string message, HubWrite write,
        CancellationToken cancel = default) =>
        WriteAsync(HttpMethod.Put, "i/v1/maintenance",
            JsonSerializer.SerializeToUtf8Bytes(new HubMaintenanceBody(message), HubJson.Default.HubMaintenanceBody),
            write, HubJson.Default.HubMaintenanceChanged, cancel);

    /// <summary>Maintenance off (DELETE /i/v1/maintenance).</summary>
    public Task<HubResult<HubMaintenanceChanged>> ClearMaintenanceAsync(HubWrite write,
        CancellationToken cancel = default) =>
        WriteAsync(HttpMethod.Delete, "i/v1/maintenance", null, write, HubJson.Default.HubMaintenanceChanged, cancel);

    /// <summary>
    /// One write: <paramref name="method"/> on <paramref name="path"/> with an optional JSON body, with
    /// <paramref name="write"/>'s actor, reason (sent percent-encoded) and request id.
    /// </summary>
    public Task<HubResult<T>> WriteAsync<T>(HttpMethod method, string path, byte[]? body, HubWrite write,
        JsonTypeInfo<T> type, CancellationToken cancel)
    {
        var request = new HttpRequestMessage(method, path);
        request.Headers.TryAddWithoutValidation("X-Actor", write.Actor.ToString(CultureInfo.InvariantCulture));
        request.Headers.TryAddWithoutValidation("X-Reason", Uri.EscapeDataString(write.Reason));
        if (write.RequestId is { Length: > 0 } rid)
        {
            request.Headers.TryAddWithoutValidation("X-Request-Id", rid);
        }
        if (body is not null)
        {
            request.Content = new ByteArrayContent(body);
            request.Content.Headers.ContentType = new MediaTypeHeaderValue("application/json");
        }
        return SendAsync(request, path, type, null, cancel);
    }

    /// <summary>
    /// One read: <paramref name="path"/> relative to the hub (no leading slash), its reply read as
    /// <paramref name="type"/>. With <paramref name="etag"/>, a 304 comes back as <see cref="HubOutcome.NotModified"/>.
    /// </summary>
    public Task<HubResult<T>> GetAsync<T>(string path, JsonTypeInfo<T> type, string? etag, CancellationToken cancel)
    {
        var request = new HttpRequestMessage(HttpMethod.Get, path);
        if (etag is not null)
        {
            request.Headers.TryAddWithoutValidation("If-None-Match", etag);
        }
        return SendAsync(request, path, type, etag, cancel);
    }

    private async Task<HubResult<T>> SendAsync<T>(HttpRequestMessage request, string path, JsonTypeInfo<T> type,
        string? etag, CancellationToken cancel)
    {
        var result = await TrySendAsync(request, path, type, etag, cancel);
        if (result.Outcome == HubOutcome.Unreachable
            || (result.Outcome == HubOutcome.Error && result.Status is not (>= 400 and < 500 and not 429)))
        {
            faults?.Faulted();
        }
        return result;
    }

    private async Task<HubResult<T>> TrySendAsync<T>(HttpRequestMessage request, string path, JsonTypeInfo<T> type,
        string? etag, CancellationToken cancel)
    {
        using var owned = request;
        if (off is not null || http is null)
        {
            return HubResult<T>.Unreachable(off ?? "no hub");
        }
        request.Headers.Authorization = new AuthenticationHeaderValue("Bearer", secret);
        var status = 0;
        try
        {
            using var response = await http.SendAsync(request, HttpCompletionOption.ResponseHeadersRead, cancel);
            status = (int)response.StatusCode;
            var tag = response.Headers.ETag?.ToString();
            if (response.StatusCode == HttpStatusCode.NotModified && etag is not null)
            {
                return HubResult<T>.NotModified(tag ?? etag);
            }
            var body = await ReadCappedAsync(response.Content, cancel);
            var json = response.Content.Headers.ContentType?.MediaType == "application/json";
            if (response.StatusCode == HttpStatusCode.OK && json)
            {
                var value = JsonSerializer.Deserialize(body, type);
                return value is null
                    ? Fail<T>(200, "bad_reply", "The hub's reply was empty.", path)
                    : HubResult<T>.Ok(value, tag);
            }
            var error = json ? JsonSerializer.Deserialize(body, HubJson.Default.HubError) : null;
            return Fail<T>((int)response.StatusCode, error?.Error ?? "bad_reply",
                error?.Message ?? "The hub's reply was not JSON.", path);
        }
        catch (JsonException e)
        {
            // Where in the reply, never its values: the WB2 sign-in's null created_at took a probe on the box to find.
            LogUnreadable(path, e.Path ?? "$");
            return Fail<T>(status, "bad_reply", "The hub's reply could not be read.", path);
        }
        catch (InvalidDataException)
        {
            return Fail<T>(status, "bad_reply", "The hub's reply could not be read.", path);
        }
        catch (Exception e) when (e is HttpRequestException or IOException
                                      || (e is OperationCanceledException && !cancel.IsCancellationRequested))
        {
            LogUnreachable(path, e.GetType().Name, e.Message);
            return HubResult<T>.Unreachable(e is OperationCanceledException ? "the hub did not answer in time"
                : "the hub could not be reached");
        }
    }

    private HubResult<T> Fail<T>(int status, string error, string message, string path)
    {
        LogError(path, status, error);
        return HubResult<T>.Fail(status, error, message);
    }

    private static async Task<byte[]> ReadCappedAsync(HttpContent content, CancellationToken cancel)
    {
        if (content.Headers.ContentLength > MaxReplyBytes)
        {
            throw new InvalidDataException("The hub's reply is too large.");
        }
        await using var stream = await content.ReadAsStreamAsync(cancel);
        using var buffer = new MemoryStream();
        var chunk = new byte[16 * 1024];
        int n;
        while ((n = await stream.ReadAsync(chunk, cancel)) > 0)
        {
            if (buffer.Length + n > MaxReplyBytes)
            {
                throw new InvalidDataException("The hub's reply is too large.");
            }
            buffer.Write(chunk, 0, n);
        }
        return buffer.ToArray();
    }

    [LoggerMessage(Level = LogLevel.Warning, Message = "hub: {Path}: no answer ({Kind}: {Why})")]
    private partial void LogUnreachable(string path, string kind, string why);

    [LoggerMessage(Level = LogLevel.Warning, Message = "hub: {Path}: unreadable at {Where}")]
    private partial void LogUnreadable(string path, string where);

    [LoggerMessage(Level = LogLevel.Warning, Message = "hub: {Path}: {Status} {Error}")]
    private partial void LogError(string path, int status, string error);
}
