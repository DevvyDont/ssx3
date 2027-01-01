using Microsoft.Net.Http.Headers;
using Ssx3Web.Account;

namespace Ssx3Web;

/// <summary>
/// Round WB0 (WEB.md 7, "Headers"): the app's security headers, on every response. HSTS is UseHsts's (Program.cs).
/// </summary>
internal static class SecurityHeaders
{
    /// <summary>
    /// The Content-Security-Policy. No inline scripts or styles: components style through classes only (a
    /// <c>style</c> attribute would be blocked), and Blazor's import map is not rendered. <c>base-uri 'self'</c>,
    /// not WEB.md's <c>'none'</c>: Blazor's <c>&lt;BasePath /&gt;</c> renders <c>&lt;base href="/"&gt;</c>.
    /// </summary>
    internal const string ContentSecurityPolicy =
        "default-src 'self'; script-src 'self'; style-src 'self'; img-src 'self' data:; font-src 'self'; "
        + "connect-src 'self'; form-action 'self' https://discord.com; frame-ancestors 'none'; base-uri 'self'; "
        + "object-src 'none'";

    internal const string PermissionsPolicy = "camera=(), microphone=(), geolocation=(), payment=(), usb=()";

    /// <summary>
    /// Not indexed until the site goes public (WB7, Q-WEB2), beside the robots meta and <c>/robots.txt</c>. The app
    /// sends it rather than relying on Caddy's site-wide header: on the box's Caddy (2.6.2) the Caddyfile's
    /// <c>header &gt;X-Robots-Tag</c> was never sent (WB1's deploy, 2026-12-11).
    /// </summary>
    internal const string RobotsTag = "noindex, nofollow, noarchive";

    /// <summary>Adds the headers before the rest of the pipeline runs; <paramref name="indexed"/> (round WB7b:
    /// Site:Public and Site:Indexing) drops the robots header.</summary>
    internal static IApplicationBuilder UseSecurityHeaders(this IApplicationBuilder app, bool indexed = false) =>
        app.Use((context, next) =>
        {
            var headers = context.Response.Headers;
            headers.ContentSecurityPolicy = ContentSecurityPolicy;
            headers["Referrer-Policy"] = "no-referrer";
            headers.XContentTypeOptions = "nosniff";
            headers.XFrameOptions = "DENY";
            headers["Permissions-Policy"] = PermissionsPolicy;
            headers["Cross-Origin-Opener-Policy"] = "same-origin";
            if (!indexed)
            {
                headers["X-Robots-Tag"] = RobotsTag;
            }
            return next(context);
        });

    /// <summary>
    /// Round WB2: a signed-in user's responses are <c>no-store</c> (their account page, devices and export never sit
    /// in a browser's or a proxy's cache), unless a file or a download sets its own Cache-Control. Round ACWEB: a page
    /// always, and before UseAuthentication, so its callback runs after the cookie's (the last one added runs first):
    /// a request that renews the session had the cookie handler's "no-cache,no-store" instead.
    /// </summary>
    internal static IApplicationBuilder UsePrivateNoStore(this IApplicationBuilder app) =>
        app.Use((context, next) =>
        {
            context.Response.OnStarting(() =>
            {
                var response = context.Response;
                if (context.User.AccountId() is not null && (!response.Headers.ContainsKey(HeaderNames.CacheControl)
                    || response.ContentType?.StartsWith("text/html", StringComparison.OrdinalIgnoreCase) == true))
                {
                    response.Headers.CacheControl = "no-store";
                }
                return Task.CompletedTask;
            });
            return next(context);
        });

    /// <summary>
    /// Round WB0 (WEB.md 8): <c>/dev/*</c> (the component gallery) exists in Development only; elsewhere it is 404.
    /// </summary>
    internal static IApplicationBuilder UseDevelopmentOnlyPaths(this IApplicationBuilder app, IHostEnvironment env)
    {
        if (env.IsDevelopment())
        {
            return app;
        }
        return app.Use((context, next) =>
        {
            if (context.Request.Path.StartsWithSegments("/dev", StringComparison.OrdinalIgnoreCase))
            {
                context.Response.StatusCode = StatusCodes.Status404NotFound;
                return Task.CompletedTask;
            }
            return next(context);
        });
    }
}
