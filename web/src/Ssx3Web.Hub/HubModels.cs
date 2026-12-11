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
    int SignedIn,
    int Lobbies,
    int Searching,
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

/// <summary>One account with its devices [AccountDetail]: the fields the site shows.</summary>
public sealed record HubAccount(
    long Id,
    string Name,
    bool NameSet,
    DateTimeOffset CreatedAt,
    bool Banned,
    DateTimeOffset? NameCooldownUntil,
    IReadOnlyList<HubFamily> Families);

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

/// <summary>PUT /i/v1/accounts/{id}/name's body [RenameBody]. The site never sends <c>force</c> in WB2.</summary>
public sealed record HubRenameBody(string Name);
