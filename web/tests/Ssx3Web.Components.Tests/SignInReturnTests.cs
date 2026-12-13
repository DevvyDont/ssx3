using Microsoft.AspNetCore.Authentication;
using Microsoft.AspNetCore.DataProtection;
using Microsoft.AspNetCore.Http;
using Ssx3Web.Account;
using Xunit;

namespace Ssx3Web.Components.Tests;

/// <summary>
/// Round DA (WEB.md 3.6): Discord's desktop app sends every sign-in to the first registered redirect, this site's
/// <c>/signin-discord</c>. A return whose state isn't this site's goes on to the hub's callback, query unchanged,
/// <c>relay=web</c> added; this site's own sign-ins, and a return the hub already passed here, stay.
/// </summary>
public sealed class SignInReturnTests
{
    private const string HubState = "Hb3_state-from-token_urlsafe24Ab";
    private const string Iss = "iss=https%3A%2F%2Fdiscord.com";

    private static readonly PropertiesDataFormat States =
        new(new EphemeralDataProtectionProvider().CreateProtector("Ssx3Web.Tests.SignInReturn"));

    private static HttpRequest Request(string query, string path = SiteAuth.CallbackPath, string method = "GET")
    {
        var context = new DefaultHttpContext();
        context.Request.Method = method;
        context.Request.Path = path;
        context.Request.QueryString = new QueryString(query);
        return context.Request;
    }

    [Fact]
    public void A_game_sign_in_sent_here_goes_to_the_hub_with_its_query()
    {
        Assert.Equal($"/auth/discord/callback?code=c0de&state={HubState}&{Iss}&relay=web",
            SiteAuth.GameReturn(Request($"?code=c0de&state={HubState}&{Iss}"), States));
    }

    [Fact]
    public void A_game_sign_in_cancelled_in_the_app_goes_to_the_hub_too()
    {
        Assert.Equal($"/auth/discord/callback?error=access_denied&state={HubState}&relay=web",
            SiteAuth.GameReturn(Request($"?error=access_denied&state={HubState}"), States));
    }

    [Fact]
    public void The_sites_own_sign_in_stays_here()
    {
        var state = Uri.EscapeDataString(States.Protect(new AuthenticationProperties { RedirectUri = "/get" }));
        Assert.Null(SiteAuth.GameReturn(Request($"?code=c0de&state={state}&{Iss}"), States));
        Assert.Null(SiteAuth.GameReturn(Request($"?error=access_denied&state={state}"), States));
    }

    [Theory]
    [InlineData("?code=c0de&state=" + HubState + "&relay=hub")]     // passed here by the hub: never back
    [InlineData("?code=c0de&state=" + HubState + "&relay=web")]
    [InlineData("?code=c0de")]                                      // no state: the handler's own failure
    [InlineData("?code=c0de&state=")]
    [InlineData("?code=c0de&state=a&state=b")]
    public void These_returns_stay_here(string query)
    {
        Assert.Null(SiteAuth.GameReturn(Request(query), States));
    }

    [Fact]
    public void Only_a_get_of_the_callback_is_looked_at()
    {
        var query = $"?code=c0de&state={HubState}";
        Assert.Null(SiteAuth.GameReturn(Request(query, method: "POST"), States));
        Assert.Null(SiteAuth.GameReturn(Request(query, path: "/signin"), States));
        Assert.NotNull(SiteAuth.GameReturn(Request(query, path: "/SIGNIN-DISCORD"), States));   // as the handler
    }
}
