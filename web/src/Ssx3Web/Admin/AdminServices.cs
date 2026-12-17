using System.Security.Claims;
using Microsoft.AspNetCore.Components.Authorization;
using Microsoft.AspNetCore.Components.Server;
using Microsoft.Extensions.DependencyInjection.Extensions;
using Microsoft.Extensions.Options;
using Ssx3Web.Account;
using Ssx3Web.Data;
using Ssx3Web.Hub;

namespace Ssx3Web.Admin;

/// <summary>Round WB3 (WEB.md 3.7): the admin panel's services, web.db, and the circuits' guard.</summary>
public static partial class AdminServices
{
    /// <summary>
    /// web.db (<c>Site:DatabasePath</c>; without one, in memory with a warning: staff added then are lost at a
    /// restart), the staff and audit stores, the admin write path, and an authentication state that re-checks an open
    /// panel's user every minute.
    /// </summary>
    public static IServiceCollection AddSiteAdmin(this IServiceCollection services, IConfiguration config)
    {
        var site = config.GetSection("Site");
        services.Configure<AdminOptions>(options =>
        {
            options.StepUpWindow = TimeSpan.FromSeconds(site.GetValue("StepUpSeconds", 900.0));
            options.CircuitRecheck = TimeSpan.FromSeconds(site.GetValue("CircuitRecheckSeconds", 60.0));
            options.RootAdminDiscordId = site["RootAdminDiscordId"] is { Length: > 0 } r && r.All(char.IsAsciiDigit)
                ? r : null;
        });
        services.TryAddSingleton(TimeProvider.System);
        services.AddSingleton(new WebDb(site["DatabasePath"]));
        services.AddSingleton<StaffStore>();
        services.AddSingleton<AuditStore>();
        services.AddSingleton<ProfileStore>();      // round WB4: web.db's profile settings (Q-WEB9)
        services.AddSingleton<NewsStore>();         // round WB6a: web.db's news and patch notes (Q-WEB11)
        services.AddSingleton<DownloadStore>();     // round WB6b: web.db's download counts (Q-WEB7)
        services.AddSingleton<DeletionStore>();     // round WB7a: web.db's deletion requests (Q-WEB8)
        services.AddSingleton<WebExport>();         // round WB7a: web.db's part of a rider's data export
        services.AddSingleton<SessionStore>();      // round WB7c: the website's sign-ins (ASVS V3.3.1)
        services.AddSingleton<Ssx3Web.Downloads.ClientDownloads>();   // round WB6b: the zip /get serves
        services.AddSingleton<Ssx3Web.Downloads.GameReleases>();      // round PNV: built-in + downloaded releases
        services.AddSingleton<LinkStore>();         // round LW: the launcher's links and link requests
        services.AddSingleton<Ssx3Web.Account.RedeemStore>();     // round WR: invites redeemed here
        services.AddSingleton<Ssx3Web.Downloads.UpdateChannel>();     // round LW: the launcher's update channel
        services.AddSingleton<Ssx3Web.Downloads.LinkedAccounts>();    // round LW: a linked account's standing
        services.AddSingleton<StaffAccess>();
        services.AddSingleton<AdminActions>();
        services.AddScoped<AuthenticationStateProvider, SiteAuthenticationStateProvider>();
        return services;
    }

    /// <summary>Brings web.db up to date before the site answers; says so when it is in memory only.</summary>
    public static async Task UseWebDbAsync(this WebApplication app)
    {
        var db = app.Services.GetRequiredService<WebDb>();
        var found = await db.MigrateAsync();
        await app.Services.GetRequiredService<LinkStore>().PruneAsync();    // round LW: ended links past 30 days
        if (db.InMemory)
        {
            LogInMemory(app.Logger);
        }
        if (found != WebDb.LatestVersion)
        {
            LogMigrated(app.Logger, found, WebDb.LatestVersion);
        }
    }

    /// <summary>
    /// The circuits' endpoint (<c>/_blazor</c>) answers only the site's own origin: a WebSocket isn't covered by the
    /// SameSite cookie's rules alone, nor by CORS. Outside Development a circuit also needs a signed-in user: only
    /// the admin panel is interactive there.
    /// </summary>
    public static IApplicationBuilder UseCircuitGuard(this IApplicationBuilder app, IHostEnvironment env) =>
        app.Use((context, next) =>
        {
            var request = context.Request;
            if (!request.Path.StartsWithSegments("/_blazor", StringComparison.Ordinal))
            {
                return next(context);
            }
            if (request.Headers.Origin is { Count: > 0 } origin
                && !string.Equals(origin.ToString(), request.Scheme + "://" + request.Host.Value,
                    StringComparison.OrdinalIgnoreCase))
            {
                return Refuse(context, StatusCodes.Status403Forbidden);
            }
            var connects = request.Path.Value is "/_blazor" or "/_blazor/negotiate";
            if (connects && !env.IsDevelopment() && context.User.AccountId() is null)
            {
                return Refuse(context, StatusCodes.Status401Unauthorized);
            }
            return next(context);
        });

    /// <summary>A bare refusal: no error page (the re-executed page would be a POST, which antiforgery answers with
    /// 400, and a script reads this answer, not a person).</summary>
    private static Task Refuse(HttpContext context, int status)
    {
        if (context.Features.Get<Microsoft.AspNetCore.Diagnostics.IStatusCodePagesFeature>() is { } pages)
        {
            pages.Enabled = false;
        }
        context.Response.StatusCode = status;
        return Task.CompletedTask;
    }

    [LoggerMessage(Level = LogLevel.Warning,
        Message = "web.db: no Site:DatabasePath; staff and the audit log are in memory and lost at a restart")]
    private static partial void LogInMemory(ILogger log);

    [LoggerMessage(Level = LogLevel.Information, Message = "web.db: migrated from version {From} to {To}")]
    private static partial void LogMigrated(ILogger log, int from, int to);
}

/// <summary>
/// Round WB3 (WEB.md 3.6): the signed-in user, as static pages and the admin panel's circuits see it. A circuit
/// outlives the request that started it, so every minute it asks the hub again: a ban, a deleted account or the
/// 7-day limit signs the panel out (it shows the sign-in prompt). Staff changes need no check here: the panel reads
/// web.db at every load and every write.
/// </summary>
internal sealed class SiteAuthenticationStateProvider(ILoggerFactory logs, HubClient hub, TimeProvider time,
    IOptions<AdminOptions> options, SessionStore sessions) : RevalidatingServerAuthenticationStateProvider(logs)
{
    protected override TimeSpan RevalidationInterval => options.Value.CircuitRecheck;

    protected override async Task<bool> ValidateAuthenticationStateAsync(AuthenticationState state,
        CancellationToken cancel)
    {
        var user = state.User;
        if (user.AccountId() is not { } id)
        {
            return true;
        }
        if (user.SignedInAt() is not { } signedIn || time.GetUtcNow() - signedIn > SiteAuth.MaxSession)
        {
            return false;
        }
        // Round WB7c: signed out elsewhere (or the account deleted) ends the panel's circuit too.
        try
        {
            if (!await sessions.IsLiveAsync(user.FindFirst(SiteAuth.SessionClaim)?.Value, id, cancel))
            {
                return false;
            }
        }
        catch (Microsoft.Data.Sqlite.SqliteException)
        {
            return false;
        }
        var reply = await hub.GetAccountAsync(id, cancel);
        return reply switch
        {
            { Outcome: HubOutcome.Ok, Value.Account.Banned: true } => false,
            { Outcome: HubOutcome.Error, Status: 404 } => false,
            _ => true,
        };
    }
}
