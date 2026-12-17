using System.Globalization;
using System.Net.Http.Headers;
using System.Security.Claims;
using System.Text.Json;
using Microsoft.AspNetCore.Authentication;
using Microsoft.AspNetCore.Authentication.Cookies;
using Microsoft.AspNetCore.Authentication.OAuth;
using Microsoft.Extensions.Options;
using Ssx3Web.Hub;

namespace Ssx3Web.Account;

/// <summary>
/// Round WB2 (WEB.md 3.6, D-WEB5): web sign-in. Discord's OAuth (scope <c>identify</c>, PKCE) through ASP.NET Core's
/// own OAuth handler, no third-party package; the hub decides who may sign in (by-discord: ok, banned, none). The
/// session is a cookie holding the hub account id, the rider name and the web roles, never the Discord id; it is
/// re-checked with the hub every few minutes, so a ban or a deletion ends it. Round WR (WEB.md 6.14): a Discord id with
/// no account goes on to the redeem page (<see cref="RedeemStore"/>), where the hub makes its account from an invite.
/// </summary>
public static class SiteAuth
{
    /// <summary>The cookie scheme (the session).</summary>
    public const string CookieScheme = CookieAuthenticationDefaults.AuthenticationScheme;

    /// <summary>The Discord scheme (the sign-in).</summary>
    public const string DiscordScheme = "Discord";

    /// <summary>The session cookie's name: <c>__Host-</c> (Secure, Path=/, no Domain).</summary>
    public const string CookieName = "__Host-ssx3web";

    /// <summary>Discord's callback, registered in the Discord application (Q-WEB3).</summary>
    public const string CallbackPath = "/signin-discord";

    /// <summary>Round DA: the hub's Discord callback (the game's device sign-in, HUB.md 34.1), on the site's own
    /// name; Caddy sends it to the hub.</summary>
    public const string GameCallbackPath = "/auth/discord/callback";

    /// <summary>Round DA: the query key a sign-in's return carries once it has been passed between this site's
    /// callback and the hub's (<c>relay=web</c> from here, <c>relay=hub</c> from the hub). A return is passed on
    /// once, never back.</summary>
    public const string RelayKey = "relay";

    /// <summary>The role every admin has; the root admin also has <see cref="RootRole"/>.</summary>
    public const string AdminRole = "admin";

    /// <summary>The root admin's role (Q-WEB6): fixed by the box's configuration, never changed from the web.</summary>
    public const string RootRole = "root";

    /// <summary>Round WB4: the policy of the pages marked "public*" in WEB.md 4: anyone once <c>Site:Public</c> is
    /// true, signed-in users until then.</summary>
    public const string ViewerPolicy = "viewer";

    /// <summary>When the session's sign-in happened (Unix seconds): the 7-day limit, later the step-up.</summary>
    public const string SignedInClaim = "ssx3:signed_in";

    /// <summary>When the hub last confirmed the account (Unix seconds).</summary>
    public const string CheckedClaim = "ssx3:checked";

    /// <summary>Round WB7c (ASVS V3.3.1): the session's id in web.db (<see cref="Data.SessionStore"/>).</summary>
    public const string SessionClaim = "ssx3:session";

    /// <summary>Round WB9 (Q-WEB15, ASVS V4.3.1): "true" when a staff member's Discord account had two-factor sign-in
    /// on when they signed in here (Discord's <c>mfa_enabled</c>, scope identify). Only staff and the root admin get
    /// it; the admin panel needs it (<see cref="Admin.StaffAccess"/>).</summary>
    public const string TwoFactorClaim = "ssx3:mfa";

    /// <summary>A player's session: idle this long ends it (sliding).</summary>
    public static readonly TimeSpan PlayerIdle = TimeSpan.FromHours(8);

    /// <summary>An admin's session: idle this long ends it (sliding).</summary>
    public static readonly TimeSpan AdminIdle = TimeSpan.FromHours(1);

    /// <summary>Any session ends this long after its sign-in.</summary>
    public static readonly TimeSpan MaxSession = TimeSpan.FromDays(7);

    private const string DeniedKey = "ssx3.denied";

    /// <summary>Round WR: the redeem page (WEB.md 6.14).</summary>
    public const string RedeemPath = "/redeem";

    private const string RedeemWhy = "redeem";

    /// <summary>The root admin's Discord id from <c>Site:RootAdminDiscordId</c> (digits), or null (Q-WEB6).</summary>
    public static string? RootAdmin(IConfiguration config) =>
        config["Site:RootAdminDiscordId"] is { Length: > 0 } r && r.All(char.IsAsciiDigit) ? r : null;

