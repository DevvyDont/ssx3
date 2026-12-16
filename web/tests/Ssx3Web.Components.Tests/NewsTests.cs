using Ssx3Web.Components.Site;
using Xunit;

namespace Ssx3Web.Components.Tests;

/// <summary>
/// Round WB6a (WEB.md 4 "/news", 7 "Input"): news Markdown becomes safe HTML (raw HTML shown as text, no scripts,
/// handlers, styles, images or javascript: links; links get rel), headings start at h2, excerpts and slugs read well,
/// and the released versions come from tools/pc/RELEASES.
/// </summary>
public sealed class NewsTests
{
    [Theory]
    [InlineData("<script>alert(1)</script>")]
    [InlineData("<img src=x onerror=alert(1)>")]
    [InlineData("[x](javascript:alert(1))")]
    [InlineData("[x](JaVaScRiPt:alert(1))")]
    [InlineData("<a href=\"https://example.com\" onclick=\"alert(1)\">x</a>")]
    [InlineData("![pic](https://example.com/a.png)")]
    [InlineData("<div style=\"background:url(https://example.com)\">x</div>")]
    [InlineData("[x](data:text/html;base64,PHNjcmlwdD5hbGVydCgxKTwvc2NyaXB0Pg==)")]
    public void Markdown_never_yields_script_handlers_styles_images_or_foreign_requests(string markdown)
    {
        // Parsed, not searched: raw HTML comes out as escaped text, so "onerror" may be words on the page.
        var html = NewsText.Html(markdown);
        var body = new AngleSharp.Html.Parser.HtmlParser().ParseDocument("<body>" + html + "</body>").Body!;
        string[] allowed = ["P", "BR", "H2", "H3", "H4", "H5", "H6", "UL", "OL", "LI", "BLOCKQUOTE", "PRE", "CODE", "EM",
            "STRONG", "DEL", "HR", "A", "TABLE", "THEAD", "TBODY", "TR", "TH", "TD"];
        foreach (var element in body.QuerySelectorAll("*"))
        {
            Assert.Contains(element.TagName, allowed);
            Assert.All(element.Attributes, a => Assert.Contains(a.Name, new[] { "href", "rel" }));
            if (element.GetAttribute("href") is { } href)
            {
                Assert.Matches("^(https?:|mailto:|/|#)", href.Trim());
            }
        }
    }

    [Fact]
    public void Raw_html_shows_as_text()
    {
        Assert.Equal("<p>&lt;b&gt;bold&lt;/b&gt;</p>", NewsText.Html("<b>bold</b>").Trim());
    }

    [Fact]
    public void Headings_start_at_h2_and_links_get_rel()
    {
        var html = NewsText.Html("# Big\n\n## Smaller\n\nSee [the guide](https://example.com/guide) and [boards](/leaderboards).");
        Assert.Contains("<h2", html, StringComparison.Ordinal);
        Assert.Contains("<h3", html, StringComparison.Ordinal);
        Assert.DoesNotContain("<h1", html, StringComparison.Ordinal);
        Assert.Contains("href=\"https://example.com/guide\" rel=\"nofollow noopener noreferrer\"", html, StringComparison.Ordinal);
        Assert.Contains("href=\"/leaderboards\"", html, StringComparison.Ordinal);
    }

    [Fact]
    public void Lists_tables_and_code_survive()
    {
        var html = NewsText.Html("- one\n- two\n\n| a | b |\n|---|---|\n| 1 | 2 |\n\n`code`");
        foreach (var tag in new[] { "<ul>", "<li>", "<table>", "<td>", "<code>" })
        {
            Assert.Contains(tag, html, StringComparison.Ordinal);
        }
    }

    [Fact]
    public void Excerpts_and_slugs_read_well()
    {
        Assert.Equal("Hello riders. The alpha is open.", NewsText.Excerpt("# Hello riders.\n\nThe **alpha** is open."));
        var longText = string.Join(' ', Enumerable.Repeat("snowboard", 40));
        var cut = NewsText.Excerpt(longText, 50);
        Assert.EndsWith("…", cut, StringComparison.Ordinal);
        Assert.True(cut.Length <= 51);
        Assert.Equal("the-alpha-is-open-and-r-and-b-too", NewsText.Slug("The alpha is open & R'n'B... too!".Replace("R'n'B", "R&B", StringComparison.Ordinal)));
        Assert.Equal("post", NewsText.Slug("!!!"));
        Assert.Equal("patch-0-6-2-alpha", NewsText.PatchSlug("0.6.2-alpha"));
        Assert.True(NewsText.Slug(new string('a', 80)).Length <= 60);
    }

    [Fact]
    public void Releases_come_from_tools_pc_RELEASES_newest_first()
    {
        Assert.NotEmpty(NewsText.EmbeddedReleases);
        Assert.Equal("0.1.0-alpha", NewsText.EmbeddedReleases[^1].Version);
        Assert.True(NewsText.EmbeddedReleases[0].Date >= NewsText.EmbeddedReleases[^1].Date);
        Assert.Equal(new DateOnly(2026, 12, 7), NewsText.EmbeddedReleases.Single(r => r.Version == "0.1.0-alpha").Date);
        Assert.DoesNotContain(NewsText.EmbeddedReleases, r => r.Version == "9.9.9");
    }
}
