namespace Ssx3Web.Hub;

// Round WB1: the replies the site reads, as web/contracts/internal-api.json describes them (its schema names in
// brackets). Property names map to the hub's snake_case through HubJson; fields a record leaves out are ignored.

/// <summary>An error reply [Error].</summary>
public sealed record HubError(string Error, string Message);

/// <summary>The game's /v1/status payload [PublicStatus].</summary>
public sealed record HubPublicStatus(string Message, string Region, bool Maintenance, string MinBuild);

/// <summary>A client build the hub accepts [Build].</summary>
public sealed record HubBuild(string Id, string Label);

/// <summary>Maintenance, the kill switch's level 1 [Maintenance].</summary>
public sealed record HubMaintenance(bool On, string Message);

/// <summary>The records' state [Status.records].</summary>
public sealed record HubRecordsState(bool On, string? Epoch);

/// <summary>GET /i/v1/status [Status]: what the site's status block and the admin dashboard show. Round ACWEB:
/// <see cref="Achievements"/>, the version of the achievements' list the hub gives (none from an older hub: the site's
/// menu then doesn't name them).</summary>
public sealed record HubStatus(
    HubPublicStatus Status,
    bool InternalWrites,
    bool Alpha,
    IReadOnlyList<HubBuild> Builds,
    bool BuildsAny,
    HubMaintenance Maintenance,
    int MaxRaces,
    int RacesLive,
    int Accounts,
    int SignedIn,
    int Lobbies,
    int Searching,
    int InvitesUnused,
    HubRecordsState Records,
    DateTimeOffset StartedAt,
    long UptimeS,
    int? Achievements = null);

// Round WB2 (WEB.md 3.6, 4 "/account"): web sign-in and the account page.

/// <summary>GET /i/v1/accounts/by-discord/{id} [ByDiscord]: <c>ok</c>, <c>banned</c> or <c>none</c>.</summary>
public sealed record HubByDiscord(string Status, long? Id);

/// <summary>A device's sign-in [Family]. Never a token or a hash. <see cref="CreatedAt"/> is null for a sign-in the
/// hub saved before round LB2, which didn't keep its start (the alpha's earliest testers have some).</summary>
public sealed record HubFamily(
    string Id,
    string Device,
    DateTimeOffset? CreatedAt,
    DateTimeOffset LastUsedAt,
    DateTimeOffset ExpiresAt);

/// <summary>One account with its devices [AccountDetail]: the fields the site shows (the rest, round WB3b, for the
/// admin panel's account page).</summary>
public sealed record HubAccount(
    long Id,
    string Name,
    bool NameSet,
    DateTimeOffset CreatedAt,
    bool Banned,
    DateTimeOffset? NameCooldownUntil,
    IReadOnlyList<HubFamily> Families,
    string Provider = "",
    string Invite = "",
    string BanReason = "",
    string? Lobby = null,
    bool Racing = false,
    bool SignedIn = false,
    string Build = "",
    string BuildLabel = "",
    DateTimeOffset? NameChangedAt = null,
    IReadOnlyList<HubRiderPick>? Riders = null);

/// <summary>Round WB5b (the game session's round RD): one of an account's Riders list [RiderPick], in rank order, the
/// first pick first; an older hub sends no list.</summary>
public sealed record HubRiderPick(int Character, string Name);

/// <summary>GET /i/v1/accounts/{id} [AccountReply].</summary>
public sealed record HubAccountReply(HubAccount Account);

/// <summary>A write's reply on an account [AccountChanged].</summary>
public sealed record HubAccountChanged(HubAccount Account, bool Changed);

/// <summary>
/// GET /i/v1/names/{name} [NameVerdict]: <c>free</c>, <c>taken</c> (with suggestions), <c>reserved</c>,
/// <c>invalid</c>, <c>cooldown</c> (with until) or <c>not_allowed</c>; the message is for people.
/// </summary>
public sealed record HubNameVerdict(
    string Name,
    string Status,
    string Message,
    IReadOnlyList<string>? Suggestions,
    DateTimeOffset? Until);