    /// <summary>When the user last signed in through Discord (step-up's clock: WEB.md 3.6), or null.</summary>
    public static DateTimeOffset? SignedInAt(this ClaimsPrincipal user) => Seconds(user, SignedInClaim);

    /// <summary>Round WB9: this sign-in's Discord account had two-factor sign-in on (staff only).</summary>
    public static bool HasTwoFactor(this ClaimsPrincipal user) => user.FindFirstValue(TwoFactorClaim) == "true";

    /// <summary>The account id of a signed-in user, or null.</summary>
    public static long? AccountId(this ClaimsPrincipal user) =>
        user.Identity?.IsAuthenticated == true
        && long.TryParse(user.FindFirstValue(ClaimTypes.NameIdentifier), NumberStyles.None,
            CultureInfo.InvariantCulture, out var id)
            ? id
            : null;

    /// <summary>Adds the cookie session and Discord sign-in (WEB.md 3.6).</summary>
    public static IServiceCollection AddSiteAuth(this IServiceCollection services, IConfiguration config,
        HubSecrets secrets)
    {
        var site = config.GetSection("Site");
        var rootAdmin = RootAdmin(config);
        var recheck = TimeSpan.FromSeconds(site.GetValue("RevalidateSeconds", 300.0));
        var authorize = config["Discord:AuthorizeUrl"] ?? "https://discord.com/oauth2/authorize";
        var api = (config["Discord:ApiUrl"] ?? "https://discord.com/api/v10").TrimEnd('/');

        services.AddCascadingAuthenticationState();
        // Round WB4 (WEB.md 4: "public" means signed-in only while Site:Public is false): the riders' and races'
        // pages need a sign-in until the site goes public (WB7).
        var sitePublic = SiteMode.From(config).Public;          // round WB7b: one reading of the switch
        services.AddAuthorization(options => options.AddPolicy(ViewerPolicy, policy =>
            policy.RequireAssertion(context => sitePublic || context.User.Identity?.IsAuthenticated == true)));
        services.AddAuthentication(CookieScheme)
            .AddCookie(CookieScheme, options =>
            {
                options.Cookie.Name = CookieName;
                options.Cookie.HttpOnly = true;
                options.Cookie.SecurePolicy = CookieSecurePolicy.Always;
                options.Cookie.SameSite = SameSiteMode.Lax;
                options.Cookie.Path = "/";
                options.ExpireTimeSpan = PlayerIdle;
                options.SlidingExpiration = true;
                options.LoginPath = "/signin";
                options.AccessDeniedPath = "/signin/denied/forbidden";
                options.ReturnUrlParameter = "returnUrl";
                options.Events.OnSigningIn = context =>
                {
                    // An admin's session is shorter; the sliding renewal keeps the span it starts with.
                    var now = context.Properties.IssuedUtc ?? TimeProvider.System.GetUtcNow();
                    context.Properties.IssuedUtc = now;
                    context.Properties.ExpiresUtc = now + (context.Principal?.IsInRole(AdminRole) == true
                        ? AdminIdle : PlayerIdle);
                    context.Properties.IsPersistent = true;
                    return Task.CompletedTask;
                };
                options.Events.OnValidatePrincipal = context => Revalidate(context, recheck);
                options.Events.OnRedirectToAccessDenied = context =>
                {
                    context.Response.Redirect(options.AccessDeniedPath);
                    return Task.CompletedTask;
                };
            })
            .AddOAuth(DiscordScheme, "Discord", options =>
            {
                // Without the Discord pair the handler still needs values; /signin then says sign-in is off.
                options.ClientId = secrets.DiscordClientId ?? "0";
                options.ClientSecret = secrets.DiscordClientSecret ?? "unset";
                options.AuthorizationEndpoint = authorize;
                options.TokenEndpoint = api + "/oauth2/token";
                options.UserInformationEndpoint = api + "/users/@me";
                options.CallbackPath = CallbackPath;
                options.AccessDeniedPath = "/signin/denied/cancelled";
                options.Scope.Clear();
                options.Scope.Add("identify");
                options.UsePkce = true;
                options.SaveTokens = false;
                options.SignInScheme = CookieScheme;
                options.CorrelationCookie.Name = "__Secure-ssx3web-signin.";
                options.Events.OnCreatingTicket = context => CreateTicket(context, rootAdmin);
                options.Events.OnTicketReceived = context =>
                {
                    if (context.Properties?.Items.TryGetValue(DeniedKey, out var why) == true)
                    {
                        // Round WR: no account yet: the redeem page (its ticket cookie is set).
                        context.Response.Redirect(why == RedeemWhy ? RedeemPath : "/signin/denied/" + why);
                        context.HandleResponse();
                    }
                    return Task.CompletedTask;
                };
                options.Events.OnRemoteFailure = context =>
                {
                    context.Response.Redirect("/signin/denied/failed");
                    context.HandleResponse();
                    return Task.CompletedTask;
                };
            });
        return services;
    }

