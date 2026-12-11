namespace Ssx3Web.Hub;

/// <summary>
/// Round WB7c: told when the hub gave no usable answer (unreachable, out of time, a server error, a reply the site
/// can't read), so the site can keep a page that shows it out of the output cache. A 4xx is an answer, not a fault
/// (a 429 aside). Called on the request's own flow; it must not throw.
/// </summary>
public interface IHubFaultSink
{
    /// <summary>The current request read or wrote something the hub didn't answer.</summary>
    void Faulted();
}
