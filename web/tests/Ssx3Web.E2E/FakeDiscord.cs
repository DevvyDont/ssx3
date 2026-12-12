using System.Collections.Concurrent;
using System.Net;
using System.Security.Cryptography;
using System.Text;
using System.Text.Json;
using System.Web;

namespace Ssx3Web.E2E;

/// <summary>
/// Round WB2 (WEB.md 3.6): a stand-in for Discord's OAuth, enough for the site's sign-in: the authorize page
/// (it approves at once as the browser's <see cref="UserCookie"/> says, or refuses), the token exchange (the client's id and secret, and
/// PKCE's verifier against the challenge), and /users/@me. On a free loopback port; no real Discord is ever called.
/// </summary>
public sealed class FakeDiscord : IDisposable
{
    /// <summary>The client id the site must send.</summary>
    public const string ClientId = "123456789012345678";

    /// <summary>The client secret the site must send.</summary>
    public const string ClientSecret = "e2e-discord-client-secret";

    private readonly HttpListener listener = new();
    private readonly ConcurrentDictionary<string, (string User, string Challenge, string Redirect)> codes = new();
    private readonly ConcurrentDictionary<string, string> tokens = new();
    private readonly CancellationTokenSource stop = new();

    /// <summary>Starts it on <paramref name="port"/>.</summary>
    public FakeDiscord(int port)
    {
        BaseUrl = $"http://127.0.0.1:{port}";
        listener.Prefixes.Add(BaseUrl + "/");
        listener.Start();
        _ = Task.Run(LoopAsync);
    }

    /// <summary>Where it listens, without a trailing slash.</summary>
    public string BaseUrl { get; }

    /// <summary>The cookie (on /oauth2, so the site never gets it) naming the Discord user a browser context's
    /// authorize approves as; "-" or none refuses (access_denied). Per context, not shared: tests sign in at once.
    /// </summary>
    public const string UserCookie = "e2e_discord_user";

    /// <summary>Round WB9: a user cookie's id with this after it signs in without Discord two-factor.</summary>
    public const string NoTwoFactor = "-no2fa";

    /// <summary>The token exchanges whose PKCE verifier matched its challenge.</summary>
    public int PkceVerified => pkceVerified;

    /// <summary>What it refused, for a failure message.</summary>
    public ConcurrentQueue<string> Problems { get; } = new();

    private int pkceVerified;

    /// <inheritdoc />
    public void Dispose()
    {
        stop.Cancel();
        listener.Close();
        stop.Dispose();
    }

    private async Task LoopAsync()
    {
        while (!stop.IsCancellationRequested)
        {
            HttpListenerContext context;
            try
            {
                context = await listener.GetContextAsync();
            }
            catch (Exception e) when (e is HttpListenerException or ObjectDisposedException)
            {
                return;
            }
            try
            {
                await HandleAsync(context);
            }
            catch (Exception e)
            {
                Problems.Enqueue(e.ToString());
                context.Response.StatusCode = 500;
            }
            finally
            {
                context.Response.Close();
            }
        }
    }

    private async Task HandleAsync(HttpListenerContext context)
    {
        var request = context.Request;
        var path = request.Url!.AbsolutePath;
        if (request.HttpMethod == "GET" && path == "/oauth2/authorize")
        {
            var q = HttpUtility.ParseQueryString(request.Url.Query);
            var redirect = q["redirect_uri"] ?? "";
            if (q["client_id"] != ClientId || q["response_type"] != "code" || q["scope"] != "identify"
                || q["code_challenge_method"] != "S256" || string.IsNullOrEmpty(q["code_challenge"])
                || string.IsNullOrEmpty(q["state"]) || !redirect.EndsWith("/signin-discord", StringComparison.Ordinal))
            {
                Problems.Enqueue("authorize: " + request.Url.Query);
                context.Response.StatusCode = 400;
                return;
            }
            var state = Uri.EscapeDataString(q["state"]!);
            if (request.Cookies[UserCookie]?.Value is not { Length: > 0 } user || user == "-")
            {
                context.Response.Redirect($"{redirect}?error=access_denied&state={state}");
                return;
            }
            var code = "code-" + Guid.NewGuid().ToString("N");
            codes[code] = (user, q["code_challenge"]!, redirect);
            context.Response.Redirect($"{redirect}?code={code}&state={state}");
            return;
        }
        if (request.HttpMethod == "POST" && path == "/api/oauth2/token")
        {
            using var reader = new StreamReader(request.InputStream, Encoding.UTF8);
            var form = HttpUtility.ParseQueryString(await reader.ReadToEndAsync());
            var (id, secret) = Credentials(request, form);
            if (id != ClientId || secret != ClientSecret || form["grant_type"] != "authorization_code"
                || form["code"] is not { } code || !codes.TryRemove(code, out var grant)
                || form["redirect_uri"] != grant.Redirect)
            {
                Problems.Enqueue("token: refused");
                await JsonAsync(context, 400, new { error = "invalid_grant" });
                return;
            }
            var verifier = form["code_verifier"] ?? "";
            var challenge = Base64Url(SHA256.HashData(Encoding.ASCII.GetBytes(verifier)));
            if (challenge != grant.Challenge)
            {
                Problems.Enqueue("token: PKCE verifier doesn't match");
                await JsonAsync(context, 400, new { error = "invalid_grant" });
                return;
            }
            Interlocked.Increment(ref pkceVerified);
            var token = "tok-" + Guid.NewGuid().ToString("N");
            tokens[token] = grant.User;
            await JsonAsync(context, 200,
                new { access_token = token, token_type = "Bearer", expires_in = 604800, scope = "identify" });
            return;
        }
        if (request.HttpMethod == "GET" && path == "/api/users/@me")
        {
            var auth = request.Headers["Authorization"] ?? "";
            if (!auth.StartsWith("Bearer ", StringComparison.Ordinal) || !tokens.TryGetValue(auth[7..], out var user))
            {
                await JsonAsync(context, 401, new { message = "401: Unauthorized" });
                return;
            }
            // Round WB9: two-factor on, unless the user cookie's id ends in NoTwoFactor.
            var noTwoFactor = user.EndsWith(NoTwoFactor, StringComparison.Ordinal);
            await JsonAsync(context, 200, new
            {
                id = noTwoFactor ? user[..^NoTwoFactor.Length] : user, username = "fixture_user",
                global_name = "Fixture", mfa_enabled = !noTwoFactor,
            });
            return;
        }
        context.Response.StatusCode = 404;
    }

    private static (string? Id, string? Secret) Credentials(HttpListenerRequest request,
        System.Collections.Specialized.NameValueCollection form)
    {
        var auth = request.Headers["Authorization"];
        if (auth is not null && auth.StartsWith("Basic ", StringComparison.Ordinal))
        {
            var pair = Encoding.UTF8.GetString(Convert.FromBase64String(auth[6..])).Split(':', 2);
            return (Uri.UnescapeDataString(pair[0]), pair.Length > 1 ? Uri.UnescapeDataString(pair[1]) : null);
        }
        return (form["client_id"], form["client_secret"]);
    }

    private static async Task JsonAsync(HttpListenerContext context, int status, object body)
    {
        context.Response.StatusCode = status;
        context.Response.ContentType = "application/json";
        var bytes = JsonSerializer.SerializeToUtf8Bytes(body);
        await context.Response.OutputStream.WriteAsync(bytes);
    }

    private static string Base64Url(byte[] bytes) =>
        Convert.ToBase64String(bytes).TrimEnd('=').Replace('+', '-').Replace('/', '_');
}