    /// <summary>
    /// Round DA (WEB.md 3.6): Discord sends a sign-in its desktop app authorized (when the browser has no Discord
    /// session) to the application's first registered redirect, this site's <see cref="CallbackPath"/>, whatever
    /// redirect the request named. A game sign-in that lands here goes on to the hub's callback, which takes its
    /// code as if Discord had sent it there. It runs before authentication: the OAuth handler would refuse it.
    /// </summary>
    public static IApplicationBuilder UseGameSignInReturn(this IApplicationBuilder app) =>
        app.Use(async (context, next) =>
        {
            var states = context.RequestServices.GetRequiredService<IOptionsMonitor<OAuthOptions>>()
                .Get(DiscordScheme).StateDataFormat;
            if (GameReturn(context.Request, states) is { } target)
            {
                context.Response.Redirect(target);
                return;
            }
            await next(context);
        });

    /// <summary>
    /// Round DA: where a GET of <see cref="CallbackPath"/> goes instead of the OAuth handler: the hub's callback,
    /// with the query unchanged and <c>relay=web</c> added, when its state is not one of this site's (the handler
    /// refuses exactly those: "the oauth state was missing or invalid"). Null for this site's own sign-ins, a
    /// return with no state, and one already passed on.
    /// </summary>
    public static string? GameReturn(HttpRequest request, ISecureDataFormat<AuthenticationProperties> states)
    {
        if (!HttpMethods.IsGet(request.Method) || request.Path != CallbackPath
            || request.Query.ContainsKey(RelayKey))
        {
            return null;
        }
        var state = request.Query["state"];
        return state.Count == 1 && state[0] is { Length: > 0 } s && states.Unprotect(s) is null
            ? GameCallbackPath + request.QueryString.Add(RelayKey, "web")
            : null;
    }

    /// <summary>
    /// After Discord: its user's id, then the hub's verdict. Only <c>ok</c> signs in; the reason otherwise goes in
    /// the properties for <c>OnTicketReceived</c>, which sends the browser to the matching page. Round WR: <c>none</c>
    /// starts a pending redemption (the Discord id stays on the server; the browser gets its ticket) and goes on to
    /// the redeem page.
    /// </summary>
    private static async Task CreateTicket(OAuthCreatingTicketContext context, string? rootAdmin)
    {
        var cancel = context.HttpContext.RequestAborted;
        var (discordId, discordName, twoFactor) = await DiscordUserAsync(context, cancel);
        if (discordId is null)
        {
            Deny(context, "failed");
            return;
        }
        var hub = context.HttpContext.RequestServices.GetRequiredService<HubClient>();
        var lookup = await hub.GetByDiscordAsync(discordId, cancel);
        if (lookup is not { Outcome: HubOutcome.Ok, Value: { } verdict })
        {
            Deny(context, "unavailable");
            return;
        }
        if (verdict.Status == "none")
        {
            var redeems = context.HttpContext.RequestServices.GetRequiredService<RedeemStore>();
            if (redeems.Start(discordId, discordName, twoFactor) is not { } ticket)
            {
                Deny(context, "unavailable");          // too many waiting at once
                return;
            }
            context.HttpContext.Response.Cookies.Append(RedeemStore.CookieName, ticket,
                RedeemStore.Cookie(RedeemStore.Lifetime));
            Deny(context, RedeemWhy);
            return;
        }
        if (verdict.Status != "ok" || verdict.Id is not { } id)
        {
            Deny(context, verdict.Status == "banned" ? "banned" : "invite");
            return;
        }
        var account = await hub.GetAccountAsync(id, cancel);
        if (account is not { Outcome: HubOutcome.Ok, Value.Account: { } a })
        {
            Deny(context, "unavailable");
            return;
        }
        if (a.Banned)
        {
            Deny(context, "banned");
            return;
        }
        if (await PrincipalAsync(context.HttpContext.RequestServices, a, discordId, twoFactor, rootAdmin, cancel)
            is not { } principal)
        {
            Deny(context, "unavailable");              // web.db unwritable: no session it couldn't check later
            return;
        }
        context.Principal = principal;
    }

