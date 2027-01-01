using Microsoft.AspNetCore.OutputCaching;
using Microsoft.Extensions.Primitives;
using Microsoft.Net.Http.Headers;
using Ssx3Web.Account;

namespace Ssx3Web;

/// <summary>
/// Round WB7b (WEB.md 4's Cache column, 3.4): the public pages' output cache, for anonymous answers only (what a
/// signed-in rider sees has their name in it, and is <c>no-store</c>). Each page names its policy with
/// <c>[OutputCache(PolicyName = ...)]</c>; a page without one is never cached. While <c>Site:Public</c> is off, only
/// home, status and the legal pages answer anyone signed out, so only they are ever stored. The pages that show the
/// hub's data carry the <see cref="HubTag"/>, evicted after every admin write to the hub and a rider's profile setting;
/// news pages carry <see cref="NewsTag"/>, evicted after every news change.
/// </summary>
public static class SiteCache
{
    /// <summary>The policies, as section 4's table times them.</summary>
    public const string Home = "home", Status = "status", News = "news", Leaderboards = "leaderboards",
        Board = "board", Rider = "rider", Race = "race", Legal = "legal", Ranked = "ranked",
        RiderAchievements = "rider-achievements";

    /// <summary>The tags.</summary>
    public const string HubTag = "hub", NewsTag = "news";

    /// <summary>Registers the cache and its policies.</summary>
    /// <summary>Round WB7c: the request's item that marks a hub fault (<see cref="HubFaultMarker"/>).</summary>
    internal const string HubFaultKey = "ssx3:hub-fault";

    /// <summary>Round RP4: the request's item that keeps its page out of the cache (<see cref="DontStore"/>).</summary>
    internal const string DontStoreKey = "ssx3:dont-store";

    /// <summary>Round RP4: keeps this request's page out of the output cache: it shows something about to change (a
    /// race page whose replay is still saving would have kept its missing code a day).</summary>
    public static void DontStore(HttpContext? context)
    {
        if (context is not null)
        {
            context.Items[DontStoreKey] = true;
        }
    }

    public static IServiceCollection AddSiteCache(this IServiceCollection services) =>
        services.AddHttpContextAccessor()
            .AddSingleton<Ssx3Web.Hub.IHubFaultSink, HubFaultMarker>()
            .AddOutputCache(options =>
        {
            options.SizeLimit = 64 * 1024 * 1024;           // the box gives the site 400 MiB
            options.MaximumBodySize = 2 * 1024 * 1024;
            options.AddPolicy(Home, new PagePolicy(TimeSpan.FromSeconds(30), [], HubTag, NewsTag));
            options.AddPolicy(Status, new PagePolicy(TimeSpan.FromSeconds(15), [], HubTag));
            options.AddPolicy(News, new PagePolicy(TimeSpan.FromMinutes(10), ["kind", "page"], NewsTag));
            options.AddPolicy(Leaderboards, new PagePolicy(TimeSpan.FromMinutes(5), ["game", "peak", "type", "epoch"], HubTag));
            options.AddPolicy(Board, new PagePolicy(TimeSpan.FromSeconds(60), ["page", "epoch", "game", "peak", "type"],
                HubTag));            // round WRP: the index's filters, for the page's way back
            options.AddPolicy(Rider, new PagePolicy(TimeSpan.FromMinutes(2), ["season", "sort"], HubTag));   // R4: query
            options.AddPolicy(RiderAchievements, new PagePolicy(TimeSpan.FromMinutes(2), ["group"], HubTag));   // ACWEB
            options.AddPolicy(Ranked, new PagePolicy(TimeSpan.FromSeconds(60), ["season", "page"], HubTag)); // R4
            options.AddPolicy(Race, new PagePolicy(TimeSpan.FromHours(24), ["view"], HubTag));
            options.AddPolicy(Legal, new PagePolicy(TimeSpan.FromHours(24), []));
        });

    /// <summary>Whether the cache is on: <c>Site:OutputCache</c>, on unless "false" (the E2E tests' private site
    /// turns it off, as they turn off the hub status cache, to see hub changes at once).</summary>
    public static bool Enabled(IConfiguration configuration) =>
        !string.Equals(configuration["Site:OutputCache"], "false", StringComparison.OrdinalIgnoreCase);

    /// <summary>Drops every cached page that shows the hub's data.</summary>
    public static Task EvictHubAsync(this IOutputCacheStore store, CancellationToken cancel = default) =>
        store.EvictByTagAsync(HubTag, cancel).AsTask();