/// <summary>PUT /i/v1/accounts/{id}/name's body [RenameBody]. <c>force</c> (WB3b: an admin's rename, no cooldown) is
/// sent only when set: a player's rename sends the name alone.</summary>
public sealed record HubRenameBody(
    string Name,
    [property: System.Text.Json.Serialization.JsonIgnore(
        Condition = System.Text.Json.Serialization.JsonIgnoreCondition.WhenWritingNull)] bool? Force = null);

/// <summary>Round WR (WEB.md 6.14): POST /i/v1/accounts/redeem's body [RedeemBody]: a Discord id with no account
/// yet, its username (kept for the admin, as the game's sign-in keeps it), the invite as typed, the rider name, and
/// the caller's address for the hub's per-address invite limit (never stored).</summary>
public sealed record HubRedeemBody(
    string DiscordId,
    string DiscordUsername,
    string Invite,
    string Name,
    [property: System.Text.Json.Serialization.JsonIgnore(
        Condition = System.Text.Json.Serialization.JsonIgnoreCondition.WhenWritingNull)] string? Addr = null);

// Round WB3 (WEB.md 3.7, 4 "/admin"): the admin panel's reads and writes.

/// <summary>An account in the admin list [AccountListed]. The Discord id and name are shown only to staff with the
/// accounts.discord permission.</summary>
public sealed record HubAccountListed(
    long Id,
    string Name,
    bool NameSet,
    string Provider,
    DateTimeOffset CreatedAt,
    string Invite,
    bool Banned,
    string BanReason,
    string? Lobby,
    bool Racing,
    bool SignedIn,
    string Build,
    string BuildLabel,
    string DiscordId,
    string DiscordName);

/// <summary>GET /i/v1/accounts [AccountList]: a page, with the next page's cursor (null: the last).</summary>
public sealed record HubAccountList(IReadOnlyList<HubAccountListed> Items, string? Next);

/// <summary>A live race's track [LiveTrack]. <see cref="Game"/> (round TO: "ssx3", "tricky", "ssx"): an older hub
/// sends none, and has only SSX 3's courses online.</summary>
public sealed record HubLiveTrack(int Pack, int Location, string Title, string Code, string? Game = null);

/// <summary>A human in a live race [LiveRider].</summary>
public sealed record HubLiveRider(int Slot, long Id, string Name);

/// <summary>A race under way [LiveRace].</summary>
public sealed record HubLiveRace(
    long Id,
    string RunKey,
    string State,
    DateTimeOffset? StartedAt,
    string Event,
    string EventName,
    string Format,
    HubLiveTrack Track,
    IReadOnlyList<HubLiveRider> Riders,
    int Ai,
    string? Lobby,
    bool EndedByHost);

/// <summary>GET /i/v1/races/live [LiveRaceList].</summary>
public sealed record HubLiveRaceList(IReadOnlyList<HubLiveRace> Items);

/// <summary>PUT /i/v1/maintenance's body [MaintenanceBody]: the message players see (1-200 characters).</summary>
public sealed record HubMaintenanceBody(string Message);

/// <summary>A maintenance write's reply [MaintenanceChanged].</summary>
public sealed record HubMaintenanceChanged(HubMaintenance Maintenance, bool Changed);

/// <summary>
/// A write's headers: the acting hub account (<c>X-Actor</c>), its reason (<c>X-Reason</c>, 1-200 characters, sent
/// percent-encoded) and the request id both audit logs record (<c>X-Request-Id</c>: 1-64 of A-Z, a-z, 0-9, -).
/// </summary>
public sealed record HubWrite(long Actor, string Reason, string? RequestId = null);

// Round WB3b (WEB.md 4 "/admin/accounts", "/admin/invites"): accounts' admin writes and the invites.

/// <summary>POST /i/v1/accounts/{id}/delete's reply [AccountDeleted]: the account is gone (its runs stay as Deleted
/// rider).</summary>
public sealed record HubAccountDeleted(long Id, bool Changed);

/// <summary>Who used an invite [InviteUser].</summary>
public sealed record HubInviteUser(long Id, string Name, bool Deleted);

/// <summary>One invite [Invite]: its note, when it was made, and who used it. Never its code (the hub keeps a hash).
/// </summary>
public sealed record HubInvite(string Note, DateTimeOffset CreatedAt, bool Used, DateTimeOffset? UsedAt,
    HubInviteUser? UsedBy);

