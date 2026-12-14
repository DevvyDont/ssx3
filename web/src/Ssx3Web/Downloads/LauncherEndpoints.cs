using System.Net.Http.Headers;
using System.Text.Json;
using System.Text.Json.Serialization;
using Ssx3Web.Data;

namespace Ssx3Web.Downloads;

/// <summary>
/// Round LW (the launcher's DESIGN.md 2.4, items 2 and 4; 2.8): the SSX3+ launcher's endpoints. JSON, no cookie, each
/// limited per address (<see cref="Policy"/>). Linking, in RFC 8628's shape as the hub's device sign-in:
/// <c>POST /get/link/start</c> (no auth) gives a link code (the launcher's secret) and a user code (what the rider
/// approves on /link); <c>POST /get/link/token</c> polls: 428 pending, 403 declined, 410 expired, 200 the key, once;
/// <c>DELETE /get/link</c> with the key unlinks it. The update channel: <c>GET /get/update/{channel}</c> (the
/// envelope, as it is; no key needed: with one, the key is checked and the link kept alive) and
/// <c>GET /get/update/{channel}/{zip}</c> (the key; ranges; counted; the daily cap). A 401 always means the link has
/// ended (the launcher deletes its key and offers to link again); a game server that doesn't answer is 503, never 401.
/// No key, link code or user code is ever logged.
/// </summary>
public static class LauncherEndpoints
{
    /// <summary>The rate limiter policy (Program.cs: a fixed window per address, Site:LinkPerMinute).</summary>
    public const string Policy = "launcher";

    /// <summary>How often the launcher polls, in seconds (RFC 8628's interval).</summary>
    public const int Interval = 5;

