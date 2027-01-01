// Round WB0 (WEB.md 3.4, 7): the SSX3+ website. Public pages render as static SSR; the admin panel
// (round WB3) runs Interactive Server. The hub stays the only authority (WEB.md 3.2): this process never reads the
// hub's files. Round WB1 (WEB.md 3.5 H2, 3.6, 3.8): the hub's internal API, its secret read once at start, and
// the site behind Caddy. Round WB2 (WEB.md 3.6): Discord sign-in and the session cookie. Round WB3 (WEB.md 3.7):
// web.db, staff and their permissions, the audit log, and the admin panel's circuits.
using System.Threading.RateLimiting;
using Microsoft.AspNetCore.DataProtection;
using Microsoft.AspNetCore.HttpOverrides;
using Ssx3Web;
using Ssx3Web.Account;
using Ssx3Web.Admin;
using Ssx3Web.Components;
using Ssx3Web.Downloads;
using Ssx3Web.Hub;
using Ssx3Web.Shots;

var builder = WebApplication.CreateBuilder(args);

// The secrets, read once before anything else could touch standard input: on the box the unit hands
// /etc/ssx3/discord.env to it (WEB.md 3.6). Never from the environment.
var secrets = HubSecrets.Load(builder.Configuration["Hub:SecretSource"]);
builder.Services.AddSsx3Hub(builder.Configuration, secrets);
builder.Services.AddRazorComponents()
    .AddInteractiveServerComponents(options =>
    {
        // A small box: few circuits kept after a disconnect, and not for long (WEB.md 3.8's memory budget).
        options.DisconnectedCircuitMaxRetained = 20;
        options.DisconnectedCircuitRetentionPeriod = TimeSpan.FromMinutes(1);
        options.DetailedErrors = builder.Environment.IsDevelopment();
    });
builder.Services.AddSiteAuth(builder.Configuration, secrets);
builder.Services.AddSiteAdmin(builder.Configuration);
// Round WB7b (WEB.md 4): how public the site is, and the public pages' output cache (anonymous answers only).
var siteMode = SiteMode.From(builder.Configuration);
builder.Services.AddSingleton(siteMode);
builder.Services.AddSiteCache();
builder.Services.AddSingleton<TrackShots>();     // round WLB: the box's track pictures (Site:ShotsPath)

// Sign-in is rate-limited per caller (WEB.md 7): its pages, Discord's callback (a sign-in is 3-4 requests). Nothing
// else is limited here.
var signInPerMinute = builder.Configuration.GetValue("Site:SignInPerMinute", 30);
var pageBurst = SiteLimits.Read(builder.Configuration, "Site:RequestBurst", 120);
var pagesPerSecond = SiteLimits.Read(builder.Configuration, "Site:RequestsPerSecond", 3);
var launcherPerMinute = SiteLimits.Read(builder.Configuration, "Site:LinkPerMinute", 60);
builder.Services.AddRateLimiter(options =>
{
    options.RejectionStatusCode = StatusCodes.Status429TooManyRequests;
    options.GlobalLimiter = PartitionedRateLimiter.Create<HttpContext, string>(context =>
        context.Request.Path.StartsWithSegments("/signin") || context.Request.Path.StartsWithSegments(
            SiteAuth.CallbackPath)
            ? RateLimitPartition.GetFixedWindowLimiter(SiteLimits.Caller(context),
                _ => new FixedWindowRateLimiterOptions
                {
                    PermitLimit = signInPerMinute,
                    Window = TimeSpan.FromMinutes(1),
                })
            : RateLimitPartition.GetNoLimiter("-"));
    // Round WB7c (ASVS V11.1.4): pages and endpoints (not the static files) per caller (an IPv6 caller by its /64:
    // SiteLimits.Caller; the sign-in limit too), a token bucket:
    // Site:RequestBurst at once, then Site:RequestsPerSecond. In memory only; nothing writes an address down.
    options.AddPolicy(SiteLimits.Pages, context => RateLimitPartition.GetTokenBucketLimiter(
        SiteLimits.Caller(context), _ => new TokenBucketRateLimiterOptions
        {
            TokenLimit = pageBurst,
            TokensPerPeriod = pagesPerSecond,
            ReplenishmentPeriod = TimeSpan.FromSeconds(1),
            QueueLimit = 0,
            AutoReplenishment = true,
        }));
    // Round LW (the launcher's DESIGN.md 2.4): the launcher's endpoints (linking, the update channel), a fixed window
    // per caller as the sign-in's: a launcher polls every 5 s while it waits for the rider, so a minute's window
    // leaves room for a few launchers behind one address.
    options.AddPolicy(LauncherEndpoints.Policy, context => RateLimitPartition.GetFixedWindowLimiter(
        SiteLimits.Caller(context), _ => new FixedWindowRateLimiterOptions
        {
            PermitLimit = launcherPerMinute,
            Window = TimeSpan.FromMinutes(1),
        }));
});

