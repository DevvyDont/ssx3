namespace Ssx3Web;

/// <summary>
/// Round WB0 (WEB.md 7, "Headers"): the app's security headers, on every response. Caddy keeps HSTS.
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

    /// <summary>Adds the headers before the rest of the pipeline runs.</summary>
    internal static IApplicationBuilder UseSecurityHeaders(this IApplicationBuilder app) =>
        app.Use((context, next) =>
        {
            var headers = context.Response.Headers;
            headers.ContentSecurityPolicy = ContentSecurityPolicy;
            headers["Referrer-Policy"] = "no-referrer";
            headers.XContentTypeOptions = "nosniff";
            headers.XFrameOptions = "DENY";
            headers["Permissions-Policy"] = PermissionsPolicy;
            headers["Cross-Origin-Opener-Policy"] = "same-origin";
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
