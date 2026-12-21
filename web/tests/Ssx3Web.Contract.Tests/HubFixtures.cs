using System.Net;
using System.Net.Http.Headers;
using System.Text;
using System.Text.Json;
using Ssx3Web.Hub;

namespace Ssx3Web.Contract.Tests;

/// <summary>Round WB1: one call's reply.</summary>
internal sealed record Reply(int Status, HttpResponseHeaders Headers, JsonElement? Json, string Text);

/// <summary>Round WB1: a hub for the tests, and raw calls to it through the site's own connection code.</summary>
public abstract class HubFixture(bool writes, bool ctm = false) : IAsyncLifetime
{
    private HubProcess? hub;
    private HttpClient? http;

    internal HubProcess Hub => hub ?? throw new InvalidOperationException("not started");

    /// <inheritdoc />
    public async ValueTask InitializeAsync()
    {
        hub = await HubProcess.StartAsync(writes, TestContext.Current.CancellationToken, ctm);
        http = new HttpClient(HubConnection.CreateHandler(hub.SocketPath, TimeSpan.FromSeconds(5)))
        {
            BaseAddress = HubConnection.BaseAddress,
            Timeout = TimeSpan.FromSeconds(10),
        };
    }

    /// <inheritdoc />
    public async ValueTask DisposeAsync()
    {
        http?.Dispose();
        if (hub is not null)
        {
            await hub.DisposeAsync();
        }
        GC.SuppressFinalize(this);
    }

    /// <summary>One call. A write carries X-Actor 1001 and a reason unless the test says otherwise.</summary>
    internal async Task<Reply> CallAsync(string method, string path, string? body = null, string? secret = "",
        string? actor = "1001", string? reason = "contract%20test", string? etag = null)
    {
        using var request = new HttpRequestMessage(new HttpMethod(method), path.TrimStart('/'));
        secret = secret == "" ? Hub.Secret : secret;
        if (secret is not null)
        {
            request.Headers.Authorization = new AuthenticationHeaderValue("Bearer", secret);
        }
        if (method != "GET")
        {
            if (actor is not null)
            {
                request.Headers.TryAddWithoutValidation("X-Actor", actor);
            }
            if (reason is not null)
            {
                request.Headers.TryAddWithoutValidation("X-Reason", reason);
            }
        }
        if (etag is not null)
        {
            request.Headers.TryAddWithoutValidation("If-None-Match", etag);
        }
        if (body is not null)
        {
            request.Content = new StringContent(body, Encoding.UTF8, "application/json");
        }
        using var response = await http!.SendAsync(request, TestContext.Current.CancellationToken);
        var text = await response.Content.ReadAsStringAsync(TestContext.Current.CancellationToken);
        JsonElement? json = response.Content.Headers.ContentType?.MediaType == "application/json" && text.Length > 0
            ? JsonDocument.Parse(text).RootElement.Clone()
            : null;
        return new Reply((int)response.StatusCode, response.Headers, json, text);
    }

    /// <summary>A <see cref="HubClient"/> on this hub, with <paramref name="secret"/> (the hub's by default).</summary>
    internal HubClient Client(string? secret = null) =>
        new(new HttpClient(HubConnection.CreateHandler(Hub.SocketPath, TimeSpan.FromSeconds(5)))
            {
                BaseAddress = HubConnection.BaseAddress,
            },
            HubSecrets.Parse($"{HubSecrets.InternalSecretName}={secret ?? Hub.Secret}"),
            Microsoft.Extensions.Logging.Abstractions.NullLogger<HubClient>.Instance);
}

/// <summary>A hub without --internal-writes: every read, and the writes' 403.</summary>
public sealed class ReadHub() : HubFixture(writes: false);

/// <summary>A hub with --internal-writes, for the writes (they change its fixture).</summary>
public sealed class WriteHub() : HubFixture(writes: true);

/// <summary>Round K8: a hub with --ctm on the fixture made with --ctm (HUB.md 77): the career boards.</summary>
public sealed class CtmHub() : HubFixture(writes: false, ctm: true);

/// <summary>Round WB1: a call the tests make, and which operation of the contract it is.</summary>
internal sealed record Case(string Op, string Method, string Path, int Status, string? Body = null)
{
    public override string ToString() => $"{Op}: {Method} {Path} -> {Status}";
}

/// <summary>Round WB1: checks replies against the contract.</summary>
internal static class Expect
{
    internal static readonly Contract Contract = Contract.Load();

    /// <summary>The reply has the case's status and the contract's shape for it; returns the problems.</summary>
    internal static IEnumerable<string> Matches(Case c, Reply reply)
    {
        if (reply.Status != c.Status)
        {
            yield return $"{c}: got {reply.Status} {reply.Text}";
            yield break;
        }
        var schema = Contract.ReplySchema(c.Op, c.Status);
        if (schema is null)
        {
            if (reply.Text.Length != 0)
            {
                yield return $"{c}: a body where the contract has none";
            }
            yield break;
        }
        if (reply.Json is not { } json)
        {
            yield return $"{c}: not JSON: {reply.Text}";
            yield break;
        }
        foreach (var e in Contract.Validate(json, schema.Value))
        {
            yield return $"{c}: {e}";
        }
    }
}
