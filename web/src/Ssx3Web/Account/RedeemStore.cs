using System.Collections.Concurrent;
using System.Security.Cryptography;
using System.Threading.RateLimiting;
using Microsoft.AspNetCore.DataProtection;

namespace Ssx3Web.Account;

/// <summary>
/// Round WR (WEB.md 6.14): a new tester makes their account on the website. After Discord, a Discord id with no account
/// gets a pending redemption here, in memory for <see cref="Lifetime"/>: the Discord id, its username and the
/// two-factor answer stay on the server; the browser holds only a random ticket (<see cref="CookieName"/>). The redeem
/// page reads it, takes the invite code and the rider name, and asks the hub to make the account (the hub does the
/// work, with the game's own rules). An invite link's code (<c>/redeem?code=...</c>) waits encrypted in
/// <see cref="CodeCookieName"/>, so the address drops it at once and it survives the trip through Discord. Limits on
/// top of the hub's: <see cref="TriesPerTicket"/> tries a ticket, and <c>Site:RedeemPerMinute</c> a minute per caller
/// (<see cref="SiteLimits.Caller"/>), in memory only.
/// </summary>
public sealed class RedeemStore : IDisposable
{
    /// <summary>The pending redemption's ticket: <c>__Host-</c> (Secure, Path=/, no Domain), HttpOnly, Lax (it comes
    /// back with Discord's return).</summary>
    public const string CookieName = "__Host-ssx3web-redeem";

    /// <summary>An invite link's code, encrypted with the site's data protection keys.</summary>
    public const string CodeCookieName = "__Host-ssx3web-invite";

    /// <summary>How long a pending redemption waits (the hub's invite page waits as long: FLOW_TTL).</summary>
    public static readonly TimeSpan Lifetime = TimeSpan.FromMinutes(10);

    /// <summary>How long an invite link's code waits for its rider to sign in.</summary>
    public static readonly TimeSpan CodeLifetime = TimeSpan.FromMinutes(30);

    /// <summary>At most this many pending redemptions at once (the hub's FLOWS_MAX).</summary>
    public const int Max = 2000;

    /// <summary>A ticket's tries at making the account (the hub counts 5 wrong codes per Discord id on its own).
    /// </summary>
    public const int TriesPerTicket = 10;

    private readonly ConcurrentDictionary<string, Entry> pending = new(StringComparer.Ordinal);
    private readonly TimeProvider clock;
    private readonly ITimeLimitedDataProtector codes;
    private readonly PartitionedRateLimiter<string> callers;

    /// <summary>The store, on <paramref name="clock"/>; <c>Site:RedeemPerMinute</c> (default 10) tries a minute per
    /// caller.</summary>
    public RedeemStore(TimeProvider clock, IDataProtectionProvider protection, IConfiguration configuration)
    {
        this.clock = clock;
        codes = protection.CreateProtector("Ssx3Web.Account.RedeemStore.Code").ToTimeLimitedDataProtector();
        var perMinute = SiteLimits.Read(configuration, "Site:RedeemPerMinute", 10);
        callers = PartitionedRateLimiter.Create<string, string>(caller => RateLimitPartition.GetFixedWindowLimiter(
            caller, _ => new FixedWindowRateLimiterOptions
            {
                PermitLimit = perMinute,
                Window = TimeSpan.FromMinutes(1),
            }));
    }

    /// <summary>A Discord sign-in waiting to redeem an invite: never shown to anyone but its own browser's page, and
    /// never written down.</summary>
    /// <param name="Ticket">The browser's ticket.</param>
    /// <param name="DiscordId">The Discord id (digits).</param>
    /// <param name="DiscordName">Its username at sign-in ("" when Discord sent none).</param>
    /// <param name="TwoFactor">Discord said two-factor sign-in is on (the session notes it for staff only).</param>
    /// <param name="Expires">When it stops waiting.</param>
    public sealed record Pending(string Ticket, string DiscordId, string DiscordName, bool TwoFactor,
        DateTimeOffset Expires);

    private sealed class Entry(Pending value)
    {
        public Pending Value { get; } = value;