/// <summary>GET /i/v1/invites [InviteList].</summary>
public sealed record HubInviteList(IReadOnlyList<HubInvite> Items);

/// <summary>POST /i/v1/invites's body [InviteBody].</summary>
public sealed record HubInviteBody(string Note);

/// <summary>A new invite [NewInvite]: the code, shown once.</summary>
public sealed record HubNewInvite(string Code, string Note, DateTimeOffset CreatedAt);

/// <summary>POST /i/v1/invites's reply [InviteMade].</summary>
public sealed record HubInviteMade(HubNewInvite Invite, bool Changed);

/// <summary>DELETE /i/v1/invites/{note}'s reply [InvitesWithdrawn].</summary>
public sealed record HubInvitesWithdrawn(string Note, int Withdrawn, bool Changed);

// Round WB3c (WEB.md 4 "/admin/races", "/admin/crashes"): recorded races, ending live ones, and crash reports.

/// <summary>A recorded race's track [Track]. <see cref="Game"/> as <see cref="HubLiveTrack"/>'s.</summary>
public sealed record HubTrack(int Pack, int Location, string Code, string Title, string Type, int? Peak,
    string? Game = null);

/// <summary>A rider in a recorded race, AI and DNF too [RaceRider]. <see cref="TimeMs"/> and <see cref="Score"/>:
/// -1 for none.</summary>
public sealed record HubRaceRider(int Slot, bool Ai, string Name, string NameAtTime, bool Deleted, int Character,
    string CharacterName, int Place, bool Finished, bool Dnf, bool Auto, long TimeMs, long Score, long? MatchTotal,
    HubLook? Look = null);

/// <summary>A recorded race [Race]. Round RP4: <see cref="Replay"/> is its replay's code (round RP2: 8 characters,
/// shown ABCD-EFGH) while one plays (its log in, not removed or expired); null for none, and from a hub before RP2.
/// </summary>
public sealed record HubRace(string RunKey, DateTimeOffset StartedAt, DateTimeOffset? EndedAt, string Outcome,
    HubTrack Track, string Event, string EventName, string Format, bool FromLobby, int Humans, int Ai, int Heats,
    string Build, string BuildLabel, string Epoch, string? Board, IReadOnlyList<HubRaceRider> Riders,
    string? Replay = null);

/// <summary>GET /i/v1/races [RaceList]: a page, with the next page's cursor (null: the last).</summary>
public sealed record HubRaceList(IReadOnlyList<HubRace> Items, string? Next);

/// <summary>A rider's heat in a match [Heat].</summary>
public sealed record HubHeat(int Heat, int Place, long Value, bool Dnf, bool Auto);

/// <summary>A rider's run on the board [RaceRun] (removed runs left out).</summary>
public sealed record HubRaceRun(long RunId, int Heat, long Value);

/// <summary>A rider in one race's read [RaceRiderDetail].</summary>
public sealed record HubRaceRiderDetail(int Slot, bool Ai, string Name, string NameAtTime, bool Deleted,
    int Character, string CharacterName, int Place, bool Finished, bool Dnf, bool Auto, long TimeMs, long Score,
    long? MatchTotal, IReadOnlyList<HubHeat> Heats, IReadOnlyList<HubRaceRun> Runs, HubLook? Look = null);

/// <summary>One race's read [RaceDetail]: <see cref="Rules"/> as the race server had them; <see cref="BoardWhy"/>
/// why it has no board (empty when it has one). Round RP4: <see cref="Replay"/> as <see cref="HubRace"/>'s, and
/// <see cref="ReplayInfo"/> its replay in any state (a moderator's view; null: none, or a hub before RP2).</summary>
public sealed record HubRaceDetail(string RunKey, DateTimeOffset StartedAt, DateTimeOffset? EndedAt, string Outcome,
    HubTrack Track, string Event, string EventName, string Format, bool FromLobby, int Humans, int Ai, int Heats,
    string Build, string BuildLabel, string Epoch, string? Board, IReadOnlyList<HubRaceRiderDetail> Riders,
    System.Text.Json.JsonElement Rules, string BoardWhy, string? Replay = null, HubReplayAdmin? ReplayInfo = null);

