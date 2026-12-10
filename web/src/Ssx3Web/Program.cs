// Round WB0 (WEB.md 3.4, 7): the SSX 3 Online website. Public pages render as static SSR; the admin panel
// (round WB3) runs Interactive Server. The hub stays the only authority (WEB.md 3.2): this process never reads the
// hub's files.
using Ssx3Web;
using Ssx3Web.Components;

var builder = WebApplication.CreateBuilder(args);

builder.Services.AddRazorComponents()
    .AddInteractiveServerComponents();

var app = builder.Build();

if (!app.Environment.IsDevelopment())
{
    app.UseExceptionHandler("/error", createScopeForErrors: true);
}
app.UseSecurityHeaders();
app.UseDevelopmentOnlyPaths(app.Environment);
app.UseStatusCodePagesWithReExecute("/not-found", createScopeForStatusCodePages: true);
app.MapStaticAssets();
app.MapRazorComponents<App>()
    // Blazor sends its own frame-ancestors policy with compressed WebSockets; make it agree with ours (WEB.md 7).
    .AddInteractiveServerRenderMode(options => options.ContentSecurityFrameAncestorsPolicy = "'none'");

app.Run();
