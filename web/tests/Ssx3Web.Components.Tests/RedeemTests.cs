using System.Net;
using Bunit;
using Microsoft.AspNetCore.Components;
using Microsoft.AspNetCore.Http;
using Microsoft.Extensions.DependencyInjection;
using Ssx3Web.Account;
using Ssx3Web.Components.Pages.Account;
using Ssx3Web.Components.Pages.Get;
using Ssx3Web.Hub;
using Xunit;
using static Ssx3Web.Components.Tests.FakeHub;

namespace Ssx3Web.Components.Tests;

/// <summary>
/// Round WR (WEB.md 6.14): an account made on the website. The pending redemptions (tickets, their time, their tries,
/// the per-caller limit), the invite link's encrypted code, the code as typed, the client's redeem call (its body and
/// its actor 0), the redeem page's states as static SSR renders them (sign in first, the form with the Discord name
/// and the saved code, an expired sign-in, signed in already, an invite link dropped from the address), and /get
/// public with the download for the signed-in only.
/// </summary>
public sealed class RedeemTests : HubTestContext
{
    private static CancellationToken Cancel => Xunit.TestContext.Current.CancellationToken;

    private RedeemStore Store => Services.GetRequiredService<RedeemStore>();

    /// <summary>A request as the page sees it, with these cookies.</summary>
    private static DefaultHttpContext Http(params (string Name, string Value)[] cookies)
    {
        var context = new DefaultHttpContext();
        context.Request.Method = "GET";
        if (cookies.Length > 0)
        {
            context.Request.Headers.Cookie = string.Join("; ", cookies.Select(c => $"{c.Name}={c.Value}"));
        }
        return context;
    }

    private IRenderedComponent<RedeemPage> Page(HttpContext http) =>
        Render<RedeemPage>(p => p.AddCascadingValue(http));

    [Theory]
    [InlineData("abcde-fghjk", "ABCDE-FGHJK")]
    [InlineData("ABCDEFGHJK", "ABCDE-FGHJK")]
    [InlineData(" ab cde fghjk ", "ABCDE-FGHJK")]
    [InlineData("ABCDE-FGHJ", null)]
    [InlineData("ABCDE-FGHJKL", null)]
    [InlineData("ABCDE_FGHJK", null)]
    [InlineData("\u00C4BCDE-FGHJK", null)]
    [InlineData("", null)]
    [InlineData(null, null)]
    public void A_code_reads_as_typed_in_any_case_with_or_without_the_dash(string? typed, string? code) =>
        Assert.Equal(code, RedeemStore.NormalizeCode(typed));

    [Fact]
    public void A_pending_redemption_waits_ten_minutes_with_its_tries()
    {
        var ticket = Store.Start("200000000000000001", "Tester", twoFactor: false)!;
        Assert.True(ticket.Length >= 20);
        var pending = Store.Get(ticket)!;
        Assert.Equal(("200000000000000001", "Tester", false),
            (pending.DiscordId, pending.DiscordName, pending.TwoFactor));
        Assert.Null(Store.Get("not-a-ticket"));
        Assert.Null(Store.Get(null));
        Assert.All(Enumerable.Range(0, RedeemStore.TriesPerTicket), _ => Assert.True(Store.TakeTry(ticket)));
        Assert.False(Store.TakeTry(ticket));
        Clock.Advance(RedeemStore.Lifetime);
        Assert.Null(Store.Get(ticket));
        Store.Start("200000000000000002", "", false);              // a new start drops the old one
        Assert.Equal(1, Store.Count);
        Store.End(Store.Start("200000000000000003", "", false));
        Assert.Equal(1, Store.Count);
    }

    [Fact]
    public void Each_caller_has_its_own_limit_a_minute()
    {
        Configuration["Site:RedeemPerMinute"] = "2";
        Assert.True(Store.TakeCaller("192.0.2.1"));
        Assert.True(Store.TakeCaller("192.0.2.1"));
        Assert.False(Store.TakeCaller("192.0.2.1"));
        Assert.True(Store.TakeCaller("2001:db8::/64"));
    }

    [Fact]
    public void An_invite_links_code_is_kept_encrypted()
    {
        var value = Store.ProtectCode("ABCDE-FGHJK");
        Assert.DoesNotContain("ABCDE", value, StringComparison.OrdinalIgnoreCase);
        Assert.Equal("ABCDE-FGHJK", Store.UnprotectCode(value));
        Assert.Null(Store.UnprotectCode(value[..^4] + "AAAA"));
        Assert.Null(Store.UnprotectCode("ABCDE-FGHJK"));
        Assert.Null(Store.UnprotectCode(null));
    }