    /// <summary>Maps the launcher's endpoints.</summary>
    public static IEndpointRouteBuilder MapLauncher(this IEndpointRouteBuilder app)
    {
        app.MapPost("/get/link/start", async (HttpContext context, LinkStore links, ClientDownloads downloads,
            CancellationToken cancel) =>
        {
            if (!downloads.Enabled)
            {
                return Error(StatusCodes.Status404NotFound, "downloads_off");
            }
            if (await links.StartAsync(cancel) is not { } start)
            {
                return Error(StatusCodes.Status503ServiceUnavailable, "busy");
            }
            var origin = context.Request.Scheme + "://" + context.Request.Host.Value;
            return Json(new LinkStartReply(start.LinkCode, start.UserCode, origin + "/link",
                origin + "/link?code=" + start.UserCode, Interval, (int)LinkStore.CodeLife.TotalSeconds));
        });

        app.MapPost("/get/link/token", async (HttpContext context, LinkStore links, LinkedAccounts accounts,
            CancellationToken cancel) =>
        {
            var code = await ReadLinkCodeAsync(context.Request, cancel);
            if (code is null)
            {
                return Error(StatusCodes.Status400BadRequest, "invalid_request");
            }
            var (state, account) = await links.PollAsync(code, cancel);
            switch (state)
            {
                case LinkCodeState.Pending:
                    return Error(StatusCodes.Status428PreconditionRequired, "authorization_pending");
                case LinkCodeState.Declined:
                    return Error(StatusCodes.Status403Forbidden, "access_denied");
                case LinkCodeState.Gone:
                    return Error(StatusCodes.Status410Gone, "expired_token");
            }
            switch (await accounts.GetAsync(account!.Value, cancel))
            {
                case LinkedAccount.Banned or LinkedAccount.Gone:
                    return Error(StatusCodes.Status403Forbidden, "access_denied");
                case LinkedAccount.Unknown:
                    return Unavailable();
            }
            return await links.CollectAsync(code, account.Value, cancel) is { } key
                ? Json(new LinkKeyReply(key))
                : Error(StatusCodes.Status410Gone, "expired_token");
        });

        app.MapDelete("/get/link", async (HttpContext context, LinkStore links, CancellationToken cancel) =>
        {
            if (BearerKey(context.Request) is not { } key || await links.FindKeyAsync(key, cancel) is not
                { Live: true } link)
            {
                return Ended(context);
            }
            await links.EndAsync(link.Id, "launcher", cancel: cancel);
            return Results.NoContent();
        });

        app.MapGet("/get/update/{channel}", async (string channel, HttpContext context, UpdateChannel update,
            LinkStore links, LinkedAccounts accounts, CancellationToken cancel) =>
        {
            if (!string.Equals(channel, update.Channel, StringComparison.Ordinal))
            {
                return Error(StatusCodes.Status404NotFound, "no_channel");
            }
            if (context.Request.Headers.Authorization.Count > 0)
            {
                // Optional: a key sent along is checked, and its link counts as used (90 days unused end it).
                var (link, refusal) = await CheckKeyAsync(context, links, accounts, cancel);
                if (link is not null)
                {
                    await links.TouchAsync(link.Id, cancel);
                }
                else if (refusal is { } r && r.Status != StatusCodes.Status503ServiceUnavailable)
                {
                    return r.Result;
                }
            }
            if (update.Current() is not { } release)
            {
                return Error(StatusCodes.Status404NotFound, "no_release");
            }
            context.Response.Headers.CacheControl = "no-store";
            return Results.Bytes(release.Envelope, "text/plain; charset=us-ascii");
        });

        app.MapGet("/get/update/{channel}/{zip}", async (string channel, string zip, HttpContext context,
            UpdateChannel update, LinkStore links, LinkedAccounts accounts, DownloadStore counts,
            ILoggerFactory logs, CancellationToken cancel) =>
        {
            if (!string.Equals(channel, update.Channel, StringComparison.Ordinal))
            {
                return Error(StatusCodes.Status404NotFound, "no_channel");
            }
            var (link, refusal) = await CheckKeyAsync(context, links, accounts, cancel);
            if (link is null)
            {
                return refusal!.Value.Result;
            }
            // One reading of downloads/current: the zip comes from the folder whose envelope names it. A zip the
            // envelope in use doesn't name (a switch happened mid-download) is 404: fetch the envelope again.
            if (update.Current() is not { } release || release.Zip(zip) is not { } entry)
            {
                return Error(StatusCodes.Status404NotFound, "no_zip");
            }
            var file = new FileInfo(Path.Combine(release.Folder, entry.Name));
            if (!file.Exists || file.Length != entry.Size)
            {
                return Error(StatusCodes.Status404NotFound, "no_zip");
            }
            var resume = IsResume(context.Request);
            if (!await links.CountAsync(link.Id, resume, update.DailyCap, cancel))
            {
                context.Response.Headers.RetryAfter = SecondsToMidnight(DateTimeOffset.UtcNow);
                return Error(StatusCodes.Status429TooManyRequests, "daily_cap");
            }
            if (!resume)
            {
                try
                {
                    await counts.CountAsync(link.AccountId, entry.Name, cancel);    // as /get's: per account
                }
                catch (Microsoft.Data.Sqlite.SqliteException e)
                {
                    logs.CreateLogger("Ssx3Web.Downloads").LogWarning("update: not counted ({Code})",
                        e.SqliteErrorCode);
                }
            }
            context.Response.Headers.CacheControl = "private, no-store";
            return Results.File(file.FullName, "application/zip", entry.Name, enableRangeProcessing: true);
        });
        return app;
    }

    /// <summary>The bearer token of <paramref name="request"/> when it has a download key's shape, else null.</summary>
    public static string? BearerKey(HttpRequest request) =>
        AuthenticationHeaderValue.TryParse(request.Headers.Authorization.ToString(), out var header)
        && string.Equals(header.Scheme, "Bearer", StringComparison.OrdinalIgnoreCase)
        && LinkStore.IsSecret(header.Parameter, LinkStore.KeyPrefix)
            ? header.Parameter
            : null;

