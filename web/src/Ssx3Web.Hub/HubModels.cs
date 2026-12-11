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