    [Fact]
    public async Task The_redeem_call_names_actor_0_and_sends_the_body_the_contract_lists()
    {
        string? body = null;
        var (client, handler) = Client(request =>
        {
            body = request.Content!.ReadAsStringAsync().GetAwaiter().GetResult();
            return Json(HttpStatusCode.OK, AccountJson(write: true));
        });

        var result = await client.RedeemAsync("200000000000000001", "Tester", "ABCDE-FGHJK", "New_Rider", "192.0.2.1",
            Cancel);

        Assert.Equal(HubOutcome.Ok, result.Outcome);
        var request = handler.Last!;
        Assert.Equal((HttpMethod.Post, "/i/v1/accounts/redeem"), (request.Method, request.RequestUri!.AbsolutePath));
        Assert.Equal("0", request.Headers.GetValues("X-Actor").Single());
        Assert.Equal("redeem%20an%20invite%20on%20the%20website", request.Headers.GetValues("X-Reason").Single());
        Assert.Equal("{\"discord_id\":\"200000000000000001\",\"discord_username\":\"Tester\","
            + "\"invite\":\"ABCDE-FGHJK\",\"name\":\"New_Rider\",\"addr\":\"192.0.2.1\"}", body);
        await client.RedeemAsync("200000000000000001", "", "ABCDE-FGHJK", "New_Rider", null, Cancel);
        Assert.DoesNotContain("addr", body, StringComparison.Ordinal);
    }

    [Fact]
    public void Without_a_discord_sign_in_the_page_asks_for_one_first()
    {
        var page = Page(Http());
        var start = page.Find("[data-test=start]");
        var link = start.QuerySelector("a.hub-btn")!;
        Assert.Equal(("Sign in with Discord", "signin/discord?returnUrl=%2Fredeem", "false"),
            (link.TextContent, link.GetAttribute("href"), link.GetAttribute("data-enhance-nav")));
        Assert.Empty(page.FindAll("form"));
        Assert.Empty(page.FindAll("[data-test=saved]"));
        Assert.Empty(page.FindAll("[data-test=expired]"));
    }

    [Fact]
    public void An_invite_link_keeps_its_code_in_a_cookie_and_leaves_the_address()
    {
        NavigateTo("redeem?code=abcde-fghjk");
        var http = Http();
        Page(http);

        var set = http.Response.Headers.SetCookie.ToString();
        Assert.StartsWith(RedeemStore.CodeCookieName + "=", set, StringComparison.Ordinal);
        Assert.Contains("secure", set, StringComparison.OrdinalIgnoreCase);
        Assert.Contains("httponly", set, StringComparison.OrdinalIgnoreCase);
        Assert.Contains("path=/", set, StringComparison.OrdinalIgnoreCase);
        Assert.DoesNotContain("ABCDE", set, StringComparison.OrdinalIgnoreCase);
        Assert.Equal("no-store", http.Response.Headers.CacheControl.ToString());
        Assert.Equal("http://localhost/redeem", Services.GetRequiredService<NavigationManager>().Uri);

        // A link whose code doesn't read as one keeps nothing, and leaves the address too.
        NavigateTo("redeem?code=nope");
        var other = Http();
        Page(other);
        Assert.Empty(other.Response.Headers.SetCookie.ToString());
        Assert.Equal("http://localhost/redeem", Services.GetRequiredService<NavigationManager>().Uri);
    }

    [Fact]
    public void The_saved_code_waits_for_the_sign_in_then_fills_the_form()
    {
        var saved = (RedeemStore.CodeCookieName, Store.ProtectCode("ABCDE-FGHJK"));
        Assert.Contains("filled in after you sign in", Page(Http(saved)).Find("[data-test=saved]").TextContent,
            StringComparison.Ordinal);

        var ticket = Store.Start("200000000000000001", "Tester", false)!;
        var page = Page(Http(saved, (RedeemStore.CookieName, ticket)));

        var form = page.Find("[data-test=redeem]");
        Assert.Contains("Tester", form.QuerySelector("p.site-text strong")!.TextContent, StringComparison.Ordinal);
        Assert.Equal("ABCDE-FGHJK", page.Find("#redeem-code").GetAttribute("value"));
        Assert.Equal("redeem-code-help", page.Find("#redeem-code").GetAttribute("aria-describedby"));
        Assert.Equal("12", page.Find("#redeem-name").GetAttribute("maxlength"));
        Assert.Equal(["create", "check"],
            page.FindAll("form button[name=Action]").Select(b => b.GetAttribute("value")));
        Assert.DoesNotContain("200000000000000001", page.Markup, StringComparison.Ordinal);   // never the Discord id
    }

