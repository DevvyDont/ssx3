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

/// <summary>GET /i/v1/status [Status]: what the site's status block and the admin dashboard show.</summary>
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
    long UptimeS);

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
    DateTimeOffset? NameChangedAt = null);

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

/// <summary>A live race's track [LiveTrack].</summary>
public sealed record HubLiveTrack(int Pack, int Location, string Title, string Code);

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
