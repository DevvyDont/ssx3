using System.Collections.Concurrent;
using System.Text.RegularExpressions;
using Ssx3Web.Hub;
using SSX3Plus.Core;

namespace Ssx3Web.Downloads;

/// <summary>The release the update channel offers: the folder <c>downloads/current</c> named when it was read, the
/// envelope's bytes as they are, and the manifest they carry.</summary>
public sealed record UpdateRelease(string Folder, byte[] Envelope, ReleaseManifest Manifest)
{
    /// <summary>The manifest's entry for the update zip <paramref name="name"/> (the game's or the launcher's), or null
    /// for any other name.</summary>
    public ZipRef? Zip(string name) =>
        string.Equals(name, Manifest.Game.Zip.Name, StringComparison.Ordinal) ? Manifest.Game.Zip
        : string.Equals(name, Manifest.Launcher.Zip.Name, StringComparison.Ordinal) ? Manifest.Launcher.Zip
        : null;
}

/// <summary>
/// Round LW (the launcher's DESIGN.md 2.4 item 4, 2.8; notes/launcher/RELEASE.md 7): the SSX3+ launcher's update
/// channel. <c>downloads/current</c> (<c>ssx3-ops web downloads-add</c> lays it out and checks the envelope's signature
/// with the release's public keys) holds <c>manifest.txt</c>, the signed envelope, beside the two update zips it names
/// and /get's first-install zip. Read at each request, the link resolved once, so the envelope and the zips served
/// with it always come from one folder, and a switch shows at the next request: the old envelope is never served
/// after it. The envelope is read with the launcher's own reader (<c>SSX3Plus.Core</c>'s ReleaseManifest.cs, linked):
/// its form, the canonical form, the schema, the paths and this site's channel; anything refused means no update.
/// </summary>
public sealed partial class UpdateChannel(IConfiguration configuration, ClientDownloads downloads,
    ILogger<UpdateChannel> log)
{
    /// <summary>The largest envelope read (RELEASE.md 2: 8 MiB).</summary>
    public const int MaxEnvelope = 8 << 20;

    /// <summary>The channel this site serves: <c>Site:UpdateChannel</c>, else "alpha" (DESIGN.md 2.8).</summary>
    public string Channel => configuration["Site:UpdateChannel"] is { } c && ChannelShape().IsMatch(c) ? c : "alpha";

    /// <summary>The per-key daily cap on update downloads (<c>Site:UpdateDailyCap</c>, default 20).</summary>
    public int DailyCap => SiteLimits.Read(configuration, "Site:UpdateDailyCap", 20);

    /// <summary>The release on offer, or null (downloads off, no folder, a folder without an envelope: a 0.7.x
    /// release, or an envelope the reader refuses).</summary>
    public UpdateRelease? Current()
    {
        if (!downloads.Enabled || configuration["Site:DownloadsPath"] is not { Length: > 0 } root)
        {
            return null;
        }
        try
        {
            var current = new DirectoryInfo(Path.Combine(root, "current"));
            if (!current.Exists || current.ResolveLinkTarget(returnFinalTarget: true) is not DirectoryInfo target)
            {
                return null;
            }
            var file = new FileInfo(Path.Combine(target.FullName, "manifest.txt"));
            if (!file.Exists || file.Length > MaxEnvelope)
            {
                return null;
            }
            var bytes = File.ReadAllBytes(file.FullName);
            var (manifest, _) = Envelope.Parse(bytes);
            return new UpdateRelease(target.FullName, bytes, ReleaseManifest.Parse(manifest, Channel));
        }
        catch (ManifestRefusedException e)
        {
            LogRefused(e.Code);
            return null;
        }
        catch (Exception e) when (e is IOException or UnauthorizedAccessException)
        {
            LogUnreadable(e.GetType().Name);
            return null;
        }
    }

    [LoggerMessage(Level = LogLevel.Warning, Message = "update: downloads/current's envelope refused ({Code})")]
    private partial void LogRefused(RefusalCode code);

    [LoggerMessage(Level = LogLevel.Warning, Message = "update: the downloads folder couldn't be read ({Error})")]
    private partial void LogUnreadable(string error);

    [GeneratedRegex(@"^[a-z][a-z0-9\-]{0,31}\z")]
    private static partial Regex ChannelShape();
}

/// <summary>What the game server says about a linked account.</summary>
public enum LinkedAccount
{
    /// <summary>The account is in good standing.</summary>
    Ok,

    /// <summary>Banned: its links end.</summary>
    Banned,

    /// <summary>Deleted (the game server doesn't know it): its links end.</summary>
    Gone,

    /// <summary>The game server didn't answer: nothing ends, try again later.</summary>
    Unknown,
}

/// <summary>
/// Round LW (DESIGN.md 2.4, "The website's check"): a linked account's standing, through the internal read the site
/// already makes (<c>GET /i/v1/accounts/{id}</c>), kept a minute per account. An unanswered read isn't kept.
/// </summary>
public sealed class LinkedAccounts(HubClient hub, TimeProvider time)
{
    /// <summary>How long an answer is kept.</summary>
    public static readonly TimeSpan Keep = TimeSpan.FromMinutes(1);

    private readonly ConcurrentDictionary<long, (LinkedAccount State, DateTimeOffset At)> cache = new();

    /// <summary>The account's standing, from the cache when fresh.</summary>
    public async Task<LinkedAccount> GetAsync(long accountId, CancellationToken cancel = default)
    {
        var now = time.GetUtcNow();
        if (cache.TryGetValue(accountId, out var kept) && now >= kept.At && now - kept.At < Keep)
        {
            return kept.State;
        }
        var reply = await hub.GetAccountAsync(accountId, cancel);
        var state = reply switch
        {
            { Outcome: HubOutcome.Ok, Value.Account: { } account } => account.Banned ? LinkedAccount.Banned
                : LinkedAccount.Ok,
            { Outcome: HubOutcome.Error, Status: 404 } => LinkedAccount.Gone,
            _ => LinkedAccount.Unknown,
        };
        if (state != LinkedAccount.Unknown)
        {
            if (cache.Count > 10_000)
            {
                cache.Clear();
            }
            cache[accountId] = (state, now);
        }
        return state;
    }
}