    /// <summary>A request for the rest of a file (one range past its first byte): a resumed download, not another
    /// one (not counted again; its own, larger cap).</summary>
    public static bool IsResume(HttpRequest request) =>
        request.Headers.Range.ToString() is { Length: > 0 } range
        && System.Net.Http.Headers.RangeHeaderValue.TryParse(range, out var parsed)
        && string.Equals(parsed.Unit, "bytes", StringComparison.OrdinalIgnoreCase) && parsed.Ranges.Count == 1
        && parsed.Ranges.First().From is > 0;

    /// <summary>The key's live link, or the answer that refuses it: 401 for no key, an unknown or ended one, or an
    /// account banned or gone (whose links then end); 503 when the game server didn't answer.</summary>
    private static async Task<(DownloadLink? Link, (IResult Result, int Status)? Refusal)> CheckKeyAsync(
        HttpContext context, LinkStore links, LinkedAccounts accounts, CancellationToken cancel)
    {
        if (BearerKey(context.Request) is not { } key || await links.FindKeyAsync(key, cancel) is not
            { Live: true } link)
        {
            return (null, (Ended(context), StatusCodes.Status401Unauthorized));
        }
        switch (await accounts.GetAsync(link.AccountId, cancel))
        {
            case LinkedAccount.Banned:
                await links.EndAccountAsync(link.AccountId, "banned", cancel);
                return (null, (Ended(context), StatusCodes.Status401Unauthorized));
            case LinkedAccount.Gone:
                await links.EndAccountAsync(link.AccountId, "deleted", cancel);
                return (null, (Ended(context), StatusCodes.Status401Unauthorized));
            case LinkedAccount.Unknown:
                return (null, (Unavailable(), StatusCodes.Status503ServiceUnavailable));
        }
        return (link, null);
    }

    private static async Task<string?> ReadLinkCodeAsync(HttpRequest request, CancellationToken cancel)
    {
        if (request.ContentLength is > 4096 || !request.HasJsonContentType())
        {
            return null;
        }
        try
        {
            var body = await request.ReadFromJsonAsync<LinkTokenRequest>(cancel);
            return LinkStore.IsSecret(body?.LinkCode, LinkStore.LinkPrefix) ? body!.LinkCode : null;
        }
        catch (Exception e) when (e is JsonException or BadHttpRequestException)
        {
            return null;
        }
    }

    private static IResult Ended(HttpContext context)
    {
        context.Response.Headers.WWWAuthenticate = "Bearer";
        return Error(StatusCodes.Status401Unauthorized, "link_ended");
    }

    private static IResult Unavailable() => Error(StatusCodes.Status503ServiceUnavailable, "try_later");

    private static IResult Error(int status, string error) => Results.Json(new LinkError(error), Options,
        statusCode: status);

    private static IResult Json<T>(T value) => Results.Json(value, Options);

    private static string SecondsToMidnight(DateTimeOffset now) =>
        ((int)Math.Ceiling((now.UtcDateTime.Date.AddDays(1) - now.UtcDateTime).TotalSeconds)).ToString(
            System.Globalization.CultureInfo.InvariantCulture);

    private static readonly JsonSerializerOptions Options = new(JsonSerializerDefaults.Web);

    private sealed record LinkError([property: JsonPropertyName("error")] string Error);

    private sealed record LinkKeyReply([property: JsonPropertyName("key")] string Key);

    private sealed record LinkTokenRequest([property: JsonPropertyName("link_code")] string? LinkCode);

    private sealed record LinkStartReply(
        [property: JsonPropertyName("link_code")] string LinkCode,
        [property: JsonPropertyName("user_code")] string UserCode,
        [property: JsonPropertyName("verify_url")] string VerifyUrl,
        [property: JsonPropertyName("verify_url_complete")] string VerifyUrlComplete,
        [property: JsonPropertyName("interval")] int Interval,
        [property: JsonPropertyName("expires_in")] int ExpiresIn);
}
