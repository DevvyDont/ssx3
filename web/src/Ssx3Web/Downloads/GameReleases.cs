using System.Collections.Concurrent;
using System.Globalization;
using Ssx3Web.Components.Site;
using SSX3Plus.Core;

namespace Ssx3Web.Downloads;

/// <summary>
/// Round PNV (WEB.md 4 "/news", "/admin/news"): every released version of the game, newest first: the versions built
/// into the site (<see cref="NewsText.EmbeddedReleases"/>, the fork's tools/pc/RELEASES when the site was built) and,
/// read at each call, the releases in the box's downloads folder (<c>Site:DownloadsPath</c>, where <c>ssx3-ops web
/// downloads-add</c> puts every release in a folder <c>{id}@{seq}</c>), so a game release made after the site's build
/// shows without a rebuild. A folder counts when its name has the shape <see cref="ClientDownloads"/> accepts and it
/// is a folder, not a link (<c>current</c> is one); its date is the day its signed manifest was issued when
/// <c>manifest.txt</c> reads (the launcher's reader; the box checked its signature) and names the folder's build,
/// else the day the folder was last written. A version is listed once: the built-in line wins, then a version's
/// earliest folder (a re-issue gets a folder of its own). The folder is listed per call (a few entries: the box keeps
/// the newest few); a folder's date is kept until the folder or its manifest changes. Anything missing, unreadable or
/// malformed means the built-in list alone, never an error. Not gated on <c>Site:Downloads</c>: a release is released
/// whether or not /get offers its zip.
/// </summary>
public sealed partial class GameReleases(IConfiguration configuration, ILogger<GameReleases> log)
{
    /// <summary>The most entries of the downloads folder looked at.</summary>
    internal const int MaxEntries = 256;

    private readonly ConcurrentDictionary<string, (FolderStamp Stamp, DateOnly Date)> dates =
        new(StringComparer.Ordinal);

    /// <summary>Every released version, newest first (<see cref="Newer"/>).</summary>
    public IReadOnlyList<GameRelease> All() => Merge(NewsText.EmbeddedReleases, Downloaded());

    /// <summary>The built-in list and the downloads folder's releases as one: by version once (the built-in line
    /// wins, then the earliest date), newest first.</summary>
    internal static IReadOnlyList<GameRelease> Merge(IReadOnlyList<GameRelease> embedded,
        IEnumerable<GameRelease> downloaded)
    {
        var seen = new HashSet<string>(embedded.Select(r => r.Version), StringComparer.Ordinal);
        var extra = downloaded.Where(r => !seen.Contains(r.Version))
            .GroupBy(r => r.Version, StringComparer.Ordinal)
            .Select(g => g.OrderBy(r => r.Date).ThenBy(r => r.Id, StringComparer.Ordinal).First());
        var list = embedded.Concat(extra).ToList();
        list.Sort((a, b) => Newer(a, b));
        return list;
    }

    /// <summary>Negative when <paramref name="a"/> is the newer release: the higher version (MAJOR.MINOR.PATCH
    /// numerically, then semantic versioning's pre-release order), then the later date.</summary>
    internal static int Newer(GameRelease a, GameRelease b)
    {
        var byVersion = CompareVersions(b.Version, a.Version);
        return byVersion != 0 ? byVersion : b.Date.CompareTo(a.Date);
    }

    /// <summary>-1, 0 or 1 as <paramref name="a"/> is below, equal to or above <paramref name="b"/>: the dotted
    /// numbers before the first "-" by value, then no pre-release above any, then the pre-release's dotted parts
    /// (numbers by value and below words, words in ordinal order, more parts above fewer); finally ordinal.</summary>
    internal static int CompareVersions(string a, string b)
    {
        var (coreA, preA) = Split(a);
        var (coreB, preB) = Split(b);
        var order = CompareParts(coreA.Split('.'), coreB.Split('.'));
        if (order == 0)
        {
            order = (preA, preB) switch
            {
                (null, null) => 0,
                (null, _) => 1,
                (_, null) => -1,
                _ => CompareParts(preA.Split('.'), preB.Split('.')),
            };
        }
        return order != 0 ? order : Math.Sign(string.CompareOrdinal(a, b));

        static (string Core, string? Pre) Split(string v) =>
            v.IndexOf('-', StringComparison.Ordinal) is var dash and >= 0 ? (v[..dash], v[(dash + 1)..]) : (v, null);
    }

    private static int CompareParts(string[] x, string[] y)
    {
        for (var i = 0; i < Math.Min(x.Length, y.Length); i++)
        {
            bool nx = IsNumber(x[i]), ny = IsNumber(y[i]);
            var order = (nx, ny) switch
            {
                (true, true) => CompareNumbers(x[i], y[i]),
                (true, false) => -1,
                (false, true) => 1,
                _ => Math.Sign(string.CompareOrdinal(x[i], y[i])),
            };
            if (order != 0)
            {
                return order;
            }
        }
        return x.Length.CompareTo(y.Length);
    }

