using System.Text.Json;
using System.Text.Json.Serialization;

namespace Ssx3Web.Hub;

/// <summary>
/// Round WB1: System.Text.Json's source-generated metadata for the hub's replies: snake_case names, unknown fields
/// ignored (a field the hub adds needs no new version: HUB.md 40.3). Round WB2: the account calls, and the export
/// passed through as it came (JsonElement). Round WB3: the admin panel's (WB3b: accounts, invites; WB3c: races, crashes).
/// Round R4: the profile, the ladders and the hide choice. Round WR: the redeem. Round RP4: the replays'
/// moderation.
/// </summary>
[JsonSourceGenerationOptions(PropertyNamingPolicy = JsonKnownNamingPolicy.SnakeCaseLower,
    UnmappedMemberHandling = JsonUnmappedMemberHandling.Skip)]
[JsonSerializable(typeof(HubError))]
[JsonSerializable(typeof(HubStatus))]
[JsonSerializable(typeof(HubByDiscord))]
[JsonSerializable(typeof(HubAccountReply))]
[JsonSerializable(typeof(HubAccountChanged))]
[JsonSerializable(typeof(HubNameVerdict))]
[JsonSerializable(typeof(HubRenameBody))]
[JsonSerializable(typeof(HubRedeemBody))]
[JsonSerializable(typeof(JsonElement))]
[JsonSerializable(typeof(HubAccountList))]
[JsonSerializable(typeof(HubLiveRaceList))]
[JsonSerializable(typeof(HubMaintenanceBody))]
[JsonSerializable(typeof(HubMaintenanceChanged))]
[JsonSerializable(typeof(HubAccountDeleted))]
[JsonSerializable(typeof(HubInviteList))]
[JsonSerializable(typeof(HubInviteBody))]
[JsonSerializable(typeof(HubInviteMade))]
[JsonSerializable(typeof(HubInvitesWithdrawn))]
[JsonSerializable(typeof(HubRaceList))]
[JsonSerializable(typeof(HubRaceReply))]
[JsonSerializable(typeof(HubRaceEnded))]
[JsonSerializable(typeof(HubRacesEnded))]
[JsonSerializable(typeof(HubCrashList))]
[JsonSerializable(typeof(HubCrashReply))]
[JsonSerializable(typeof(HubByName))]
[JsonSerializable(typeof(HubBoards))]
[JsonSerializable(typeof(HubBoardPage))]
[JsonSerializable(typeof(HubBests))]
[JsonSerializable(typeof(HubProgress))]
[JsonSerializable(typeof(HubProgressPage))]
[JsonSerializable(typeof(HubRunList))]
[JsonSerializable(typeof(HubRunChanged))]
[JsonSerializable(typeof(HubAccountRunsChanged))]
[JsonSerializable(typeof(HubModLog))]
[JsonSerializable(typeof(HubBoardBody))]
[JsonSerializable(typeof(HubProfile))]
[JsonSerializable(typeof(HubLadder))]
[JsonSerializable(typeof(HubHiddenBody))]
[JsonSerializable(typeof(HubProfilePrefsChanged))]
[JsonSerializable(typeof(HubReplayReply))]
[JsonSerializable(typeof(HubReplayChanged))]
internal sealed partial class HubJson : JsonSerializerContext;
