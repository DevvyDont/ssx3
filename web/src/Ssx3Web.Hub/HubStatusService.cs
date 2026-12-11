using Microsoft.Extensions.Options;

namespace Ssx3Web.Hub;

/// <summary>Round WB1 (WEB.md 5, "Status"): the state chip the site shows.</summary>
public enum HubState
{
    /// <summary>The hub answered and is open.</summary>
    Online,

    /// <summary>The hub answered and is in maintenance (the kill switch's level 1).</summary>
    Maintenance,

    /// <summary>The site couldn't read the hub's status: never faked as anything else.</summary>
    Unreachable,
}

/// <summary>Round WB1: one status read, as the pages show it.</summary>
/// <param name="State">The chip.</param>
/// <param name="Status">The hub's status; null when unreachable.</param>
/// <param name="CheckedAt">When the site asked.</param>
public sealed record HubStatusSnapshot(HubState State, HubStatus? Status, DateTimeOffset CheckedAt);

/// <summary>
/// Round WB1 (WEB.md 3.4, 4): the hub's status, read at most every <see cref="HubOptions.StatusCacheSeconds"/>
/// (an unreachable hub every <see cref="HubOptions.UnreachableCacheSeconds"/>), so pages never wait on the hub
/// more than once per window. One read at a time.
/// </summary>
public sealed class HubStatusService(HubClient hub, IOptions<HubOptions> options, TimeProvider time) : IDisposable
{
    private readonly SemaphoreSlim gate = new(1, 1);
    private HubStatusSnapshot? last;

    /// <summary>The cached status, or a fresh read when it is older than its window.</summary>
    public async Task<HubStatusSnapshot> GetAsync(CancellationToken cancel = default)
    {
        if (Fresh(last) is { } cached)
        {
            return cached;
        }
        await gate.WaitAsync(cancel);
        try
        {
            if (Fresh(last) is { } again)
            {
                return again;
            }
            var result = await hub.GetStatusAsync(cancel);
            var now = time.GetUtcNow();
            last = result is { Outcome: HubOutcome.Ok, Value: { } status }
                ? new HubStatusSnapshot(status.Maintenance.On ? HubState.Maintenance : HubState.Online, status, now)
                : new HubStatusSnapshot(HubState.Unreachable, null, now);
            return last;
        }
        finally
        {
            gate.Release();
        }
    }

    /// <inheritdoc />
    public void Dispose() => gate.Dispose();

    private HubStatusSnapshot? Fresh(HubStatusSnapshot? snapshot)
    {
        if (snapshot is null)
        {
            return null;
        }
        var window = snapshot.State == HubState.Unreachable
            ? options.Value.UnreachableCacheSeconds
            : options.Value.StatusCacheSeconds;
        return time.GetUtcNow() - snapshot.CheckedAt < TimeSpan.FromSeconds(window) ? snapshot : null;
    }
}