/// <summary>GET /i/v1/races/{run_key} [RaceReply].</summary>
public sealed record HubRaceReply(HubRaceDetail Race);

/// <summary>POST /i/v1/races/{id}/end's reply [RaceEnded].</summary>
public sealed record HubRaceEnded(HubLiveRace Race, bool Changed);

/// <summary>POST /i/v1/races/all/end's reply [RacesEnded].</summary>
public sealed record HubRacesEnded(IReadOnlyList<long> Ended, bool Changed);

/// <summary>A crash report [Crash].</summary>
public sealed record HubCrash(string Id, long AccountId, string Name, bool Deleted, DateTimeOffset ReceivedAt,
    long Size, string Kind, string Build);

/// <summary>GET /i/v1/crashes [CrashList].</summary>
public sealed record HubCrashList(IReadOnlyList<HubCrash> Items, string? Next);

/// <summary>A crash report with its text [CrashDetail].</summary>
public sealed record HubCrashDetail(string Id, long AccountId, string Name, bool Deleted, DateTimeOffset ReceivedAt,
    long Size, string Kind, string Build, string Text);

/// <summary>GET /i/v1/crashes/{id} [CrashReply].</summary>
public sealed record HubCrashReply(HubCrashDetail Crash);

// Round WB4 (WEB.md 4 "/riders/{name}", "/races/{run_key}"): the public profile's lookup.

/// <summary>GET /i/v1/accounts/by-name/{name} [ByName]: ok, banned or none (a deleted account is none); the id and
/// the canonical spelling when found.</summary>
public sealed record HubByName(string Status, long? Id = null, string? Name = null);

// Round WB5a (WEB.md 4 "/leaderboards", LEADERBOARDS.md 9): the records. `format` on rows is round LE's (race, jam,
// showoff: "showoff" is the "1v1" tag); an older hub sends none, read as the board's. Round K8 (HUB.md 77): `career`
// on rows and races, a career event's run (solo: the "Career" tag, coop: "Co-op"); only a hub with online Conquer the
// Mountain on sends it (null or absent: no tag).

/// <summary>An epoch [Epoch]: the alpha's is "alpha".</summary>
public sealed record HubEpoch(string Id, string Label, DateTimeOffset StartedAt, DateTimeOffset? EndedAt, bool Current);

/// <summary>A board [Board]: one per track and event; <see cref="Kind"/> time_ms or score, <see cref="Better"/>
/// lower or higher. Round TO (Track Packs online): a pack track's boards are keyed by its content hash, so a changed
/// track gets new boards; <see cref="Current"/> false marks an earlier version's, <see cref="Hash"/> its short hash
/// (an older hub sends neither: every board is current). Round WLB: <see cref="Top"/>, its first rows (at most 3) when
/// the list was asked for them (<c>top=</c>); null from a hub before WLB, which ignores the question.</summary>
public sealed record HubBoard(string Id, string Game, int Pack, int Location, string Code, string Type, int? Peak,
    string Event, string EventName, string Format, string Title, string Name, string Kind, string Better, int Entries,
    DateTimeOffset? UpdatedAt, bool? Current = null, string? Hash = null, IReadOnlyList<HubRecordRow>? Top = null)
{
    /// <summary>The live version's board (not an earlier version of a changed pack track).</summary>
    public bool IsCurrent => Current != false;
}

/// <summary>GET /i/v1/records [BoardsReply].</summary>
public sealed record HubBoards(string Epoch, IReadOnlyList<HubEpoch> Epochs, IReadOnlyList<HubBoard> Boards);

/// <summary>A board's row [RecordRow]: an account's best run in the epoch; round RP4: its race's replay code (as
/// <see cref="HubRace.Replay"/>).</summary>
public sealed record HubRecordRow(int Rank, long RunId, string Name, bool Deleted, int Character, string CharacterName,
    long Value, DateTimeOffset At, string Build, string BuildLabel, string Epoch, string RunKey, int Heat, bool You,
    string? Format = null, string? Replay = null, string? Career = null, HubLook? Look = null);

