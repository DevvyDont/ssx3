using System.Net;
using Bunit;
using Bunit.TestDoubles;
using Microsoft.AspNetCore.Components;
using Microsoft.Extensions.Configuration;
using Microsoft.Extensions.DependencyInjection;
using Microsoft.Extensions.Logging.Abstractions;
using Microsoft.Extensions.Options;
using Ssx3Web.Admin;
using Ssx3Web.Data;
using Ssx3Web.Hub;

namespace Ssx3Web.Components.Tests;

/// <summary>
/// Round WB0: bUnit for the Hub components, rendered as static SSR renders them (no circuit, so no JS calls).
/// Round WB1: the pages' hub, unreachable until a test says otherwise (<see cref="UseHub"/>); it can hold its
/// answer back (<see cref="HoldHub"/>), as the real socket does, so a page renders once before the status arrives.
/// Round WB2: the hub can answer one path with its own reply (<see cref="UseHubPath"/>); the secrets carry a Discord
/// pair (sign-in on), and <see cref="Auth"/> signs a test's user in (signed out until it does). Round WB3: web.db in
/// memory (<see cref="Db"/>, migrated), the staff and audit stores and the admin write path, on the test's clock
/// (<see cref="Clock"/>).
/// </summary>
public abstract class HubTestContext : BunitContext
{
    private readonly Dictionary<string, string> paths = new(StringComparer.Ordinal);
    private readonly Dictionary<string, HttpStatusCode> statuses = new(StringComparer.Ordinal);
    private string? statusJson;
    private TaskCompletionSource? hold;
    private readonly List<SeenRequest> requests = [];

    /// <summary>A static renderer and loose JS interop.</summary>
    protected HubTestContext()
    {
        // Services first: the next two lines read from the container, which closes it to new services.
        var http = new HttpClient(new PageHubHandler(this)) { BaseAddress = HubConnection.BaseAddress };
        var secrets = HubSecrets.Parse("SSX3_INTERNAL_SECRET=" + FakeHub.Secret
            + "\nDISCORD_CLIENT_ID=123456789012345678\nDISCORD_CLIENT_SECRET=bunit-secret\n");
        var client = new HubClient(http, secrets, NullLogger<HubClient>.Instance);
        Services.AddSingleton(secrets);
        Services.AddSingleton(client);
        Services.AddSingleton(new HubStatusService(client, Options.Create(new HubOptions()), new FakeHub.StepTime()));
        Db.MigrateAsync().GetAwaiter().GetResult();
        Services.AddSingleton(Db);
        Services.AddSingleton<TimeProvider>(Clock);
        Services.AddSingleton<StaffStore>();
        Services.AddSingleton<AuditStore>();
        Services.AddSingleton<ProfileStore>();
        Services.AddSingleton<NewsStore>();
        Services.AddSingleton<DownloadStore>();
        Services.AddSingleton<DeletionStore>();
        Services.AddSingleton<SessionStore>();
        Services.AddSingleton<LinkStore>();         // round LW
        Services.AddSingleton(_ => new Ssx3Web.Account.RedeemStore(Clock, DataProtection, Configuration));  // WR
        Services.AddSingleton<WebExport>();
        Services.AddSingleton<Microsoft.Extensions.Configuration.IConfiguration>(Configuration);
        Services.AddSingleton<Ssx3Web.Downloads.ClientDownloads>();
        Services.AddSingleton<Ssx3Web.Downloads.GameReleases>();    // round PNV: built in, unless a test sets a folder
        Services.AddSingleton(new Ssx3Web.Shots.TrackShots(Configuration, Clock,
            NullLogger<Ssx3Web.Shots.TrackShots>.Instance));      // round WLB: no pictures unless a test sets a folder
        Services.AddSingleton<Microsoft.AspNetCore.OutputCaching.IOutputCacheStore>(CacheStore);
        Services.AddSingleton<StaffAccess>();
        Services.AddSingleton(Options.Create(new AdminOptions()));
        Services.AddSingleton<Microsoft.Extensions.Logging.ILogger<AdminActions>>(NullLogger<AdminActions>.Instance);
        Services.AddSingleton<AdminActions>();
        Auth = AddAuthorization();
        SetRendererInfo(new RendererInfo("Static", isInteractive: false));
        JSInterop.Mode = JSRuntimeMode.Loose;
    }

