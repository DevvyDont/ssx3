using System.Net;
using Microsoft.AspNetCore.Components;
using Microsoft.Extensions.DependencyInjection;
using Bunit;
using Ssx3Web.Account;
using Ssx3Web.Components.Layout;
using Ssx3Web.Components.Pages.Account;
using Ssx3Web.Hub;
using Xunit;
using static Ssx3Web.Components.Tests.FakeHub;

namespace Ssx3Web.Components.Tests;

/// <summary>
/// Round WB2 (WEB.md 3.6, 4 "/account"): the Discord pair in the secrets, the hub's account calls and writes (the
/// actor and the reason on every write), the return address after sign-in, and the sign-in and account pages as
/// static SSR renders them.
/// </summary>
public sealed class AccountTests : HubTestContext
{
    private static readonly string Internal = "SSX3_INTERNAL_SECRET=" + Secret + "\n";

    [Fact]
    public void Secrets_keep_the_discord_pair_only_when_both_are_usable()
    {
        var both = HubSecrets.Parse(Internal + "DISCORD_CLIENT_ID=123456\nDISCORD_CLIENT_SECRET='s3cr3t-value'\n"
            + "DISCORD_PUBLIC_KEY=abc\n");
        Assert.True(both.HasDiscord);
        Assert.Equal("123456", both.DiscordClientId);
        Assert.Equal("s3cr3t-value", both.DiscordClientSecret);
        Assert.Equal(Secret, both.InternalSecret);
        Assert.False(HubSecrets.Parse(Internal + "DISCORD_CLIENT_ID=12a\nDISCORD_CLIENT_SECRET=x\n").HasDiscord);
        Assert.False(HubSecrets.Parse(Internal + "DISCORD_CLIENT_ID=123\n").HasDiscord);
        var noInternal = HubSecrets.Parse("DISCORD_CLIENT_ID=123\nDISCORD_CLIENT_SECRET=x\n");
        Assert.True(noInternal.HasDiscord);
        Assert.NotNull(noInternal.Problem);
    }

    [Fact]
    public async Task A_rename_names_its_actor_and_reason_and_sends_only_the_name()
    {
        string? body = null;
        var (client, handler) = Client(request =>
        {
            body = request.Content!.ReadAsStringAsync().GetAwaiter().GetResult();
            return Json(HttpStatusCode.OK, AccountJson(write: true));
        });

        var result = await client.RenameAsync(1001, "New_Name", 1001, "rename on the website ✓",
            Xunit.TestContext.Current.CancellationToken);

        Assert.Equal(HubOutcome.Ok, result.Outcome);
        Assert.Equal("Zephyr", result.Value!.Account.Name);
        var request = handler.Last!;
        Assert.Equal(HttpMethod.Put, request.Method);
        Assert.Equal("/i/v1/accounts/1001/name", request.RequestUri!.AbsolutePath);
        Assert.Equal("1001", request.Headers.GetValues("X-Actor").Single());
        Assert.Equal("rename%20on%20the%20website%20%E2%9C%93", request.Headers.GetValues("X-Reason").Single());
        Assert.Equal("Bearer", request.Headers.Authorization!.Scheme);
        Assert.Equal("application/json", request.Content!.Headers.ContentType!.MediaType);
        Assert.Equal("""{"name":"New_Name"}""", body);
    }

    [Fact]
    public async Task An_account_reads_with_a_device_saved_before_its_start_was_kept()
    {
        // The live hub's first WB2 sign-in failed here (2026-12-11): an old device's created_at is null.
        var (client, _) = Client(_ => Json(HttpStatusCode.OK, AccountJson()));

        var reply = await client.GetAccountAsync(1001, Xunit.TestContext.Current.CancellationToken);

        Assert.Equal(HubOutcome.Ok, reply.Outcome);
        var families = reply.Value!.Account.Families;
        Assert.Null(families[0].CreatedAt);
        Assert.Equal(new DateTimeOffset(2026, 12, 1, 10, 0, 0, TimeSpan.Zero), families[1].CreatedAt);
    }

    [Fact]
    public async Task A_device_sign_out_deletes_that_family_and_reads_the_hubs_refusal()
    {
        var (client, handler) = Client(request => request.RequestUri!.AbsolutePath.EndsWith("/fx1001b",
                StringComparison.Ordinal)
            ? Json(HttpStatusCode.OK, AccountJson(write: true))
            : Json(HttpStatusCode.Forbidden, """{"error": "writes_off", "message": "Internal writes are off."}"""));
        var cancel = Xunit.TestContext.Current.CancellationToken;

        var ok = await client.SignOutDeviceAsync(1001, "fx1001b", 1001, "device", cancel);
        Assert.Equal(HubOutcome.Ok, ok.Outcome);
        Assert.Equal(HttpMethod.Delete, handler.Last!.Method);
        Assert.Equal("/i/v1/accounts/1001/families/fx1001b", handler.Last.RequestUri!.AbsolutePath);

        var off = await client.SignOutDeviceAsync(1001, "fx/../x", 1001, "device", cancel);
        Assert.Equal((HubOutcome.Error, 403, "writes_off"), (off.Outcome, off.Status, off.Error));
        Assert.Equal("/i/v1/accounts/1001/families/fx%2F..%2Fx", handler.Last.RequestUri!.AbsolutePath);
    }

