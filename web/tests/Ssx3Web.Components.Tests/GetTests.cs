using System.Security.Cryptography;
using Bunit;
using Microsoft.Extensions.DependencyInjection;
using Ssx3Web.Components.Pages.Get;
using Ssx3Web.Data;
using Ssx3Web.Downloads;
using Xunit;

namespace Ssx3Web.Components.Tests;

/// <summary>
/// Round WB6b (WEB.md 4 "/get", Q-WEB7): the client build /get offers: read from the downloads folder's
/// <c>current</c> (as <c>ssx3-ops web downloads-add</c> lays it out), off unless Site:Downloads is "true", nothing when a
/// file is missing or malformed; the page's facts, download link, guide and patch notes; the counts per account.
/// </summary>
public sealed class GetTests : HubTestContext
{
    private const string Id = "0.6.2-alpha+a70a1d1c";
    private static CancellationToken Cancel => Xunit.TestContext.Current.CancellationToken;
    private readonly string root = Path.Combine(Path.GetTempPath(), "ssx3web-dl-" + Guid.NewGuid().ToString("N"));

    /// <summary>A build in DIR/ID: a zip, its .sha256 and a guide; current points at it.</summary>
    private string Build(string id = Id, string? sha = null, bool guide = true)
    {
        var dir = Directory.CreateDirectory(Path.Combine(root, id)).FullName;
        var zip = Path.Combine(dir, $"ssx3-{id}.zip");
        File.WriteAllBytes(zip, new byte[3 * 1024 * 1024]);
        var hash = Convert.ToHexStringLower(SHA256.HashData(File.ReadAllBytes(zip)));
        File.WriteAllText(zip + ".sha256", $"{sha ?? hash}  ssx3-{id}.zip\n");
        if (guide)
        {
            File.WriteAllText(Path.Combine(dir, "README.txt"), "SSX 3 Online alpha\n\n1. Unzip.\n2. <Run> ssx3.exe.\n");
        }
        var current = Path.Combine(root, "current");
        if (File.Exists(current) || Directory.Exists(current))
        {
            File.Delete(current);
        }
        Directory.CreateSymbolicLink(current, id);
        return hash;
    }

    private void Use(bool on = true)
    {
        Configuration["Site:Downloads"] = on ? "true" : "false";
        Configuration["Site:DownloadsPath"] = root;
    }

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

    [Fact]
    public void The_build_in_use_is_read_from_current_with_its_checksum_and_guide()
    {
        var hash = Build();
        Use();
        var build = Services.GetRequiredService<ClientDownloads>().Current();
        Assert.NotNull(build);
        Assert.Equal((Id, "0.6.2-alpha", $"ssx3-{Id}.zip", 3L * 1024 * 1024, hash), (build.Id, build.Version, build.FileName, build.Size, build.Sha256));
        Assert.StartsWith("SSX 3 Online alpha", build.Guide, StringComparison.Ordinal);
    }

    [Fact]
    public void Off_or_malformed_means_no_download()
    {
        Build();
        Use(on: false);
        Assert.Null(Services.GetRequiredService<ClientDownloads>().Current());
    }

    [Theory]
    [InlineData("not-a-sha", true)]
    [InlineData(null, false)]
    public void A_bad_checksum_or_a_missing_guide_means_no_download(string? sha, bool guide)
    {
        Build(sha: sha, guide: guide);
        Use();
        Assert.Null(Services.GetRequiredService<ClientDownloads>().Current());
    }

    [Fact]
    public void A_folder_name_that_isnt_a_release_id_means_no_download()
    {
        Build(id: "latest");
        Use();
        Assert.Null(Services.GetRequiredService<ClientDownloads>().Current());
    }

    [Fact]
    public async Task The_page_shows_the_build_its_link_guide_and_patch_notes()
    {
        var hash = Build();
        Use();
        SignIn(1001, "Zephyr");
        var news = Services.GetRequiredService<NewsStore>();
        var post = await news.CreateAsync(new NewsDraft("patch-0-6-2-alpha", NewsStore.Patch, "0.6.2-alpha", "Patch notes: 0.6.2", "- x"), 1002, "Kestrel", Cancel);
        await news.SetPublishedAsync(post, true, Cancel);
        var page = Render<GetPage>();

        var download = page.Find("[data-test=download]");
        Assert.Contains(hash, download.TextContent, StringComparison.Ordinal);
        Assert.Contains("3.0 MB", download.TextContent, StringComparison.Ordinal);
        var link = page.Find("[data-test=download-button]");
        Assert.Equal("get/download/0.6.2-alpha%2Ba70a1d1c", link.GetAttribute("href"));
        Assert.Equal($"ssx3-{Id}.zip", link.GetAttribute("download"));
        Assert.Contains("2. <Run> ssx3.exe.", page.Find("[data-test=guide] pre").TextContent, StringComparison.Ordinal);   // text
        Assert.Contains(page.FindAll("[data-test=download] a"), a => a.GetAttribute("href") == "news/patch-0-6-2-alpha");
    }

    [Fact]
    public void Without_a_build_the_page_says_so()
    {
        Use(on: false);
        SignIn(1001, "Zephyr");
        var page = Render<GetPage>();
        Assert.Contains("isn't available right now", page.Find("[data-test=download]").TextContent, StringComparison.Ordinal);
        Assert.Empty(page.FindAll("[data-test=guide]"));
    }

    [Fact]
    public async Task Downloads_count_per_account_and_build()
    {
        var store = Services.GetRequiredService<DownloadStore>();
        await store.CountAsync(1001, Id, Cancel);
        await store.CountAsync(1001, Id, Cancel);
        await store.CountAsync(1002, Id, Cancel);
        var mine = Assert.Single(await store.ForAccountAsync(1001, Cancel));
        Assert.Equal((Id, 2), (mine.DownloadId, mine.Count));
        Assert.Equal(2, await store.RidersAsync(Id, Cancel));
    }
}
