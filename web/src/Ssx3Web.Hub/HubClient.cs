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
/// names its actor (a hub account id: the signed-in owner, later an admin) and its reason, percent-encoded.
/// </summary>
public sealed partial class HubClient
{
    /// <summary>The largest reply read (an export with its crash texts is the biggest).</summary>
    public const int MaxReplyBytes = 8 * 1024 * 1024;

    private readonly HttpClient? http;
    private readonly string? secret;
    private readonly string? off;
    private readonly ILogger<HubClient> log;

    /// <summary>A client over <paramref name="http"/> (based at the hub), with the bearer secret.</summary>
    public HubClient(HttpClient? http, HubSecrets secrets, ILogger<HubClient> log)
    {
        this.log = log;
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
        return WriteAsync(HttpMethod.Put, FormattableString.Invariant($"i/v1/accounts/{id}/name"), body, actor, reason,
            HubJson.Default.HubAccountChanged, cancel);
    }

    /// <summary>Signs one of an account's devices out (DELETE /i/v1/accounts/{id}/families/{family}).</summary>
    public Task<HubResult<HubAccountChanged>> SignOutDeviceAsync(long id, string family, long actor, string reason,
        CancellationToken cancel = default) =>
        WriteAsync(HttpMethod.Delete,
            FormattableString.Invariant($"i/v1/accounts/{id}/families/") + Uri.EscapeDataString(family), null, actor,
            reason, HubJson.Default.HubAccountChanged, cancel);

    /// <summary>
    /// One write: <paramref name="method"/> on <paramref name="path"/> with an optional JSON body, as
    /// <paramref name="actor"/> (a hub account id) for <paramref name="reason"/> (sent percent-encoded).
    /// </summary>
    public Task<HubResult<T>> WriteAsync<T>(HttpMethod method, string path, byte[]? body, long actor, string reason,
        JsonTypeInfo<T> type, CancellationToken cancel)
    {
        var request = new HttpRequestMessage(method, path);
        request.Headers.TryAddWithoutValidation("X-Actor", actor.ToString(CultureInfo.InvariantCulture));
        request.Headers.TryAddWithoutValidation("X-Reason", Uri.EscapeDataString(reason));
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
        catch (Exception e) when (e is JsonException or InvalidDataException)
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

    [LoggerMessage(Level = LogLevel.Warning, Message = "hub: {Path}: {Status} {Error}")]
    private partial void LogError(string path, int status, string error);
}
