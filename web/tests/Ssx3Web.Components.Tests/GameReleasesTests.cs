using System.Globalization;
using System.Security.Cryptography;
using System.Text;
using Bunit;
using Microsoft.Extensions.DependencyInjection;
using Ssx3Web.Admin;
using Ssx3Web.Components.Pages.Admin;
using Ssx3Web.Components.Pages.Get;
using Ssx3Web.Components.Pages.News;
using Ssx3Web.Components.Site;
using Ssx3Web.Data;
using Ssx3Web.Downloads;
using SSX3Plus.Core;
using Xunit;

namespace Ssx3Web.Components.Tests;

/// <summary>
/// Round PNV (WEB.md 4 "/news", "/admin/news"): the site's list of releases is the built-in tools/pc/RELEASES and the
/// box's downloads folder (as <c>ssx3-ops web downloads-add</c> lays it out: <c>{id}@{seq}</c>), read at each call:
/// a release made after the site's build is in the patch-notes picker, on /news?kind=patch and on /get; the built-in
/// list alone when the folder is unset, missing or malformed; a version once (the built-in line wins, a re-issue
/// counts once); newest first by version; a folder's date from its signed manifest, else the folder's time.
/// </summary>
public sealed class GameReleasesTests : HubTestContext
{
    private static readonly string Vectors = Path.Combine(AppContext.BaseDirectory, "release_vectors");
    private static readonly DateTime Jan2 = new(2027, 1, 2, 12, 0, 0, DateTimeKind.Utc);
    private readonly string root = Path.Combine(Path.GetTempPath(), "ssx3web-rel-" + Guid.NewGuid().ToString("N"));

    private static CancellationToken Cancel => Xunit.TestContext.Current.CancellationToken;

    private GameReleases Releases => Services.GetRequiredService<GameReleases>();

    private static IReadOnlyList<GameRelease> BuiltIn => NewsText.EmbeddedReleases;

    /// <summary>A version above every built-in one: the newest's major plus <paramref name="add"/>.</summary>
    private static string Next(int add = 1) =>
        $"{int.Parse(BuiltIn[0].Version.Split('.')[0], CultureInfo.InvariantCulture) + add}.0.0-alpha";

    private void Use() => Configuration["Site:DownloadsPath"] = root;

    /// <inheritdoc />
    protected override void Dispose(bool disposing)
    {
        // Round PNV: xUnit disposes the context through DisposeAsync, which calls Dispose(false), never
        // IDisposable.Dispose: the folder goes on either path (it was left in the temp folder before).
        if (Directory.Exists(root))
        {
            Directory.Delete(root, recursive: true);
        }
        base.Dispose(disposing);
    }

    /// <summary>A release folder <paramref name="name"/> last written at <paramref name="written"/>; with a manifest
    /// issued at <paramref name="issued"/> for build <paramref name="build"/> (the folder's by default) when given.
    /// </summary>
    private string Folder(string name, DateTime written, string? issued = null, string? build = null)
    {
        var dir = Directory.CreateDirectory(Path.Combine(root, name)).FullName;
        if (issued is not null)
        {
            File.WriteAllBytes(Path.Combine(dir, "manifest.txt"), Signed(build ?? name.Split('@')[0], issued));
        }
        Directory.SetLastWriteTimeUtc(dir, written);
        return dir;
    }

    /// <summary>The shared vector seq7.txt's envelope with its build id and issue time swapped: still canonical (values
    /// of the same characters only); the site reads the date, the box checks the signature.</summary>
    private static byte[] Signed(string id, string issued)
    {
        var (manifest, signature) = Envelope.Parse(File.ReadAllBytes(Path.Combine(Vectors, "seq7.txt")));
        var text = Encoding.ASCII.GetString(manifest).Replace("0.8.0-alpha+3f2a91c0", id, StringComparison.Ordinal)
            .Replace("2026-12-20T14:00:00Z", issued, StringComparison.Ordinal);
        return Envelope.Format(Encoding.ASCII.GetBytes(text), signature);
    }

    [Fact]
    public void Without_a_downloads_folder_the_list_is_the_built_in_one()
    {
        Assert.Equal(BuiltIn, Releases.All());                           // no Site:DownloadsPath
        Use();
        Assert.Equal(BuiltIn, Releases.All());                           // the folder isn't there
        File.WriteAllText(root, "not a folder");
        Assert.Equal(BuiltIn, Releases.All());
        File.Delete(root);
    }

    [Fact]
    public void Names_that_arent_release_ids_links_and_files_are_not_releases()
    {
        Use();
        var next = Next();
        foreach (var name in new[] { "latest", next, next + "+XYZ12345", next + "+0123abcd@0", next + "+0123abcd@3.tmp",
                     next + "+0123abcd@", next.ToUpperInvariant() + "+0123abcd", next + "+0123abcd@1@2" })
        {
            Folder(name, Jan2);
        }
        File.WriteAllText(Path.Combine(root, next + "+0123abcd@4"), "a file");
        Directory.CreateSymbolicLink(Path.Combine(root, next + "+0123abcd@5"), "latest");
        Directory.CreateSymbolicLink(Path.Combine(root, "current"), "latest");
        Assert.Equal(BuiltIn, Releases.All());
    }

