// The home screen's online status (DESIGN.md 5.1): GET <origin>/v1/status with X-SSX3-Build set to the installed
// game's id (every /v1 call needs it; a refused build answers 426). Its texts are shown as plain text only (6.1).
// The origin is the website's / hub's address: compiled in by a release build, else (development) the
// SSX3PLUS_ORIGIN environment variable; https only, or http on this PC's loopback in development.
using System.Net;
using System.Text.Json;
using System.Text.Json.Serialization;

namespace SSX3Plus.Core;

/// <summary>What the status call found.</summary>
public enum OnlineState { NotConfigured, Checking, Open, Maintenance, UpdateNeeded, Unreachable }

/// <summary>The online status as the home screen shows it.</summary>
public sealed record OnlineStatus(OnlineState State, int Riders = 0, int Races = 0, string Message = "")
{
    /// <summary>The top bar's chip.</summary>
    public string Chip => State switch {
        OnlineState.Open => $"SSX 3 Online: {Plural(Riders, "rider")}, {Plural(Races, "event")}",
        OnlineState.Maintenance => "SSX 3 Online: maintenance",
        OnlineState.UpdateNeeded => "SSX 3 Online: update needed",
        OnlineState.Unreachable => "SSX 3 Online: can't reach it",
        OnlineState.Checking => "SSX 3 Online: checking",
        _ => "SSX 3 Online: not set up",
    };

    static string Plural(int n, string word) => n == 1 ? $"1 {word}" : $"{n} {word}s";

    /// <summary>A server text made safe to show: control characters dropped, at most 200 characters.</summary>
    public static string Clean(string? s)
    {
        var t = new string((s ?? "").Where(c => !char.IsControl(c)).ToArray()).Trim();
        return t.Length > 200 ? t[..200] : t;
    }
}

/// <summary>/v1/status's body (the hub's status_json).</summary>
public sealed class StatusBody
{
    [JsonPropertyName("message")] public string? Message { get; set; }
    [JsonPropertyName("maintenance")] public bool Maintenance { get; set; }
    [JsonPropertyName("min_build")] public string? MinBuild { get; set; }
    [JsonPropertyName("online")] public StatusCounts? Online { get; set; }
}

public sealed class StatusCounts
{
    [JsonPropertyName("riders")] public int Riders { get; set; }
    [JsonPropertyName("races")] public int Races { get; set; }
}

/// <summary>System.Text.Json's source generation: trimming-safe (DESIGN.md 4.4).</summary>
[JsonSerializable(typeof(StatusBody))]
internal sealed partial class StatusJson : JsonSerializerContext;

/// <summary>The status call.</summary>
public static class StatusClient
{
    /// <summary>The origin to use: the compiled-in one when a release build has it, else the environment variable's
    /// (development); null when neither is a usable origin.</summary>
    public static Uri? ResolveOrigin(string? compiledIn, string? fromEnvironment)
    {
        if (!string.IsNullOrWhiteSpace(compiledIn))
            return ParseOrigin(compiledIn, allowLoopbackHttp: false);
        return string.IsNullOrWhiteSpace(fromEnvironment) ? null
                                                          : ParseOrigin(fromEnvironment, allowLoopbackHttp: true);
    }

    /// <summary>An origin: https://host[:port], no path, query or user; http only on the loopback if allowed.</summary>
    public static Uri? ParseOrigin(string s, bool allowLoopbackHttp)
    {
        if (!Uri.TryCreate(s.Trim().TrimEnd('/'), UriKind.Absolute, out var u) || u.UserInfo.Length > 0
            || u.AbsolutePath != "/" || u.Query.Length > 0 || u.Fragment.Length > 0)
            return null;
        if (u.Scheme == Uri.UriSchemeHttps || u.Scheme == Uri.UriSchemeHttp && allowLoopbackHttp && u.IsLoopback)
            return u;
        return null;
    }

    /// <summary>An HttpClient for the status: no redirects followed, 10 s.</summary>
    public static HttpClient NewClient(string launcherVersion)
    {
        var h = new HttpClient(new SocketsHttpHandler { AllowAutoRedirect = false }) {
            Timeout = TimeSpan.FromSeconds(10)
        };
        h.DefaultRequestHeaders.UserAgent.ParseAdd($"SSX3Plus/{launcherVersion}");
        return h;
    }

    /// <summary>Asks <paramref name="origin"/>'s /v1/status as the installed game <paramref name="buildId"/>.</summary>
    public static async Task<OnlineStatus> FetchAsync(HttpClient http, Uri origin, string buildId, CancellationToken ct)
    {
        using var req = new HttpRequestMessage(HttpMethod.Get, new Uri(origin, "/v1/status"));
        req.Headers.Add("X-SSX3-Build", buildId);
        req.Headers.Accept.ParseAdd("application/json");
        try {
            using var resp = await http.SendAsync(req, ct).ConfigureAwait(false);
            if (resp.StatusCode == HttpStatusCode.UpgradeRequired)
                return new OnlineStatus(OnlineState.UpdateNeeded);
            if (resp.StatusCode != HttpStatusCode.OK)
                return new OnlineStatus(OnlineState.Unreachable, Message: $"HTTP {(int)resp.StatusCode}");
            var bytes = await resp.Content.ReadAsByteArrayAsync(ct).ConfigureAwait(false);
            if (bytes.Length > 64 * 1024)
                return new OnlineStatus(OnlineState.Unreachable, Message: "an oversized answer");
            var body = JsonSerializer.Deserialize(bytes, StatusJson.Default.StatusBody);
            if (body is null)
                return new OnlineStatus(OnlineState.Unreachable, Message: "an empty answer");
            var msg = OnlineStatus.Clean(body.Message);
            return body.Maintenance ? new OnlineStatus(OnlineState.Maintenance, Message: msg)
                : new OnlineStatus(OnlineState.Open, Math.Max(0, body.Online?.Riders ?? 0),
                                   Math.Max(0, body.Online?.Races ?? 0), msg);
        } catch (Exception e) when (e is HttpRequestException or TaskCanceledException or JsonException) {
            return new OnlineStatus(OnlineState.Unreachable, Message: e is TaskCanceledException ? "timed out"
                                                                       : e.GetType().Name);
        }
    }
}