    [Theory]
    [InlineData("/account", "/account")]
    [InlineData("/status?x=1", "/status?x=1")]
    [InlineData("/", "/")]
    [InlineData(null, "/account")]
    [InlineData("", "/account")]
    [InlineData("//evil.example/x", "/account")]
    [InlineData("/\\evil.example", "/account")]
    [InlineData("https://evil.example/", "/account")]
    [InlineData("account", "/account")]
    public void After_sign_in_the_browser_returns_only_to_this_site(string? asked, string used) =>
        Assert.Equal(used, AccountEndpoints.LocalUrl(asked));

    [Fact]
    public void The_cooldown_says_when_the_next_rename_may_happen()
    {
        var now = new DateTimeOffset(2026, 12, 11, 12, 0, 0, TimeSpan.Zero);
        Assert.Equal("You can change your name again on 18 Dec 2026.",
            AccountText.Cooldown(now.AddDays(7), now));
        Assert.StartsWith("You can change your name now.", AccountText.Cooldown(now.AddDays(-1), now),
            StringComparison.Ordinal);
        Assert.StartsWith("You can change your name now.", AccountText.Cooldown(null, now), StringComparison.Ordinal);
    }

    [Fact]
    public void Sign_in_page_links_to_discord_as_a_full_page_load()
    {
        var cut = Render<SignIn>();
        var link = cut.Find("a.hub-btn");
        Assert.Equal("Sign in with Discord", link.TextContent);
        Assert.Equal("signin/discord?returnUrl=%2Faccount", link.GetAttribute("href"));
        Assert.Equal("false", link.GetAttribute("data-enhance-nav"));

        SignIn(1001, "Zephyr");
        Assert.Contains("You're signed in.", Render<SignIn>().Markup, StringComparison.Ordinal);
    }

    [Theory]
    [InlineData("banned", "This account can't sign in")]
    [InlineData("invite", "SSX3+ is invite-only")]
    [InlineData("cancelled", "Sign-in cancelled")]
    [InlineData("unavailable", "Signing in isn't available right now")]
    [InlineData("anything-else", "Sign-in didn't work")]
    public void Each_refusal_says_why(string why, string title) =>
        Assert.Equal(title, Render<Denied>(p => p.Add(d => d.Why, why)).Find("h2").TextContent);

    [Fact]
    public void Account_page_shows_the_name_the_devices_and_the_export()
    {
        SignIn(1001, "Zephyr", SiteAuth.AdminRole, SiteAuth.RootRole);
        UseHubPath("/i/v1/accounts/1001", AccountJson());

        var cut = Render<AccountPage>();

        cut.WaitForAssertion(() => Assert.Equal("Zephyr", cut.Find("dl.site-pairs dd").TextContent));
        Assert.Contains("Root admin", cut.Find("dl.site-pairs").TextContent, StringComparison.Ordinal);
        Assert.Equal(["Windows", "Discord", "Steam Deck"],
            cut.FindAll(".site-device__name").Select(d => d.TextContent));
        var buttons = cut.FindAll(".site-device button");
        Assert.Equal(["fx1001old", "fx1001a", "fx1001b"], buttons.Select(b => b.GetAttribute("value")));
        Assert.Equal("Sign out Steam Deck, signed in 1 Dec 2026", buttons[2].GetAttribute("aria-label"));
        // A sign-in saved before round LB2 has no start: the page says when it was last used instead.
        Assert.Equal("Sign out Windows, last used 30 Nov 2026", buttons[0].GetAttribute("aria-label"));
        Assert.Equal(["Last used 30 Nov 2026", "Signed in 1 Dec 2026 · last used 2 Dec 2026"],
            cut.FindAll(".site-device .site-help").Take(2).Select(p => p.TextContent));
        var export = cut.Find("a[href='account/export']");
        Assert.Equal("false", export.GetAttribute("data-enhance-nav"));
        Assert.Equal("signout", cut.Find("form[action]").GetAttribute("action"));
    }

    [Fact]
    public void A_failed_export_says_so_without_the_done_colour()
    {
        SignIn(1001, "Zephyr");
        UseHubPath("/i/v1/accounts/1001", AccountJson());
        Services.GetRequiredService<Microsoft.AspNetCore.Components.NavigationManager>()
            .NavigateTo("http://localhost/account?done=export");
        var cut = Render<AccountPage>();
        cut.WaitForAssertion(() => Assert.Contains("Your data couldn't be read", cut.Find("[role=status]").TextContent,
            StringComparison.Ordinal));
        Assert.Empty(cut.FindAll(".site-notice--good"));
    }

    [Fact]
    public void Account_page_says_so_when_the_hub_cant_be_read()
    {
        SignIn(1001, "Zephyr");
        var cut = Render<AccountPage>();
        cut.WaitForAssertion(() => Assert.Contains("couldn't be read from the game server", cut.Markup,
            StringComparison.Ordinal));
        Assert.Empty(cut.FindAll("form[method=post][action!=signout] input[name=NewName]"));
    }

    [Fact]
    public void Header_offers_sign_in_or_the_account()
    {
        UseHub(StatusJson);
        RenderFragment body = b => b.AddContent(0, "page");
        Assert.Equal(["Home", "Status", "Get SSX3+", "Sign in"],
            Render<SiteLayout>(p => p.Add(l => l.Body, body)).FindAll(".site-nav a").Select(a => a.TextContent));
        SignIn(1001, "Zephyr");
        Assert.Equal(["Home", "Leaderboards", "Status", "Get SSX3+", "Account"],
            Render<SiteLayout>(p => p.Add(l => l.Body, body)).FindAll(".site-nav a").Select(a => a.TextContent));
    }
}
