using System.Text.RegularExpressions;
using Ganss.Xss;
using Markdig;
using Markdig.Syntax;

namespace Ssx3Web.Components.Site;

/// <summary>A released version of the game: a line of the fork's tools/pc/RELEASES, or (round PNV) a release in the
/// box's downloads folder (<see cref="Ssx3Web.Downloads.GameReleases"/>).</summary>
public sealed record GameRelease(string Version, string Commit, DateOnly Date, string Id);

/// <summary>
/// Round WB6a (WEB.md 4 "/news", 7 "Input", Q-WEB11): news in words and HTML. A post's Markdown is parsed with raw
/// HTML off (it shows as text), its headings moved down a level (the page has its own title), then rendered and passed
/// through an allow-list sanitizer: text, headings, lists, quotes, code, tables and links (http, https, mailto or the
/// site's own; <c>rel="nofollow noopener noreferrer"</c>). No images: the site makes no third-party requests. The
/// released versions built into the site come from the fork's tools/pc/RELEASES; pages list every release through
/// <see cref="Ssx3Web.Downloads.GameReleases"/> (round PNV), which adds the box's downloads folder.
/// </summary>
public static partial class NewsText
{
    private static readonly MarkdownPipeline Pipeline = new MarkdownPipelineBuilder()
        .DisableHtml()
        .UsePipeTables()
        .UseAutoLinks()
        .UseEmphasisExtras()
        .Build();

    private static readonly HtmlSanitizer Sanitizer = MakeSanitizer();

    /// <summary>The released versions built into the site (tools/pc/RELEASES as it was at the build), newest first.
    /// Pages use <see cref="Ssx3Web.Downloads.GameReleases"/>, which adds the releases made since.</summary>
    public static readonly IReadOnlyList<GameRelease> EmbeddedReleases = ReadReleases();

    /// <summary>A post's Markdown as safe HTML.</summary>
    public static string Html(string markdown)
    {
        var document = Markdown.Parse(markdown, Pipeline);
        foreach (var heading in document.Descendants<HeadingBlock>())
        {
            heading.Level = Math.Min(heading.Level + 1, 6);
        }
        return Sanitizer.Sanitize(document.ToHtml(Pipeline));
    }

    /// <summary>The start of a post as plain text, for lists: up to <paramref name="length"/> characters, cut at a
    /// word with an ellipsis.</summary>
    public static string Excerpt(string markdown, int length = 180)
    {
        var text = Spaces().Replace(Markdown.ToPlainText(markdown, Pipeline), " ").Trim();
        if (text.Length <= length)
        {
            return text;
        }
        var cut = text.LastIndexOf(' ', length);
        return text[..(cut > length / 2 ? cut : length)].TrimEnd(',', '.', ';', ':') + "…";
    }

    /// <summary>A title's address: lower case, runs of anything but a-z and 0-9 as one "-", 60 characters at most.
    /// </summary>
    public static string Slug(string title)
    {
        var s = NonAlphanumeric().Replace(title.ToLowerInvariant().Replace("&", " and ", StringComparison.Ordinal)
            .Replace("'", "", StringComparison.Ordinal), "-").Trim('-');
        return (s.Length > 60 ? s[..60].TrimEnd('-') : s) is { Length: > 0 } slug ? slug : "post";
    }

    /// <summary>A patch note's default address: "patch-0-6-2-alpha".</summary>
    public static string PatchSlug(string version) => Slug("patch " + version);

    /// <summary>A post's page.</summary>
    public static string Page(string slug) => "news/" + slug;

    /// <summary>The list's page: <c>news?kind=&amp;page=</c>.</summary>
    public static string Index(string? kind, int page = 1)
    {
        var query = new List<string>();
        if (kind is { Length: > 0 })
        {
            query.Add("kind=" + Uri.EscapeDataString(kind));
        }
        if (page > 1)
        {
            query.Add("page=" + page.ToString(System.Globalization.CultureInfo.InvariantCulture));
        }
        return "news" + (query.Count > 0 ? "?" + string.Join('&', query) : "");
    }

    /// <summary>A kind for people.</summary>
    public static string KindName(string kind) => kind == "patch" ? "Patch notes" : "News";

    private static HtmlSanitizer MakeSanitizer()
    {
        var options = new HtmlSanitizerOptions
        {
            AllowedTags = new HashSet<string>(StringComparer.OrdinalIgnoreCase)
            {
                "p", "br", "h2", "h3", "h4", "h5", "h6", "ul", "ol", "li", "blockquote", "pre", "code", "em", "strong",
                "del", "hr", "a", "table", "thead", "tbody", "tr", "th", "td",
            },
            AllowedAttributes = new HashSet<string>(StringComparer.OrdinalIgnoreCase) { "href" },
            AllowedSchemes = new HashSet<string>(StringComparer.OrdinalIgnoreCase) { "http", "https", "mailto" },
            UriAttributes = new HashSet<string>(StringComparer.OrdinalIgnoreCase) { "href" },
        };
        var sanitizer = new HtmlSanitizer(options) { KeepChildNodes = true };
        sanitizer.PostProcessNode += (_, e) =>
        {
            if (e.Node is AngleSharp.Html.Dom.IHtmlAnchorElement link)
            {
                link.SetAttribute("rel", "nofollow noopener noreferrer");
            }
        };
        return sanitizer;
    }

    private static List<GameRelease> ReadReleases()
    {
        using var stream = typeof(NewsText).Assembly.GetManifestResourceStream("RELEASES");
        if (stream is null)
        {
            return [];
        }
        using var reader = new StreamReader(stream);
        var list = new List<GameRelease>();
        while (reader.ReadLine() is { } line)
        {
            var parts = line.Split('\t');
            if (line.StartsWith('#') || parts.Length != 4
                || !DateOnly.TryParseExact(parts[2], "yyyy-MM-dd", System.Globalization.CultureInfo.InvariantCulture,
                    System.Globalization.DateTimeStyles.None, out var date))
            {
                continue;
            }
            list.Add(new GameRelease(parts[0], parts[1], date, parts[3]));
        }
        list.Reverse();
        return list;
    }

    [GeneratedRegex("[^a-z0-9]+")]
    private static partial Regex NonAlphanumeric();

    [GeneratedRegex(@"\s+")]
    private static partial Regex Spaces();
}