/// <summary>GET /i/v1/records/{board} [BoardReply].</summary>
public sealed record HubBoardPage(HubBoard Board, string Epoch, int Total, int Offset, int Limit,
    IReadOnlyList<HubRecordRow> Rows, IReadOnlyList<HubRecordRow>? Around, HubRecordRow? ViewerRow);

/// <summary>An account's best on one board [BestRow].</summary>
public sealed record HubBestRow(int Rank, long RunId, string Name, bool Deleted, int Character, string CharacterName,
    long Value, DateTimeOffset At, string Build, string BuildLabel, string Epoch, string RunKey, int Heat, bool You,
    string Board, string BoardName, string Kind, int Entries, string? Format = null, string? Replay = null,
    string? Career = null);

/// <summary>GET /i/v1/accounts/{id}/records [BestsReply].</summary>
public sealed record HubBests(string Epoch, IReadOnlyList<HubBestRow> Bests);

// Round K8 (HUB.md 77, CTM3_TECH.md 7): the career progress boards, only on a hub with online Conquer the Mountain on
// (another hub answers 404). Each ranks the accounts' online careers, one per account (round K18), higher first.

/// <summary>A progress board's row [ProgressRow]: one rank for one value; the earlier to reach it first.</summary>
public sealed record HubProgressRow(int Rank, string Name, bool Deleted, long Value, DateTimeOffset? At, bool You,
    HubLook? Look = null);

/// <summary>A progress board [ProgressBoard]: medals (points), completion (percent), collectibles, big-challenges
/// (counts); <see cref="Of"/> its most (null when the hub doesn't know it yet); <see cref="Top"/> with top=.</summary>
public sealed record HubProgressBoard(string Id, string Name, string Kind, string Better, long? Of, int Entries,
    DateTimeOffset? UpdatedAt, IReadOnlyList<HubProgressRow>? Top = null);

/// <summary>GET /i/v1/progress [ProgressReply].</summary>
public sealed record HubProgress(IReadOnlyList<HubProgressBoard> Boards);

/// <summary>GET /i/v1/progress/{board} [ProgressBoardReply].</summary>
public sealed record HubProgressPage(HubProgressBoard Board, int Total, int Offset, int Limit,
    IReadOnlyList<HubProgressRow> Rows, IReadOnlyList<HubProgressRow>? Around, HubProgressRow? ViewerRow);

// Round WB5c (WEB.md 3.7, 4 "/admin/boards", LEADERBOARDS.md 9.8): the boards' moderation.

/// <summary>When, by whom (an account id or "ops") and why a run was removed [Removed].</summary>
public sealed record HubRemoved(DateTimeOffset At, string By, string Reason);

/// <summary>Any run, removed ones too [Run]: <see cref="Rank"/> is its best's rank (null when not its account's best).
/// </summary>
public sealed record HubRun(int? Rank, long RunId, string Name, bool Deleted, int Character, string CharacterName,
    long Value, DateTimeOffset At, string Build, string BuildLabel, string Epoch, string RunKey, int Heat, bool You,
    long AccountId, string NameAtTime, HubRemoved? Removed, string Board, string BoardName, string Kind, bool Best,
    string? Format = null, string? Career = null);

/// <summary>GET /i/v1/runs [RunList]: newest first, keyset pages.</summary>
public sealed record HubRunList(IReadOnlyList<HubRun> Items, string? Next);

/// <summary>POST /i/v1/runs/{id}/remove|restore [RunChanged]: false when it already was.</summary>
public sealed record HubRunChanged(HubRun Run, bool Changed);

/// <summary>POST /i/v1/accounts/{id}/runs/remove|restore [AccountRunsChanged]: how many runs changed.</summary>
public sealed record HubAccountRunsChanged(long AccountId, string Board, int Runs, bool Changed);

/// <summary>A moderation log entry [ModEntry]: the actor is an account id or "ops" (the admin socket). Round RP4:
/// <see cref="Replay"/>, a replay's code when the entry is a replay's removal or restore (its target "replay CODE").
/// </summary>
public sealed record HubModEntry(long Id, DateTimeOffset At, string Actor, string Action, string Target, string Reason,
    int Runs, long? RunId, long? AccountId, string? Board, string? Replay = null);

