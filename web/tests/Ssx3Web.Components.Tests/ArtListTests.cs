using Xunit;

namespace Ssx3Web.Components.Tests;

/// <summary>
/// Round WB0 (WEB.md 13, "Copyright drift"): every file the site serves, other than its own CSS and JavaScript, is
/// listed in web/ART.md with its origin. A screenshot or a logo added without an entry fails the build.
/// </summary>
public sealed class ArtListTests
{
    [Fact]
    public void Every_asset_is_listed_in_ART_md()
    {
        var web = FindWeb();
        var wwwroot = Path.Combine(web, "src", "Ssx3Web", "wwwroot");
        var list = File.ReadAllText(Path.Combine(web, "ART.md"));

        var missing = Directory.EnumerateFiles(wwwroot, "*", SearchOption.AllDirectories)
            .Select(f => Path.GetRelativePath(wwwroot, f).Replace(Path.DirectorySeparatorChar, '/'))
            .Where(f => !IsOwnCode(f))
            .Where(f => !list.Contains($"\n- `{f}`: ", StringComparison.Ordinal))
            .Order(StringComparer.Ordinal)
            .ToList();

        Assert.True(missing.Count == 0, "Not in web/ART.md:\n" + string.Join("\n", missing));
    }

    private static bool IsOwnCode(string path) =>
        (path.StartsWith("css/", StringComparison.Ordinal) && path.EndsWith(".css", StringComparison.Ordinal))
        || (path.StartsWith("js/", StringComparison.Ordinal) && path.EndsWith(".js", StringComparison.Ordinal));

    /// <summary>The web/ folder, found from the test's output folder.</summary>
    private static string FindWeb()
    {
        for (var dir = new DirectoryInfo(AppContext.BaseDirectory); dir is not null; dir = dir.Parent)
        {
            if (File.Exists(Path.Combine(dir.FullName, "ART.md"))
                && Directory.Exists(Path.Combine(dir.FullName, "src")))
            {
                return dir.FullName;
            }
        }
        throw new DirectoryNotFoundException("web/ART.md not found above " + AppContext.BaseDirectory);
    }
}