        public int Tries;
    }

    /// <summary>How many redemptions wait now (the tests').</summary>
    public int Count => pending.Count;

    /// <summary>A new pending redemption for <paramref name="discordId"/>. @return its ticket, or null when
    /// <see cref="Max"/> wait already.</summary>
    public string? Start(string discordId, string discordName, bool twoFactor)
    {
        var now = clock.GetUtcNow();
        foreach (var (key, entry) in pending)
        {
            if (entry.Value.Expires <= now)
            {
                pending.TryRemove(key, out _);
            }
        }
        if (pending.Count >= Max)
        {
            return null;
        }
        var ticket = Base64Url(RandomNumberGenerator.GetBytes(16));
        pending[ticket] = new Entry(new Pending(ticket, discordId, discordName, twoFactor, now + Lifetime));
        return ticket;
    }

    /// <summary>The pending redemption of <paramref name="ticket"/>, or null (none, or past its time).</summary>
    public Pending? Get(string? ticket) =>
        ticket is { Length: > 0 and <= 64 } t && pending.TryGetValue(t, out var entry)
        && entry.Value.Expires > clock.GetUtcNow()
            ? entry.Value
            : null;

    /// <summary>Counts one try at making the account. @return false when the ticket's tries are spent (or it is
    /// gone).</summary>
    public bool TakeTry(string ticket) =>
        pending.TryGetValue(ticket, out var entry) && Interlocked.Increment(ref entry.Tries) <= TriesPerTicket;

    /// <summary>Counts one try from <paramref name="caller"/>. @return false when it is over its limit this minute.
    /// </summary>
    public bool TakeCaller(string caller)
    {
        using var lease = callers.AttemptAcquire(caller);
        return lease.IsAcquired;
    }

    /// <summary>Forgets <paramref name="ticket"/> (the account is made, or the rider can't redeem).</summary>
    public void End(string? ticket)
    {
        if (ticket is not null)
        {
            pending.TryRemove(ticket, out _);
        }
    }

    /// <summary>An invite code (<see cref="NormalizeCode"/>'s) as its cookie's value, encrypted, good for
    /// <see cref="CodeLifetime"/>.</summary>
    public string ProtectCode(string code) => codes.Protect(code, CodeLifetime);

    /// <summary>The invite code in a cookie's <paramref name="value"/>, or null (none, tampered with, or old).
    /// </summary>
    public string? UnprotectCode(string? value)
    {
        if (value is not { Length: > 0 and <= 1024 })
        {
            return null;
        }
        try
        {
            return NormalizeCode(codes.Unprotect(value));
        }
        catch (CryptographicException)
        {
            return null;
        }
    }

    /// <summary>
    /// An invite code as the hub shows it (<c>XXXXX-XXXXX</c>, two groups of five letters and digits), from the code as
    /// typed: any case, the dash and spaces optional (the hub reads it the same way: HUB.md 34.1). Null when it isn't
    /// ten letters and digits.
    /// </summary>
    public static string? NormalizeCode(string? text)
    {
        if (text is null || text.Length > 40)
        {
            return null;
        }
        var cells = new string([.. text.Where(char.IsAsciiLetterOrDigit).Select(char.ToUpperInvariant)]);
        return cells.Length == 10 && text.All(c => char.IsAsciiLetterOrDigit(c) || c is '-' or ' ')
            ? cells[..5] + "-" + cells[5..]
            : null;
    }

    /// <summary>The options of this round's cookies, set for <paramref name="life"/> (or to delete one).</summary>
    public static CookieOptions Cookie(TimeSpan? life = null) => new()
    {
        HttpOnly = true,
        Secure = true,
        SameSite = SameSiteMode.Lax,
        Path = "/",
        IsEssential = true,
        MaxAge = life,
    };

    /// <inheritdoc />
    public void Dispose() => callers.Dispose();

    private static string Base64Url(byte[] bytes) =>
        Convert.ToBase64String(bytes).TrimEnd('=').Replace('+', '-').Replace('/', '_');
}