    [Fact]
    public void An_expired_sign_in_says_so_and_drops_its_cookie()
    {
        var ticket = Store.Start("200000000000000001", "Tester", false)!;
        Clock.Advance(RedeemStore.Lifetime + TimeSpan.FromSeconds(1));
        var http = Http((RedeemStore.CookieName, ticket));

        var page = Page(http);

        Assert.Contains("expired", page.Find("[data-test=expired]").TextContent, StringComparison.Ordinal);
        Assert.Contains(RedeemStore.CookieName + "=;", http.Response.Headers.SetCookie.ToString(),
            StringComparison.Ordinal);
        Assert.Empty(page.FindAll("form"));
    }

    [Fact]
    public async Task A_code_that_doesnt_read_as_one_asks_the_hub_nothing()
    {
        var ticket = Store.Start("200000000000000001", "Tester", false)!;
        var page = Page(Http((RedeemStore.CookieName, ticket)));

        await page.Find("[data-test=redeem] form").SubmitAsync();       // bUnit posts no fields: no code

        Assert.Contains("10 letters and digits", page.Find("[data-test=code-error]").TextContent,
            StringComparison.Ordinal);
        Assert.Equal("redeem-code-help redeem-code-error", page.Find("#redeem-code").GetAttribute("aria-describedby"));
        Assert.DoesNotContain(Requests, r => r.Method != "GET");
        Assert.NotNull(Store.Get(ticket));
    }

    [Theory]
    [InlineData("invite_invalid", "That invite code isn't valid.", RedeemPage.RedeemField.Code,
        "That invite code isn't valid.")]
    [InlineData("too_many_tries", "Too many wrong invite codes.", RedeemPage.RedeemField.Code,
        "Too many wrong invite codes.")]
    [InlineData("taken", "That name is taken. Try another.", RedeemPage.RedeemField.Name,
        "That name is taken. Try another.")]
    [InlineData("rate_limited", "Too many requests.", RedeemPage.RedeemField.Form,
        "Too many tries from your network. Wait a minute, then try again.")]
    [InlineData("writes_off", "x", RedeemPage.RedeemField.Form, "Accounts can't be made right now. Try again later.")]
    [InlineData("not_found", "x", RedeemPage.RedeemField.Form,
        "Accounts can't be made on the website yet. Redeem your invite in the game's sign-in.")]
    [InlineData(null, null, RedeemPage.RedeemField.Form, "The game server couldn't be reached. Try again later.")]
    public void Each_refusal_says_why_where_it_belongs(string? error, string? message, RedeemPage.RedeemField field,
        string text) => Assert.Equal((field, text), RedeemPage.Refusal(error, message));

    [Fact]
    public void Signed_in_riders_need_no_invite()
    {
        SignIn(1001, "Zephyr");
        var page = Page(Http());
        Assert.Contains(page.FindAll("[data-test=has-account] a"), a => a.GetAttribute("href") == "get");
        Assert.Empty(page.FindAll("form"));
    }

    [Fact]
    public void Get_is_public_with_the_download_for_the_signed_in_only()
    {
        Configuration["Site:Downloads"] = "false";
        var page = Render<GetPage>();

        Assert.NotNull(page.Find("[data-test=needs]"));
        var links = page.FindAll("[data-test=signin] a").Select(a => a.GetAttribute("href")).ToList();
        Assert.Equal(["signin/discord?returnUrl=%2Fget", "redeem"], links);
        Assert.Equal("Have an invite? Sign in to redeem it", page.Find("[data-test=redeem-link]").TextContent);
        Assert.Empty(page.FindAll("[data-test=download]"));
        Assert.Empty(page.FindAll("[data-test=guide]"));
        Assert.Empty(page.FindAll("[data-test=welcome]"));
    }

    [Fact]
    public void A_new_account_lands_on_get_with_a_welcome()
    {
        Configuration["Site:Downloads"] = "false";
        SignIn(1062, "New_Rider");
        NavigateTo("get?welcome=1");
        var page = Render<GetPage>();
        Assert.Contains("Welcome, New_Rider", page.Find("[data-test=welcome]").TextContent, StringComparison.Ordinal);
        Assert.NotNull(page.Find("[data-test=download]"));
        Assert.Empty(page.FindAll("[data-test=signin]"));
    }
}