    /// <summary>
    /// The session's principal for the hub account <paramref name="a"/>, signed in through Discord as
    /// <paramref name="discordId"/> just now (Discord's return, and round WR's redeem page once the hub made the
    /// account): the claims, the admin role for the root admin or staff, and a new session in web.db. Null when
    /// web.db can't start the session.
    /// </summary>
    public static async Task<ClaimsPrincipal?> PrincipalAsync(IServiceProvider services, HubAccount a, string discordId,
        bool twoFactor, string? rootAdmin, CancellationToken cancel)
    {
        var now = TimeProvider.System.GetUtcNow().ToUnixTimeSeconds().ToString(CultureInfo.InvariantCulture);
        var claims = new List<Claim>
        {
            new(ClaimTypes.NameIdentifier, a.Id.ToString(CultureInfo.InvariantCulture)),
            new(ClaimTypes.Name, a.Name),
            new(SignedInClaim, now),
            new(CheckedClaim, now),
        };
        var staff = false;
        if (rootAdmin is not null && discordId == rootAdmin)
        {
            claims.Add(new Claim(ClaimTypes.Role, AdminRole));
            claims.Add(new Claim(ClaimTypes.Role, RootRole));
            staff = true;
        }
        else if (await IsStaffAsync(services, a.Id, cancel))
        {
            // Round WB3: staff get the admin session (1 hour idle). Only that: what they may do is read from web.db
            // at each page and each action, never from this role.
            claims.Add(new Claim(ClaimTypes.Role, AdminRole));
            staff = true;
        }
        if (staff && twoFactor)
        {
            claims.Add(new Claim(TwoFactorClaim, "true"));     // round WB9: noted for staff only
        }
        // Round WB7c: a new session in web.db at every sign-in (ASVS V3.2.1); signing out ends it on the server.
        try
        {
            var sessions = services.GetRequiredService<Data.SessionStore>();
            claims.Add(new Claim(SessionClaim, await sessions.StartAsync(a.Id, cancel)));
        }
        catch (Microsoft.Data.Sqlite.SqliteException)
        {
            return null;
        }
        return new ClaimsPrincipal(new ClaimsIdentity(claims, DiscordScheme, ClaimTypes.Name, ClaimTypes.Role));
    }

    private static async Task<bool> IsStaffAsync(IServiceProvider services, long id, CancellationToken cancel)
    {
        try
        {
            return await services.GetRequiredService<Data.StaffStore>().GetAsync(id, cancel) is not null;
        }
        catch (Microsoft.Data.Sqlite.SqliteException)
        {
            return false;                       // web.db unreadable: a player's session; the panel says no access
        }
    }

    /// <summary>Discord's user (/users/@me): its id, its name (round WR: for a new account; <c>global_name</c>, else
    /// <c>username</c>, printable, 40 characters, as the hub's own sign-in keeps it), and whether it has two-factor
    /// sign-in on (<c>mfa_enabled</c>; missing reads as off).</summary>
    private static async Task<(string? Id, string Name, bool TwoFactor)> DiscordUserAsync(
        OAuthCreatingTicketContext context, CancellationToken cancel)
    {
        using var request = new HttpRequestMessage(HttpMethod.Get, context.Options.UserInformationEndpoint);
        request.Headers.Authorization = new AuthenticationHeaderValue("Bearer", context.AccessToken);
        request.Headers.Accept.Add(new MediaTypeWithQualityHeaderValue("application/json"));
        try
        {
            using var response = await context.Backchannel.SendAsync(request, cancel);
            if (!response.IsSuccessStatusCode)
            {
                return (null, "", false);
            }
            using var user = JsonDocument.Parse(await response.Content.ReadAsStringAsync(cancel));
            var root = user.RootElement;
            var id = root.TryGetProperty("id", out var idValue) && idValue.ValueKind == JsonValueKind.String
                && idValue.GetString() is { Length: > 0 and <= 20 } value && value.All(char.IsAsciiDigit)
                ? value
                : null;
            var twoFactor = root.TryGetProperty("mfa_enabled", out var mfa) && mfa.ValueKind == JsonValueKind.True;
            var name = Text(root, "global_name") ?? Text(root, "username") ?? "";
            name = new string([.. name.Where(c => !char.IsControl(c) && !char.IsSurrogate(c))]);
            return (id, name.Length > 40 ? name[..40] : name, twoFactor);
        }
        catch (Exception e) when (e is HttpRequestException or JsonException or IOException)
        {
            return (null, "", false);
        }
    }