    /// <summary>The output cache (round WB7b): records the tags evicted.</summary>
    internal RecordingCache CacheStore { get; } = new();

    /// <summary>An output cache store that keeps nothing and records evictions.</summary>
    internal sealed class RecordingCache : Microsoft.AspNetCore.OutputCaching.IOutputCacheStore
    {
        private readonly List<string> evicted = [];

        /// <summary>The tags evicted, in order.</summary>
        public IReadOnlyList<string> Evicted { get { lock (evicted) { return [.. evicted]; } } }

        public ValueTask EvictByTagAsync(string tag, CancellationToken cancellationToken)
        {
            lock (evicted)
            {
                evicted.Add(tag);
            }
            return ValueTask.CompletedTask;
        }

        public ValueTask<byte[]?> GetAsync(string key, CancellationToken cancellationToken) => ValueTask.FromResult<byte[]?>(null);

        public ValueTask SetAsync(string key, byte[] value, string[]? tags, TimeSpan validFor, CancellationToken cancellationToken) =>
            ValueTask.CompletedTask;
    }

    /// <summary>The site's settings (round WB6b): empty; a test sets what it needs before it renders.</summary>
    protected Microsoft.Extensions.Configuration.IConfigurationRoot Configuration { get; } =
        new Microsoft.Extensions.Configuration.ConfigurationBuilder().AddInMemoryCollection().Build();

    /// <summary>The test's web.db, in memory.</summary>
    protected WebDb Db { get; } = new(null);

    /// <summary>Round WR: the test's data protection (the redeem page's invite cookie).</summary>
    internal Microsoft.AspNetCore.DataProtection.IDataProtectionProvider DataProtection { get; } =
        new Microsoft.AspNetCore.DataProtection.EphemeralDataProtectionProvider();

    /// <summary>The test's clock (the stores' and the admin path's).</summary>
    internal FakeHub.StepTime Clock { get; } = new();

    /// <summary>The test's signed-in user (bUnit's): signed out until the test signs one in.</summary>
    protected BunitAuthorizationContext Auth { get; }

    /// <summary>The hub answers every status read with <paramref name="json"/>. Call before rendering.</summary>
    protected void UseHub(string json) => statusJson = json;

    /// <summary>The hub answers <paramref name="path"/> (such as /i/v1/accounts/1001) with <paramref name="json"/>.
    /// Round WRP: a path with its query (/i/v1/records/race-ara1?page=1&amp;limit=3) answers that request only, ahead
    /// of the bare path.</summary>
    protected void UseHubPath(string path, string json) => paths[path] = json;

    /// <summary>The hub answers <paramref name="path"/> with <paramref name="status"/> and <paramref name="json"/> (such
    /// as a 404 for an account that is gone).</summary>
    protected void UseHubPath(string path, string json, HttpStatusCode status)
    {
        paths[path] = json;
        statuses[path] = status;
    }

    /// <summary>Signs in fixture account <paramref name="id"/> as <paramref name="name"/>, with
    /// <paramref name="roles"/>.</summary>
    protected void SignIn(long id, string name, params string[] roles) => SignIn(id, name, true, roles);

    /// <summary>Round WB9: as <see cref="SignIn(long, string, string[])"/>, with or without Discord two-factor on
    /// the sign-in (staff need it for the admin panel).</summary>
    protected void SignIn(long id, string name, bool twoFactor, params string[] roles)
    {
        // Roles before claims: in bUnit 2.15, SetRoles rebuilds the user without the claims set before it.
        Auth.SetAuthorized(name);
        Auth.SetRoles(roles);
        Auth.SetPolicies(Ssx3Web.Account.SiteAuth.ViewerPolicy);    // round WB4: signed in passes it (Site:Public off)
        var claims = new List<System.Security.Claims.Claim>
        {
            new(System.Security.Claims.ClaimTypes.NameIdentifier,
                id.ToString(System.Globalization.CultureInfo.InvariantCulture)),
        };
        if (twoFactor)
        {
            claims.Add(new(Ssx3Web.Account.SiteAuth.TwoFactorClaim, "true"));
        }
        Auth.SetClaims([.. claims]);
    }