/// <summary>GET /i/v1/runs/log [ModLog]: newest first.</summary>
public sealed record HubModLog(IReadOnlyList<HubModEntry> Items, string? Next);

/// <summary>The body of an account's runs' remove or restore [BoardBody]: a board id, or "all".</summary>
public sealed record HubBoardBody(string Board);

// Round RP4 (REPLAYS.md 7, 13; the contract's Replay*): a match's replay as a moderator reads it, and its moderation.

/// <summary>A release check's verdict on a replay [ReplayCheck]: plays or changed (from its first race tick).
/// </summary>
public sealed record HubReplayCheck(string Build, string BuildLabel, string Result, int? FirstBadTick, string Detail,
    DateTimeOffset CheckedAt);

/// <summary>A replay in any state [ReplayAdmin]: <see cref="State"/> saving (the race server's log still to come),
/// ready or removed; <see cref="Plays"/> on the current release (null: not checked), <see cref="ChangedIn"/> the
/// version it stopped playing in; <see cref="Kept"/>: a rider's save keeps it past <see cref="ExpiresAt"/>.</summary>
public sealed record HubReplayAdmin(string Code, string RunKey, string State, long? Bytes, string? Sha256, string Build,
    string BuildLabel, long? Ticks, int? Heats, DateTimeOffset CreatedAt, DateTimeOffset ExpiresAt, int Saves,
    bool Kept, bool? Plays, string? ChangedIn, int? ChangedTick, HubRemoved? Removed,
    IReadOnlyList<HubReplayCheck>? Checks = null);

/// <summary>GET /i/v1/replays/{code} [ReplayReply].</summary>
public sealed record HubReplayReply(HubReplayAdmin Replay);

/// <summary>POST /i/v1/replays/{code}/remove|restore [ReplayChanged]: false when it already was.</summary>
public sealed record HubReplayChanged(HubReplayAdmin Replay, bool Changed);

// Round R4 (RANKED.md 6.2, 6.5; the contract's Profile*, RankedLadder): a rider's profile as a viewer sees it (the
// level, title and frame, both ladders' ranks, the totals, records, courses and recent matches; the totals, courses
// and recent matches null while the rider hides them from this viewer), the ladders, and the "Hide my stats" choice.

/// <summary>A title [ProfileTitle]: its id and its name.</summary>
public sealed record HubTitle(string Id, string Name);

/// <summary>The rider's featured run, one of their own [ProfileFeatured].</summary>
public sealed record HubFeatured(string Board, long RunId);

/// <summary>Who the profile is [ProfileRider]; never an account id. <see cref="Hidden"/>: the stats are hidden from
/// this viewer (on the rider's own profile: their choice).</summary>
public sealed record HubProfileRider(string Name, bool Deleted, bool You, DateTimeOffset MemberSince, HubTitle? Title,
    string Frame, int Banner, int? MainCharacter, string? MainCharacterName, HubFeatured? Featured, bool Hidden,
    HubLook? Look = null);

/// <summary>The next thing the level opens [ProfileLevel.next_unlock]: on the rider's own profile only.</summary>
public sealed record HubNextUnlock(int Level, string Kind, string Id, string Name);

/// <summary>The level [ProfileLevel]: others see the number only; the XP numbers are the rider's own.</summary>
public sealed record HubProfileLevel(int Level, long? Xp = null, long? IntoLevel = null, long? LevelXp = null,
    HubNextUnlock? NextUnlock = null);

/// <summary>Placed riders per ladder [ProfileSeason.riders]: Race, and Freestyle (Jam and Showoff; round UR; round LM:
/// was trick).</summary>
public sealed record HubSeasonRiders(int Race, int Freestyle);

/// <summary>A season [ProfileSeason].</summary>
public sealed record HubSeason(string Id, string Label, bool Current, HubSeasonRiders Riders);

/// <summary>Placement's progress [ProfileLadder.placement].</summary>
public sealed record HubPlacement(int Played, int Of);

/// <summary>Champion's gate while the points are Champion's and the gate is closed [ProfileLadder.champion_gate].
/// </summary>
public sealed record HubChampionGate(int Opponents, int Of, int Matches, int MatchesOf);

