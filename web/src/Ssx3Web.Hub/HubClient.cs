using System.Net;
using System.Net.Http.Headers;
using System.Text.Json;
using System.Text.Json.Serialization.Metadata;
using Microsoft.Extensions.Logging;

namespace Ssx3Web.Hub;

/// <summary>
/// Round WB1 (WEB.md 3.5 H2): the hub's internal API. Every call carries the bearer secret; none throws for a hub
/// that is down or answers badly: the result says so (<see cref="HubResult{T}"/>), and the site shows it honestly.
/// Reads only in WB1; the writes (X-Actor, X-Reason) come with the rounds that use them.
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

    /// <summary>
    /// One read: <paramref name="path"/> relative to the hub (no leading slash), its reply read as
    /// <paramref name="type"/>. With <paramref name="etag"/>, a 304 comes back as <see cref="HubOutcome.NotModified"/>.
    /// </summary>
    public async Task<HubResult<T>> GetAsync<T>(string path, JsonTypeInfo<T> type, string? etag,
        CancellationToken cancel)
    {
        if (off is not null || http is null)
        {
            return HubResult<T>.Unreachable(off ?? "no hub");
        }
        using var request = new HttpRequestMessage(HttpMethod.Get, path);
        request.Headers.Authorization = new AuthenticationHeaderValue("Bearer", secret);
        if (etag is not null)
        {
            request.Headers.TryAddWithoutValidation("If-None-Match", etag);
        }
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