    [Fact]
    public void Releases_only_in_the_downloads_folder_join_the_list_newest_first()
    {
        Use();
        Folder(Next(1) + "+0123abcd@9", Jan2, issued: "2027-01-03T23:59:59Z");           // the manifest's day
        Folder(Next(2) + "+4567cdef", new DateTime(2027, 2, 1, 8, 0, 0, DateTimeKind.Utc));   // none: the folder's
        var bad = Folder(Next(3) + "+89abcdef@11", Jan2);
        File.WriteAllText(Path.Combine(bad, "manifest.txt"), "not an envelope\n");
        Directory.SetLastWriteTimeUtc(bad, new DateTime(2027, 3, 1, 0, 0, 0, DateTimeKind.Utc));
        Folder(Next(4) + "+fedcba98@12", new DateTime(2027, 4, 1, 0, 0, 0, DateTimeKind.Utc),
            issued: "2027-05-05T00:00:00Z", build: Next(5) + "+fedcba98");             // another build's: the folder's
        Directory.CreateSymbolicLink(Path.Combine(root, "current"), Next(1) + "+0123abcd@9");

        var list = Releases.All();
        Assert.Equal(BuiltIn.Count + 4, list.Count);
        Assert.Equal(
            [(Next(4), "fedcba98", new DateOnly(2027, 4, 1)), (Next(3), "89abcdef", new DateOnly(2027, 3, 1)),
             (Next(2), "4567cdef", new DateOnly(2027, 2, 1)), (Next(1), "0123abcd", new DateOnly(2027, 1, 3))],
            list.Take(4).Select(r => (r.Version, r.Commit, r.Date)));
        Assert.Equal(Next(1) + "+0123abcd", list[3].Id);
        Assert.Equal(BuiltIn, list.Skip(4));
        Assert.Equal(list.Count, list.Select(r => r.Version).Distinct(StringComparer.Ordinal).Count());
        for (var i = 1; i < list.Count; i++)
        {
            Assert.True(GameReleases.CompareVersions(list[i - 1].Version, list[i].Version) > 0,
                $"{list[i - 1].Version} before {list[i].Version}");
        }
    }

    [Fact]
    public void The_built_in_line_wins_and_a_re_issue_counts_once()
    {
        Use();
        var newest = BuiltIn[0];
        Folder(newest.Version + "+0123abcd@4", Jan2, issued: "2030-01-01T00:00:00Z");
        Folder(newest.Id + "@5", Jan2);
        Folder(Next() + "+0123abcd@5", new DateTime(2027, 1, 5, 0, 0, 0, DateTimeKind.Utc));
        Folder(Next() + "+0123abcd@7", Jan2, issued: "2027-01-09T00:00:00Z");

        var list = Releases.All();
        Assert.Equal(BuiltIn.Count + 1, list.Count);
        Assert.Equal(newest, list.Single(r => r.Version == newest.Version));
        Assert.Equal(new DateOnly(2027, 1, 5), list.Single(r => r.Version == Next()).Date);
        Assert.Equal(Next(), list[0].Version);
    }

    [Fact]
    public void A_folder_whose_manifest_changes_is_read_again()
    {
        Use();
        var dir = Folder(Next() + "+0123abcd@9", Jan2, issued: "2027-01-03T00:00:00Z");
        Assert.Equal(new DateOnly(2027, 1, 3), Releases.All()[0].Date);
        File.WriteAllBytes(Path.Combine(dir, "manifest.txt"), Signed(Next() + "+0123abcd", "2027-01-04T00:00:00Z"));
        File.SetLastWriteTimeUtc(Path.Combine(dir, "manifest.txt"), Jan2.AddDays(5));
        Assert.Equal(new DateOnly(2027, 1, 4), Releases.All()[0].Date);
    }

    [Theory]
    [InlineData("1.10.0-alpha", "1.9.0-alpha")]
    [InlineData("0.10.0-alpha", "0.9.3-alpha")]
    [InlineData("1.0.0", "1.0.0-alpha")]
    [InlineData("1.0.0-beta", "1.0.0-alpha")]
    [InlineData("1.0.0-alpha.10", "1.0.0-alpha.2")]
    [InlineData("1.0.0-alpha.1", "1.0.0-alpha")]
    [InlineData("1.0.0-alpha.beta", "1.0.0-alpha.1")]
    [InlineData("100000000000000000000.0.0", "99999999999999999999.0.0")]
    public void Versions_order_by_their_numbers_then_the_pre_release(string higher, string lower)
    {
        Assert.Equal(1, GameReleases.CompareVersions(higher, lower));
        Assert.Equal(-1, GameReleases.CompareVersions(lower, higher));
        Assert.Equal(0, GameReleases.CompareVersions(higher, higher));
    }