/// <summary>A season's peak on one ladder [ProfileLadder.peak].</summary>
public sealed record HubPeak(string Label, int Rp, DateTimeOffset? At);

/// <summary>One ladder's state [ProfileLadder]: <c>unranked</c> (no rated match this season), <c>placement</c> or
/// <c>ranked</c> (round UR: <c>locked</c> only from a hub with the separate ranked queue, read as unranked); the
/// rank's fields are null until placed.</summary>
public sealed record HubLadderState(string State, HubPlacement? Placement, int Matches, int Wins, string? Tier,
    int? Division, string? Label, int? Rp, int? InDivision, int? ChampionPlace, HubChampionGate? ChampionGate,
    HubPeak? Peak);

/// <summary>A season's final rank and peak on one ladder [ProfileSeasonPast.race]: rank labels, or null.</summary>
public sealed record HubSeasonLadder(string? Final, string? Peak);

/// <summary>A season in the rider's history [ProfileSeasonPast].</summary>
public sealed record HubSeasonPast(string Id, string Label, bool Current, HubSeasonLadder Race,
    HubSeasonLadder Freestyle);

/// <summary>The ranks [ProfileRanked]: Race and Freestyle (round UR; round LM: was trick); null for a banned rider.
/// </summary>
public sealed record HubProfileRanked(HubSeason? Season, HubLadderState Race, HubLadderState Freestyle,
    IReadOnlyList<HubSeasonPast> Seasons);

/// <summary>The favourite course and event [ProfileTotals.favourite].</summary>
public sealed record HubFavourite(string? Board, string Title, string Event);

/// <summary>Every recorded match's totals [ProfileTotals].</summary>
public sealed record HubProfileTotals(int Races, int Heats, int Finished, int Wins, int Podiums, int RideMinutes,
    int FreeRideMinutes, int Courses, DateTimeOffset? FirstRaceAt, DateTimeOffset? LastRaceAt, HubFavourite? Favourite);

/// <summary>The rider's bests: the top 5 and how many [Profile.records].</summary>
public sealed record HubProfileRecords(IReadOnlyList<HubBestRow> Top, int Total);

/// <summary>A course's best for the rider [ProfileCourse.best].</summary>
public sealed record HubCourseBest(long Value, string Kind, int Rank, int Entries, long RunId);

/// <summary>One course and event the rider has raced [ProfileCourse].</summary>
public sealed record HubProfileCourse(string Game, int? Pack, int? Location, string Code, string Title, string Event,
    string? Board, int Races, int Finished, int Wins, int Podiums, double Minutes, HubCourseBest? Best,
    DateTimeOffset? LastAt);

/// <summary>One of the last 10 matches [ProfileRecent]: <see cref="Ranked"/> is a rated match's ladder (round UR:
/// every match of 2 or more humans; none for the others); the RP change in two parts (place and catch-up) once
/// placed, else the placement's progress.</summary>
public sealed record HubProfileRecent(string RunKey, DateTimeOffset? At, string Title, string Event, string Format,
    string? Ranked, int? Place, int? Humans, int Riders, long? Value, string? Kind, int? RpChange, int? RpPlace,
    int? RpCatchUp, HubPlacement? Placement = null, string? Replay = null);

/// <summary>The profile's prefs [ProfilePrefs].</summary>
public sealed record HubProfilePrefs(bool Hidden, string? Title, string? Frame, int Banner, long? FeaturedRun);

/// <summary>An achievement's step on an XP line [ProfilePrivate.xp_lines.achievement].</summary>
public sealed record HubXpAchievement(string Id, int Step);

/// <summary>One of the last 20 XP gains [ProfilePrivate.xp_lines]: its reason's key, its event (none for an
/// achievement's).</summary>
public sealed record HubXpLine(DateTimeOffset? At, string? RunKey, string Reason, long Xp,
    HubXpAchievement? Achievement = null);

/// <summary>The rider's own part [ProfilePrivate]: the site reads the prefs and the XP lines.</summary>
public sealed record HubProfilePrivate(HubProfilePrefs Prefs, IReadOnlyList<HubXpLine>? XpLines = null);

// Round ACWEB (HUB.md 96): what a rider wears, and their achievements: ids and numbers; the names and texts are the
// site's own, made from the hub's list (Components/Site/AchievementList.g.cs). A hub before them sends neither.

