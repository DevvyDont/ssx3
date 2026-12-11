// Round WB0 (WEB.md 3.4, 7): the SSX 3 Online website. Public pages render as static SSR; the admin panel
// (round WB3) runs Interactive Server. The hub stays the only authority (WEB.md 3.2): this process never reads the
// hub's files. Round WB1 (WEB.md 3.5 H2, 3.6, 3.8): the hub's internal API, its secret read once at start, and
// the site behind Caddy.
using Microsoft.AspNetCore.DataProtection;
using Microsoft.AspNetCore.HttpOverrides;
using Ssx3Web;
using Ssx3Web.Components;
using Ssx3Web.Hub;

var builder = WebApplication.CreateBuilder(args);

// The secrets, read once before anything else could touch standard input: on the box the unit hands
// /etc/ssx3/discord.env to it (WEB.md 3.6). Never from the environment.
var secrets = HubSecrets.Load(builder.Configuration["Hub:SecretSource"]);
builder.Services.AddSsx3Hub(builder.Configuration, secrets);
builder.Services.AddRazorComponents()
    .AddInteractiveServerComponents();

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
builder.Services.AddHsts(options => options.MaxAge = TimeSpan.FromDays(180));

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
app.UseSecurityHeaders();
app.UseDevelopmentOnlyPaths(app.Environment);
app.UseStatusCodePagesWithReExecute("/not-found", createScopeForStatusCodePages: true);
app.MapSiteEndpoints();
app.MapStaticAssets();
app.MapRazorComponents<App>()
    // Blazor sends its own frame-ancestors policy with compressed WebSockets; make it agree with ours (WEB.md 7).
    .AddInteractiveServerRenderMode(options => options.ContentSecurityFrameAncestorsPolicy = "'none'");

app.Run();