    /// <summary>Round WB3c: as <see cref="SignIn"/>, signed in just now on the test's clock (step-up passes).
    /// </summary>
    protected void SignInFresh(long id, string name, params string[] roles)
    {
        Auth.SetAuthorized(name);
        Auth.SetRoles(roles);
        Auth.SetPolicies(Ssx3Web.Account.SiteAuth.ViewerPolicy);    // round WB4: signed in passes it (Site:Public off)
        Auth.SetClaims(
            new System.Security.Claims.Claim(System.Security.Claims.ClaimTypes.NameIdentifier,
                id.ToString(System.Globalization.CultureInfo.InvariantCulture)),
            new System.Security.Claims.Claim(Ssx3Web.Account.SiteAuth.SignedInClaim,
                Clock.GetUtcNow().ToUnixTimeSeconds().ToString(System.Globalization.CultureInfo.InvariantCulture)),
            new System.Security.Claims.Claim(Ssx3Web.Account.SiteAuth.TwoFactorClaim, "true"));
    }

    /// <inheritdoc />
    protected override void Dispose(bool disposing)
    {
        base.Dispose(disposing);
        if (disposing)
        {
            Db.Dispose();
        }
    }

    /// <summary>Round WB5a: a request the stand-in hub saw: its method, path and query, body and X-Reason.</summary>
    protected sealed record SeenRequest(string Method, string Path, string? Body, string? Reason);

    /// <summary>Round WB5a: every request the stand-in hub saw, in order.</summary>
    protected IReadOnlyList<SeenRequest> Requests
    {
        get
        {
            lock (requests)
            {
                return [.. requests];
            }
        }
    }

    /// <summary>Round WB5a: the page's address before rendering (<paramref name="relative"/>, such as
    /// "leaderboards?type=bigair"), for its query parameters.</summary>
    protected void NavigateTo(string relative) =>
        Services.GetRequiredService<Microsoft.AspNetCore.Components.NavigationManager>()
            .NavigateTo("http://localhost/" + relative);

    /// <summary>The hub holds its answers until <see cref="ReleaseHub"/>.</summary>
    protected void HoldHub() => hold = new TaskCompletionSource(TaskCreationOptions.RunContinuationsAsynchronously);

    /// <summary>The held answers go out.</summary>
    protected void ReleaseHub() => hold?.TrySetResult();

    private sealed class PageHubHandler(HubTestContext test) : HttpMessageHandler
    {
        protected override async Task<HttpResponseMessage> SendAsync(HttpRequestMessage request,
            CancellationToken cancel)
        {
            var body = request.Content is null ? null : await request.Content.ReadAsStringAsync(cancel);
            lock (test.requests)
            {
                test.requests.Add(new SeenRequest(request.Method.Method, request.RequestUri!.PathAndQuery, body,
                    request.Headers.TryGetValues("X-Reason", out var why) ? Uri.UnescapeDataString(why.Single()) : null));
            }
            if (test.hold is { } wait)
            {
                await wait.Task.WaitAsync(cancel);
            }
            var key = test.paths.ContainsKey(request.RequestUri!.PathAndQuery) ? request.RequestUri.PathAndQuery
                : request.RequestUri.AbsolutePath;
            if (test.paths.TryGetValue(key, out var reply))
            {
                return FakeHub.Json(test.statuses.GetValueOrDefault(key, HttpStatusCode.OK), reply);
            }
            return test.statusJson is { } json
                ? FakeHub.Json(HttpStatusCode.OK, json)
                : throw new HttpRequestException("no hub in this test");
        }
    }
}