    private static bool IsNumber(string s) => s.Length > 0 && s.All(char.IsAsciiDigit);

    /// <summary>Two digit strings by value, at any length.</summary>
    private static int CompareNumbers(string x, string y)
    {
        x = x.TrimStart('0');
        y = y.TrimStart('0');
        return x.Length != y.Length ? x.Length.CompareTo(y.Length) : Math.Sign(string.CompareOrdinal(x, y));
    }

    /// <summary>The releases the downloads folder holds, in no order; none when it is unset, missing or
    /// unreadable.</summary>
    private List<GameRelease> Downloaded()
    {
        var found = new List<GameRelease>();
        if (configuration["Site:DownloadsPath"] is not { Length: > 0 } root)
        {
            return found;
        }
        try
        {
            var folder = new DirectoryInfo(root);
            if (!folder.Exists)
            {
                return found;
            }
            var options = new EnumerationOptions { RecurseSubdirectories = false, IgnoreInaccessible = true };
            foreach (var dir in folder.EnumerateDirectories("*", options).Take(MaxEntries))
            {
                if (dir.Attributes.HasFlag(FileAttributes.ReparsePoint)
                    || ClientDownloads.IdShape().Match(dir.Name) is not { Success: true } match)
                {
                    continue;
                }
                var id = match.Groups["id"].Value;
                var commit = id[(id.IndexOf('+', StringComparison.Ordinal) + 1)..];
                found.Add(new GameRelease(match.Groups["version"].Value, commit, DateOf(dir, id), id));
            }
        }
        catch (Exception e) when (e is IOException or UnauthorizedAccessException or System.Security.SecurityException)
        {
            LogUnreadable(e.GetType().Name);
            found.Clear();
        }
        if (dates.Count > 4 * MaxEntries)
        {
            dates.Clear();
        }
        return found;
    }

    /// <summary>The day <paramref name="dir"/>'s release was issued: its manifest's, else the folder's.</summary>
    private DateOnly DateOf(DirectoryInfo dir, string id)
    {
        var manifest = new FileInfo(Path.Combine(dir.FullName, "manifest.txt"));
        var stamp = new FolderStamp(dir.LastWriteTimeUtc, manifest.Exists ? manifest.Length : -1,
            manifest.Exists ? manifest.LastWriteTimeUtc : default);
        if (dates.TryGetValue(dir.FullName, out var kept) && kept.Stamp == stamp)
        {
            return kept.Date;
        }
        var date = Issued(manifest, id, dir.Name) ?? DateOnly.FromDateTime(stamp.Folder);
        dates[dir.FullName] = (stamp, date);
        return date;
    }

    /// <summary>The manifest's issue day when it reads and names build <paramref name="id"/>, else null.</summary>
    private DateOnly? Issued(FileInfo manifest, string id, string folder)
    {
        if (!manifest.Exists || manifest.Length > UpdateChannel.MaxEnvelope)
        {
            return null;
        }
        try
        {
            var read = ReleaseManifest.Parse(Envelope.Parse(File.ReadAllBytes(manifest.FullName)).Manifest);
            if (!string.Equals(read.Game.Id, id, StringComparison.Ordinal))
            {
                LogOther(folder);
                return null;
            }
            return DateOnly.TryParseExact(read.Issued.AsSpan(0, 10), "yyyy-MM-dd", CultureInfo.InvariantCulture,
                DateTimeStyles.None, out var day) ? day : null;
        }
        catch (ManifestRefusedException e)
        {
            LogRefused(folder, e.Code);
            return null;
        }
        catch (Exception e) when (e is IOException or UnauthorizedAccessException)
        {
            LogUnreadable(e.GetType().Name);
            return null;
        }
    }

    /// <summary>What a folder's kept date was read from.</summary>
    private readonly record struct FolderStamp(DateTime Folder, long ManifestLength, DateTime ManifestWritten);

    [LoggerMessage(Level = LogLevel.Warning, Message = "releases: the downloads folder couldn't be read ({Error})")]
    private partial void LogUnreadable(string error);

    [LoggerMessage(Level = LogLevel.Warning,
        Message = "releases: {Folder}'s manifest refused ({Code}); the folder's date is used")]
    private partial void LogRefused(string folder, RefusalCode code);

    [LoggerMessage(Level = LogLevel.Warning,
        Message = "releases: {Folder}'s manifest names another build; the folder's date is used")]
    private partial void LogOther(string folder);
}
