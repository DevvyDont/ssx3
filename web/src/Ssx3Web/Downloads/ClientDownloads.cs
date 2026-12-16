using System.Text.RegularExpressions;

namespace Ssx3Web.Downloads;

/// <summary>The client build /get serves: its id (<c>0.6.2-alpha+a70a1d1c</c>), version, zip, size, sha256 (from its
/// .sha256 file), the tester guide's text, and when it was added.</summary>
public sealed record ClientDownload(string Id, string Version, string FileName, string FullPath, long Size, string Sha256,
    string Guide, DateTimeOffset AddedAt);

/// <summary>
/// Round WB6b (WEB.md 4 "/get", Q-WEB7): the client zip signed-in riders download. <c>Site:Downloads</c> turns it on
/// (off unless "true"); <c>Site:DownloadsPath</c> is the box's downloads folder, mounted read-only (<c>ssx3-ops web
/// downloads-add</c> fills it and checks every zip first): <c>current</c> names the folder of the build in use, which
/// holds <c>ssx3-{id}.zip</c>, its <c>.sha256</c> and <c>README.txt</c>. Read at each request (a few small files), so a
/// new build shows without a restart; anything missing or malformed means no download. Round LW: a release with the
/// launcher's update channel is in a folder named <c>{id}@{seq}</c> (its release number: a re-issue of an id gets a
/// folder of its own), which also holds the envelope and the two update zips (<see cref="UpdateChannel"/>).
/// </summary>
public sealed partial class ClientDownloads(IConfiguration configuration, ILogger<ClientDownloads> log)
{
    private const long MaxGuide = 64 * 1024;

    /// <summary>Downloads are on.</summary>
    public bool Enabled => string.Equals(configuration["Site:Downloads"], "true", StringComparison.OrdinalIgnoreCase);

    /// <summary>The build in use, or null (off, none yet, or something missing).</summary>
    public ClientDownload? Current()
    {
        if (!Enabled || configuration["Site:DownloadsPath"] is not { Length: > 0 } root)
        {
            return null;
        }
        try
        {
            var current = new DirectoryInfo(Path.Combine(root, "current"));
            if (!current.Exists || current.ResolveLinkTarget(returnFinalTarget: true) is not DirectoryInfo target
                || IdShape().Match(target.Name) is not { Success: true } match)
            {
                return null;
            }
            var id = match.Groups["id"].Value;
            var zip = new FileInfo(Path.Combine(target.FullName, $"ssx3-{id}.zip"));
            var sums = Path.Combine(target.FullName, $"ssx3-{id}.zip.sha256");
            var guide = new FileInfo(Path.Combine(target.FullName, "README.txt"));
            if (!zip.Exists || !File.Exists(sums) || !guide.Exists || guide.Length > MaxGuide)
            {
                return null;
            }
            var sha = File.ReadAllText(sums).Split(' ', 2)[0];
            if (!Sha256Shape().IsMatch(sha))
            {
                return null;
            }
            return new ClientDownload(id, match.Groups["version"].Value, zip.Name, zip.FullName, zip.Length, sha,
                File.ReadAllText(guide.FullName), new DateTimeOffset(target.LastWriteTimeUtc, TimeSpan.Zero));
        }
        catch (Exception e) when (e is IOException or UnauthorizedAccessException)
        {
            log.LogWarning("downloads: the folder couldn't be read ({Error})", e.GetType().Name);
            return null;
        }
    }

    /// <summary>A release folder's name: <c>{id}</c> or <c>{id}@{seq}</c>, the id <c>{version}+{fork8}</c>; anchored at
    /// the very end (round PNV: also the site's list of releases, <see cref="GameReleases"/>).</summary>
    [GeneratedRegex(@"^(?<id>(?<version>[0-9]+\.[0-9]+\.[0-9]+(-[a-z0-9.]+)?)\+[0-9a-f]{8})(@[1-9][0-9]{0,17})?\z")]
    internal static partial Regex IdShape();

    [GeneratedRegex("^[0-9a-f]{64}$")]
    private static partial Regex Sha256Shape();
}