// No Server header: Caddy sends its own, and the site's stack is nobody's business (WB1's deploy).
builder.WebHost.ConfigureKestrel(kestrel => kestrel.AddServerHeader = false);

// Data Protection's keys (antiforgery, later the session cookie) live in the data folder on the box (WEB.md 7);
// without one, ASP.NET Core's default applies (the user's profile, else memory: a development machine).
var protection = builder.Services.AddDataProtection().SetApplicationName("ssx3web");
if (builder.Configuration["DataProtection:KeysPath"] is { Length: > 0 } keys)
{
    protection.PersistKeysToFileSystem(new DirectoryInfo(keys));
}

// Caddy, on the same box, forwards the scheme and the caller; only a loopback proxy is believed (the default).
builder.Services.Configure<ForwardedHeadersOptions>(options =>
    options.ForwardedHeaders = ForwardedHeaders.XForwardedFor | ForwardedHeaders.XForwardedProto);
builder.Services.AddHsts(options =>
{
    options.MaxAge = TimeSpan.FromDays(180);
    options.IncludeSubDomains = true;   // round WB7c (ASVS V14.4.5): the site's own name has no subdomains of its own
});

var app = builder.Build();

if (secrets.Problem is not null)
{
    SiteLog.NoSecret(app.Logger, secrets.Problem);
}
app.UseForwardedHeaders();
if (!app.Environment.IsDevelopment())
{
    app.UseExceptionHandler("/error", createScopeForErrors: true);
    app.UseHsts();
}
app.UseSecurityHeaders(siteMode.Indexed);
app.UseDevelopmentOnlyPaths(app.Environment);
app.UseStatusCodePagesWithReExecute("/not-found", createScopeForStatusCodePages: true);
app.UseRateLimiter();
app.UseGameSignInReturn();         // round DA: a game sign-in Discord's app sent here goes on to the hub
app.UsePrivateNoStore();           // round ACWEB: before the authentication, whose cookie handler writes its own
app.UseAuthentication();
app.UseCircuitGuard(app.Environment);
app.UseAuthorization();
if (SiteCache.Enabled(app.Configuration))
{
    app.UseOutputCache();           // round WB7b: after authentication, which tells who is signed in
}
app.MapSiteEndpoints();
app.MapTrackShots();                // round WLB: /shots/{set}/{file}, a page's images (not rate-limited)
var limited = app.MapGroup("").RequireRateLimiting(SiteLimits.Pages);   // round WB7c: per caller
limited.MapAccountEndpoints();
limited.MapDownloads();             // round WB6b: /get/download/{id}
app.MapGroup("").RequireRateLimiting(LauncherEndpoints.Policy).MapLauncher();  // round LW: /get/link, /get/update
app.MapStaticAssets();
app.MapRazorComponents<App>()
    // Blazor sends its own frame-ancestors policy with compressed WebSockets; make it agree with ours (WEB.md 7).
    .AddInteractiveServerRenderMode(options => options.ContentSecurityFrameAncestorsPolicy = "'none'")
    .RequireRateLimiting(SiteLimits.Pages);

await app.UseWebDbAsync();
await app.RunAsync();