    private static string? Text(JsonElement root, string key) =>
        root.TryGetProperty(key, out var value) && value.ValueKind == JsonValueKind.String
        && value.GetString() is { Length: > 0 } text
            ? text
            : null;

    private static void Deny(OAuthCreatingTicketContext context, string why)
    {
        context.Properties.Items[DeniedKey] = why;
        context.Principal = new ClaimsPrincipal(new ClaimsIdentity());
    }

    /// <summary>
    /// Every request: the 7-day limit; every <paramref name="recheck"/>, the hub's word on the account (banned or
    /// deleted ends the session; a new rider name replaces the old). A hub that doesn't answer keeps the session and
    /// is asked again a minute later.
    /// </summary>
    private static async Task Revalidate(CookieValidatePrincipalContext context, TimeSpan recheck)
    {
        var user = context.Principal;
        var now = TimeProvider.System.GetUtcNow();
        if (user?.AccountId() is not { } id || Seconds(user, SignedInClaim) is not { } signedIn
            || now - signedIn > MaxSession)
        {
            await Reject(context);
            return;
        }
        // Round WB7c (ASVS V3.3.1): every request, the session must still be live in web.db: signed out ends it, and
        // a session from before this round (no id) signs in again. web.db unreadable: fail closed (V4.1.5).
        bool live;
        try
        {
            live = await context.HttpContext.RequestServices.GetRequiredService<Data.SessionStore>()
                .IsLiveAsync(user.FindFirstValue(SessionClaim), id, context.HttpContext.RequestAborted);
        }
        catch (Microsoft.Data.Sqlite.SqliteException)
        {
            live = false;
        }
        if (!live)
        {
            await Reject(context);
            return;
        }
        // Due when the last check is older than the interval, or stamped ahead of now: a clock stepped back (WSL does
        // it; so can a box's) must not put off a ban.
        if (Seconds(user, CheckedClaim) is { } checkedAt && now >= checkedAt && now - checkedAt < recheck)
        {
            return;
        }
        var hub = context.HttpContext.RequestServices.GetRequiredService<HubClient>();
        var reply = await hub.GetAccountAsync(id, context.HttpContext.RequestAborted);
        if (reply is { Outcome: HubOutcome.Ok, Value.Account: { } account })
        {
            if (account.Banned)
            {
                await Reject(context);
                return;
            }
            context.ReplacePrincipal(Stamp(user, now, account.Name));
            context.ShouldRenew = true;
            return;
        }
        if (reply is { Outcome: HubOutcome.Error, Status: 404 })
        {
            await Reject(context);
            return;
        }
        // Unreachable or an error: keep the session, and ask again in a minute rather than on every request.
        // (Never stamped ahead of now: with an interval under a minute, as in the tests, it asks again at the interval.)
        var retry = now - recheck + TimeSpan.FromMinutes(1);
        context.ReplacePrincipal(Stamp(user, retry < now ? retry : now, null));
        context.ShouldRenew = true;
    }

    private static ClaimsPrincipal Stamp(ClaimsPrincipal user, DateTimeOffset checkedAt, string? name)
    {
        var identity = new ClaimsIdentity(user.Claims.Where(c => c.Type != CheckedClaim
                && (name is null || c.Type != ClaimTypes.Name)),
            user.Identity?.AuthenticationType, ClaimTypes.Name, ClaimTypes.Role);
        identity.AddClaim(new Claim(CheckedClaim,
            checkedAt.ToUnixTimeSeconds().ToString(CultureInfo.InvariantCulture)));
        if (name is not null)
        {
            identity.AddClaim(new Claim(ClaimTypes.Name, name));
        }
        return new ClaimsPrincipal(identity);
    }

    private static DateTimeOffset? Seconds(ClaimsPrincipal user, string type) =>
        long.TryParse(user.FindFirstValue(type), NumberStyles.None, CultureInfo.InvariantCulture, out var s)
            ? DateTimeOffset.FromUnixTimeSeconds(s)
            : null;

    private static async Task Reject(CookieValidatePrincipalContext context)
    {
        context.RejectPrincipal();
        await context.HttpContext.SignOutAsync(CookieScheme);
    }
}
