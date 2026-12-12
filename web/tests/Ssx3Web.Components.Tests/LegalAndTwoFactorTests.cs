using Bunit;
using Ssx3Web.Account;
using Ssx3Web.Components.Pages.Admin;
using Ssx3Web.Components.Pages.Legal;
using Xunit;
using static Ssx3Web.Components.Tests.FakeHub;

namespace Ssx3Web.Components.Tests;

/// <summary>
/// Round WB9 (Q-WEB14, Q-WEB15): the legal pages name who runs the site and how to reach them, from the box's
/// configuration (neutral words without it); a staff member whose sign-in had no Discord two-factor sees why the
/// admin panel is closed to them.
/// </summary>
public sealed class LegalAndTwoFactorTests : HubTestContext
{
    [Fact]
    public void The_legal_pages_name_the_operator_and_contact_from_the_configuration()
    {
        Configuration["Site:Operator"] = "@operator";
        Configuration["Site:Contact"] = "operator on Discord";
        var privacy = Render<Privacy>().Markup;
        Assert.Contains("a fan project run by\n            @operator", privacy.Replace("\r", "", StringComparison.Ordinal),
            StringComparison.Ordinal);
        Assert.Contains("message operator on Discord", privacy, StringComparison.Ordinal);
        Assert.DoesNotContain("its Discord\n", privacy, StringComparison.Ordinal);
        var terms = Render<Terms>().Markup;
        Assert.Contains("@operator", terms, StringComparison.Ordinal);
        Assert.Contains("message\n                operator on Discord privately", terms.Replace("\r", "", StringComparison.Ordinal),
            StringComparison.Ordinal);
    }

    [Fact]
    public void Without_configuration_or_with_a_bad_value_the_pages_name_the_team()
    {
        Configuration["Site:Contact"] = "bad\nvalue";
        var privacy = Render<Privacy>().Markup;
        Assert.Contains("the alpha's team", privacy.Replace("&#x27;", "'", StringComparison.Ordinal), StringComparison.Ordinal);
        Assert.Contains("the alpha's team on Discord", privacy.Replace("&#x27;", "'", StringComparison.Ordinal),
            StringComparison.Ordinal);
        Assert.DoesNotContain("bad", privacy, StringComparison.Ordinal);
    }

    [Fact]
    public void A_root_admin_without_two_factor_is_told_how_to_get_in()
    {
        UseHub(StatusJson);
        UseHubPath("/i/v1/races/live", """{"items":[]}""");
        UseHubPath("/i/v1/accounts", """{"items":[],"next":null}""");
        SignIn(1002, "Kestrel", false, SiteAuth.AdminRole, SiteAuth.RootRole);
        var page = Render<AdminDashboard>();
        page.WaitForAssertion(() => Assert.Contains("needs two-factor sign-in on your Discord",
            page.Find("[data-test=needs-2fa]").TextContent, StringComparison.Ordinal));
        Assert.Equal("Two-factor needed", page.Find("h2").TextContent);
        Assert.Empty(page.FindAll(".admin-nav"));
    }
}
