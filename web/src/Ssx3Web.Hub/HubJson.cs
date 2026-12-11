using System.Text.Json.Serialization;

namespace Ssx3Web.Hub;

/// <summary>
/// Round WB1: System.Text.Json's source-generated metadata for the hub's replies: snake_case names, unknown fields
/// ignored (a field the hub adds needs no new version: HUB.md 40.3).
/// </summary>
[JsonSourceGenerationOptions(PropertyNamingPolicy = JsonKnownNamingPolicy.SnakeCaseLower,
    UnmappedMemberHandling = JsonUnmappedMemberHandling.Skip)]
[JsonSerializable(typeof(HubError))]
[JsonSerializable(typeof(HubStatus))]
internal sealed partial class HubJson : JsonSerializerContext;
