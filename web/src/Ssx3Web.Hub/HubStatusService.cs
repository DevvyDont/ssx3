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
/// <param name="CheckedAt">When the site asked: the wall clock, for display (freshness is monotonic).</param>
public sealed record HubStatusSnapshot(HubState State, HubStatus? Status, DateTimeOffset CheckedAt);

/// <summary>
/// Round WB1 (WEB.md 3.4, 4): the hub's status, read at most every <see cref="HubOptions.StatusCacheSeconds"/>
/// (an unreachable hub every <see cref="HubOptions.UnreachableCacheSeconds"/>), so pages never wait on the hub
/// more than once per window. One read at a time. The windows run on the monotonic clock
/// (<see cref="TimeProvider.GetTimestamp"/>), so a wall clock stepped back can't hold a stale status.
/// </summary>
public sealed class HubStatusService(HubClient hub, IOptions<HubOptions> options, TimeProvider time,
    IHubFaultSink? faults = null) : IDisposable
{
    private readonly SemaphoreSlim gate = new(1, 1);
    private Entry? last;

    /// <summary>The cached status, or a fresh read when it is older than its window. Round WB7c: an unreachable
    /// status, even a cached one, is a fault for the request that reads it (its page stays out of the output cache).
    /// </summary>
    public async Task<HubStatusSnapshot> GetAsync(CancellationToken cancel = default)
    {
        var snapshot = await ReadAsync(cancel);
        if (snapshot.State == HubState.Unreachable)
        {
            faults?.Faulted();
        }
        return snapshot;
    }

    private async Task<HubStatusSnapshot> ReadAsync(CancellationToken cancel)
    {
        if (Fresh(last) is { } cached)
        {
            return cached.Snapshot;
        }
        await gate.WaitAsync(cancel);
        try
        {
            if (Fresh(last) is { } again)
            {
                return again.Snapshot;
            }
            var result = await hub.GetStatusAsync(cancel);
            var now = time.GetUtcNow();
            var snapshot = result is { Outcome: HubOutcome.Ok, Value: { } status }
                ? new HubStatusSnapshot(status.Maintenance.On ? HubState.Maintenance : HubState.Online, status, now)
                : new HubStatusSnapshot(HubState.Unreachable, null, now);
            last = new Entry(snapshot, time.GetTimestamp());
            return snapshot;
        }
        finally
        {
            gate.Release();
        }
    }

    /// <inheritdoc />
    public void Dispose() => gate.Dispose();

    private Entry? Fresh(Entry? entry)
    {
        if (entry is null)
        {
            return null;
        }
        var window = entry.Snapshot.State == HubState.Unreachable
            ? options.Value.UnreachableCacheSeconds
            : options.Value.StatusCacheSeconds;
        return time.GetElapsedTime(entry.ReadAt) < TimeSpan.FromSeconds(window) ? entry : null;
    }

    /// <summary>A read and its monotonic timestamp, swapped as one reference (read without the gate).</summary>
    private sealed record Entry(HubStatusSnapshot Snapshot, long ReadAt);
}