    /// <summary>
    /// One page's policy: lookups and storage only for a GET or HEAD from someone signed out (no session cookie, not
    /// even an expired one: that browser may be signing in), only a 200 without a Set-Cookie is stored, and the
    /// cache varies by the page's own query keys only (made-up keys can't bypass it to reach the hub).
    /// </summary>
    private sealed class PagePolicy(TimeSpan expire, string[] queryKeys, params string[] tags) : IOutputCachePolicy
    {
        public ValueTask CacheRequestAsync(OutputCacheContext context, CancellationToken cancellation)
        {
            var http = context.HttpContext;
            var request = http.Request;
            var anonymous = http.User.Identity?.IsAuthenticated != true
                && !request.Headers.ContainsKey(HeaderNames.Authorization)
                && !request.Cookies.ContainsKey(SiteAuth.CookieName);
            var attempt = anonymous && (HttpMethods.IsGet(request.Method) || HttpMethods.IsHead(request.Method));
            context.EnableOutputCaching = true;
            context.AllowCacheLookup = attempt;
            context.AllowCacheStorage = attempt;
            context.AllowLocking = true;
            context.ResponseExpirationTimeSpan = expire;
            context.CacheVaryByRules.QueryKeys = new StringValues(queryKeys);
            foreach (var tag in tags)
            {
                context.Tags.Add(tag);
            }
            return ValueTask.CompletedTask;
        }

        /// <summary>Round WN (WEB.md 6.17): a page served from the cache gets its <c>blazor-enhanced-nav</c> header
        /// back as the page sent it. The cache returns the value as "Allow" (its entry formatter stores common
        /// header strings through a case-blind table, and the header name Allow is one), and blazor.web.js takes only
        /// "allow": anything else makes an enhanced navigation fall back to a full load, and with a fragment in the
        /// link (a board's "All leaderboards") that fallback looped until the rate limit answered.</summary>
        public ValueTask ServeFromCacheAsync(OutputCacheContext context, CancellationToken cancellation)
        {
            context.HttpContext.Response.OnStarting(RestoreEnhancedNav, context.HttpContext.Response);
            return ValueTask.CompletedTask;
        }

        /// <summary>The header blazor.web.js reads, and the only value it accepts.</summary>
        private const string EnhancedNav = "blazor-enhanced-nav", EnhancedNavAllow = "allow";

        /// <summary>Puts back "allow" where the cached answer says it in another case.</summary>
        private static Task RestoreEnhancedNav(object state)
        {
            var headers = ((HttpResponse)state).Headers;
            if (headers.TryGetValue(EnhancedNav, out var value) && value.Count == 1
                && string.Equals(value[0], EnhancedNavAllow, StringComparison.OrdinalIgnoreCase))
            {
                headers[EnhancedNav] = EnhancedNavAllow;
            }
            return Task.CompletedTask;
        }

        public ValueTask ServeResponseAsync(OutputCacheContext context, CancellationToken cancellation)
        {
            var response = context.HttpContext.Response;
            if (response.StatusCode != StatusCodes.Status200OK || !StringValues.IsNullOrEmpty(response.Headers.SetCookie)
                || context.HttpContext.Items.ContainsKey(HubFaultKey)
                || context.HttpContext.Items.ContainsKey(DontStoreKey))
            {
                context.AllowCacheStorage = false;      // round WB7c: nor a page that says the hub didn't answer (RP4:
            }                                           // nor one that asked not to be kept)
            return ValueTask.CompletedTask;
        }
    }
}

/// <summary>
/// Round WB7c: marks the current request when the hub didn't answer one of its reads, so a page that says
/// "couldn't be read" or "Unreachable" is never stored by the output cache (a race page would have kept it a day).
/// </summary>
internal sealed class HubFaultMarker(IHttpContextAccessor accessor) : Ssx3Web.Hub.IHubFaultSink
{
    public void Faulted()
    {
        if (accessor.HttpContext is { } context)
        {
            context.Items[SiteCache.HubFaultKey] = true;
        }
    }
}

/// <summary>
/// Round WB7b: how public the site is. <c>Site:Public</c> (WEB.md 4: the public* pages without a sign-in) and
/// <c>Site:Indexing</c> (search engines may index it: no <c>noindex</c> anywhere, a robots.txt that allows the public
/// pages), which counts only when the site is public. Both off unless "true".
/// </summary>
public sealed record SiteMode(bool Public, bool Indexed)
{
    /// <summary>From the site's settings.</summary>
    public static SiteMode From(IConfiguration configuration)
    {
        var site = configuration.GetSection("Site");
        var open = string.Equals(site["Public"], "true", StringComparison.OrdinalIgnoreCase);
        return new SiteMode(open, open && string.Equals(site["Indexing"], "true", StringComparison.OrdinalIgnoreCase));
    }
}