    [Fact]
    public async Task The_patch_notes_picker_offers_a_release_only_in_the_downloads_folder()
    {
        Use();
        Folder(Next() + "+0123abcd@9", Jan2, issued: "2027-01-03T10:00:00Z");
        await Services.GetRequiredService<StaffStore>().SetAsync(1030, [Permissions.News], 1002, Cancel);
        SignIn(1030, "Slope23");
        var page = Render<AdminNewsEdit>();
        page.WaitForAssertion(() => page.Find("#news-kind"));
        page.Find("#news-kind").Change(NewsStore.Patch);

        Assert.Equal(Next(), page.Find("#news-version").GetAttribute("value"));
        var options = page.FindAll("#news-version option");
        Assert.Equal([Next(), .. BuiltIn.Select(r => r.Version)], options.Select(o => o.GetAttribute("value")));
        Assert.StartsWith($"{Next()} (3 Jan 2027)", options[0].TextContent, StringComparison.Ordinal);
        Assert.Equal(NewsText.PatchSlug(Next()), page.Find("#news-slug").GetAttribute("value"));
        page.FindAll("button").First(b => b.TextContent.Trim() == "Save draft").Click();
        page.WaitForAssertion(() => Assert.Contains(Next(),
            Services.GetRequiredService<NewsStore>().PatchVersionsAsync(Cancel).GetAwaiter().GetResult()));
    }

    [Fact]
    public async Task A_posts_own_version_stays_offered_when_the_list_no_longer_has_it()
    {
        var store = Services.GetRequiredService<NewsStore>();
        var id = await store.CreateAsync(new NewsDraft("patch-0-0-1-alpha", NewsStore.Patch, "0.0.1-alpha",
            "Patch notes: 0.0.1-alpha", "- x"), 1030, "Slope23", Cancel);
        await Services.GetRequiredService<StaffStore>().SetAsync(1030, [Permissions.News], 1002, Cancel);
        SignIn(1030, "Slope23");
        var page = Render<AdminNewsEdit>(p => p.Add(x => x.Id, id));
        page.WaitForAssertion(() => page.Find("#news-version"));
        Assert.Equal("0.0.1-alpha", page.Find("#news-version").GetAttribute("value"));
        Assert.Equal(["0.0.1-alpha", .. BuiltIn.Select(r => r.Version)],
            page.FindAll("#news-version option").Select(o => o.GetAttribute("value")));
    }

    [Fact]
    public async Task News_lists_a_release_only_in_the_downloads_folder_with_its_notes()
    {
        Use();
        Folder(Next() + "+0123abcd@9", Jan2, issued: "2027-01-03T10:00:00Z");
        SignIn(1001, "Zephyr");
        var store = Services.GetRequiredService<NewsStore>();
        var post = await store.CreateAsync(new NewsDraft(NewsText.PatchSlug(Next()), NewsStore.Patch, Next(),
            $"Patch notes: {Next()}", "- new"), 1030, "Slope23", Cancel);
        await store.SetPublishedAsync(post, true, Cancel);

        NavigateTo("news?kind=patch");
        var page = Render<NewsPage>();
        var releases = page.FindAll("[data-test=releases] li");
        Assert.Equal(BuiltIn.Count + 1, releases.Count);
        Assert.Equal([Next(), .. BuiltIn.Select(r => r.Version)],
            releases.Select(li => li.QuerySelector(".site-releases__version")!.TextContent));
        Assert.Contains("3 Jan 2027", releases[0].TextContent, StringComparison.Ordinal);
        Assert.Equal(NewsText.Page(NewsText.PatchSlug(Next())), releases[0].QuerySelector("a")!.GetAttribute("href"));
    }

    [Fact]
    public void Get_shows_the_release_day_of_a_build_released_after_the_site()
    {
        Use();
        Configuration["Site:Downloads"] = "true";
        var id = Next() + "+0123abcd";
        var dir = Folder(id + "@9", Jan2, issued: "2027-01-03T10:00:00Z");
        var zip = Path.Combine(dir, $"ssx3-{id}.zip");
        File.WriteAllBytes(zip, new byte[1024]);
        File.WriteAllText(zip + ".sha256",
            $"{Convert.ToHexStringLower(SHA256.HashData(File.ReadAllBytes(zip)))}  ssx3-{id}.zip\n");
        File.WriteAllText(Path.Combine(dir, "README.txt"), "The tester guide.\n");
        Directory.CreateSymbolicLink(Path.Combine(root, "current"), id + "@9");
        SignIn(1001, "Zephyr");

        var facts = Render<GetPage>().FindAll("[data-test=download] .site-pairs div")
            .ToDictionary(d => d.QuerySelector("dt")!.TextContent, d => d.QuerySelector("dd")!.TextContent);
        Assert.Equal((id, "3 Jan 2027"), (facts["Build"], facts["Released"]));
    }
}
