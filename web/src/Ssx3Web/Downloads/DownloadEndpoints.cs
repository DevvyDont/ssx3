using Ssx3Web.Account;
using Ssx3Web.Data;

namespace Ssx3Web.Downloads;

/// <summary>
/// Round WB6b (WEB.md 4 "/get", Q-WEB7): <c>GET /get/download/{id}</c> streams the build in use to a signed-in rider
/// (anyone else goes to the sign-in), counted in web.db. Only the build /get shows: an older id is 404 (it may be
/// gone); ranges are honoured, so a broken download resumes.
/// </summary>
public static class DownloadEndpoints
{
    /// <summary>Maps the download.</summary>
    public static IEndpointRouteBuilder MapDownloads(this IEndpointRouteBuilder app)
    {
        app.MapGet("/get/download/{id}", async (string id, HttpContext context, ClientDownloads downloads,
            DownloadStore counts, ILoggerFactory logs, CancellationToken cancel) =>
        {
            if (context.User.AccountId() is not { } account)
            {
                return Results.Redirect("/signin?returnUrl=%2Fget");
            }
            if (downloads.Current() is not { } build || !string.Equals(build.Id, id, StringComparison.Ordinal))
            {
                return Results.NotFound();
            }
            try
            {
                if (!context.Request.Headers.ContainsKey("Range"))       // a resumed download isn't another one
                {
                    await counts.CountAsync(account, build.Id, cancel);
                }
            }
            catch (Microsoft.Data.Sqlite.SqliteException e)
            {
                logs.CreateLogger("Ssx3Web.Downloads").LogWarning("downloads: not counted ({Code})", e.SqliteErrorCode);
            }
            context.Response.Headers.CacheControl = "private, no-store";
            return Results.File(build.FullPath, "application/zip", build.FileName, enableRangeProcessing: true);
        }).RequireAuthorization();
        return app;
    }
}