/// <summary>What a rider shows to others [Look]: a reward's id a kind, none for nothing. <see cref="Banner"/>: an
/// achievement's, or a level banner's number as text; <see cref="Frame"/>: the level frame, none for the plain one.
/// </summary>
public sealed record HubLook(string? Banner = null, string? Trail = null, string? Nameplate = null,
    string? Mark = null, string? Card = null, string? Frame = null);

/// <summary>One completion bar [Achievements.bars]: achievements done, and their steps.</summary>
public sealed record HubAchievementBar(int Done, int Of, int Steps, int OfSteps);

/// <summary>The three bars [Achievements.bars]: the 100 %, and one per Track Packs game.</summary>
public sealed record HubAchievementBars(HubAchievementBar Main, HubAchievementBar Tricky, HubAchievementBar Ssx);

/// <summary>A rider's progress in one achievement [Achievements.list]: <see cref="N"/> toward the next step in its
/// unit, the steps done, a Unix time for each (none while the stats are hidden), and the last step's goal where the
/// list leaves it open.</summary>
public sealed record HubAchievementState(long N, int Step, IReadOnlyList<long> At, long? Of = null);

/// <summary>A rider's achievements [Achievements]: <see cref="Special"/>, a Unix time each (0 while hidden);
/// <see cref="Shown"/>, up to three the rider chose for their profile.</summary>
public sealed record HubAchievements(int Set, HubAchievementBars Bars,
    IReadOnlyDictionary<string, HubAchievementState> List, IReadOnlyDictionary<string, long> Special,
    IReadOnlyList<string> Shown);

/// <summary>Medals of one kind of career event [MedalCounts].</summary>
public sealed record HubMedalCounts(int Platinum, int Gold, int Silver, int Bronze);

/// <summary>The online career's medals one rider has won, repeats included [MedalsWon]: round K19.</summary>
public sealed record HubRiderMedals(int Character, string CharacterName, HubMedalCounts Race, HubMedalCounts Freestyle,
    HubMedalCounts Rivals, HubMedalCounts PeakRuns);

/// <summary>GET /i/v1/accounts/{id}/profile [Profile]; <see cref="MedalsWon"/> only from a hub with online Conquer the
/// Mountain, and null while the stats are hidden.</summary>
public sealed record HubProfile(HubProfileRider Rider, HubProfileLevel Level, HubProfileRanked? Ranked,
    HubProfileTotals? Totals, HubProfileRecords Records, IReadOnlyList<HubProfileCourse>? Courses,
    IReadOnlyList<HubProfileRecent>? Recent, HubProfilePrivate? Private = null,
    IReadOnlyList<HubRiderMedals>? MedalsWon = null, HubAchievements? Achievements = null);

/// <summary>A ladder's row [RankedRow]: Champion's numbered ("Champion #1").</summary>
public sealed record HubRankedRow(int Place, string Name, bool Deleted, string Label, int Rp, int Matches, int Wins,
    bool You, HubLook? Look = null);

/// <summary>A season in the ladder's list [RankedLadder.seasons]: round R4's hub.</summary>
public sealed record HubSeasonRef(string Id, string Label, bool Current);

/// <summary>GET /i/v1/ranked/{ladder} [RankedLadder]: the season's placed riders by rank points; <see cref="Few"/>
/// under 10 ("ranks among N riders"); <see cref="Around"/> the viewer's row and two each side when asked ([] for a
/// viewer not placed).</summary>
public sealed record HubLadder(string Ladder, HubSeason Season, int Total, int Page, int Limit,
    IReadOnlyList<HubRankedRow> Rows, bool Few, IReadOnlyList<HubRankedRow>? Around,
    IReadOnlyList<HubSeasonRef>? Seasons = null);

/// <summary>The "Hide my stats" choice [ProfilePrefsBody], the one field the website writes.</summary>
public sealed record HubHiddenBody(bool Hidden);

/// <summary>PUT /i/v1/accounts/{id}/profile-prefs [ProfilePrefsChanged].</summary>
public sealed record HubProfilePrefsChanged(HubProfilePrefs Prefs, bool Changed);
