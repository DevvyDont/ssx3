using System.Text.Json;
using System.Text.Json.Nodes;
using Microsoft.AspNetCore.Antiforgery;
using Microsoft.AspNetCore.Authentication;
using Microsoft.AspNetCore.Http.Features;
using Ssx3Web.Data;
using Ssx3Web.Hub;

namespace Ssx3Web.Account;

/// <summary>
/// Round WB2 (WEB.md 3.6, 4): the sign-in endpoints that aren't pages: starting Discord's sign-in, signing out of
/// the website (a POST: the framework's cross-origin check covers it), and the account's export as a download.
/// </summary>
public static class AccountEndpoints
{
    /// <summary>Maps /signin/discord, /signout and /account/export.</summary>
    public static IEndpointRouteBuilder MapAccountEndpoints(this IEndpointRouteBuilder app)
    {
        app.MapGet("/signin/discord", (string? returnUrl, HubSecrets secrets) => secrets.HasDiscord
            ? Results.Challenge(new AuthenticationProperties { RedirectUri = LocalUrl(returnUrl) },
                [SiteAuth.DiscordScheme])
            : Results.Redirect("/signin/denied/unavailable"));

        // Antiforgery metadata, as Blazor's forms carry, so the framework's fetch-metadata check (.NET 11, on by
        // default) judges the request. It only records its verdict; this endpoint reads no form, so it acts on the
        // verdict itself: a POST from another site (a forged sign-out) is refused.
        app.MapPost("/signout", async (HttpContext context) =>
        {
            if (context.Features.Get<IAntiforgeryValidationFeature>() is { IsValid: false })
            {
                return Results.BadRequest();
            }
            // Round WB7c: the session ends on the server too, so a copy of the cookie stops working (ASVS V3.3.1).
            if (context.User.FindFirst(SiteAuth.SessionClaim)?.Value is { } session)
            {
                await context.RequestServices.GetRequiredService<SessionStore>().EndAsync(session,
                    context.RequestAborted);
            }
            await context.SignOutAsync(SiteAuth.CookieScheme);
            return Results.Redirect("/");
        }).WithMetadata(new RequireAntiforgeryTokenAttribute());

        // Round WB7a (WEB.md 4 "/account"): the export holds what the game server holds (as it sent it) and what this
        // website keeps about the account in web.db.
        app.MapGet("/account/export", async (HttpContext context, HubClient hub, WebExport web,
            CancellationToken cancel) =>
        {
            if (context.User.AccountId() is not { } id)
            {
                return Results.Redirect("/signin?returnUrl=%2Faccount");
            }
            var reply = await hub.GetExportAsync(id, cancel);
            if (reply is not { Outcome: HubOutcome.Ok, Value: var export })
            {
                return Results.Redirect("/account?done=export");
            }
            var whole = new JsonObject
            {
                ["game_server"] = JsonNode.Parse(export.GetRawText()),
                ["website"] = await web.ForAccountAsync(id, cancel),
            };
            var bytes = JsonSerializer.SerializeToUtf8Bytes(whole, ExportJson.Options);
            return Results.File(bytes, "application/json", "ssx3-online-account.json");
        }).RequireAuthorization();

        return app;
    }

    /// <summary>A return address on this site only: a path, never another site's (no scheme, no <c>//</c>).</summary>
    public static string LocalUrl(string? url) =>
        url is { Length: > 0 and <= 512 } u && u[0] == '/' && (u.Length == 1 || (u[1] != '/' && u[1] != '\\'))
            && !u.Contains('\n', StringComparison.Ordinal) && !u.Contains('\r', StringComparison.Ordinal)
            ? u
            : "/account";

    private static class ExportJson
    {
        internal static readonly JsonSerializerOptions Options = new() { WriteIndented = true };
    }
}
