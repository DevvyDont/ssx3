namespace Ssx3Web.Hub;

/// <summary>Round WB1: how an internal-API call ended.</summary>
public enum HubOutcome
{
    /// <summary>200: the reply is in <see cref="HubResult{T}.Value"/>.</summary>
    Ok,

    /// <summary>304: the caller's ETag is still current.</summary>
    NotModified,

    /// <summary>The hub answered with an error (HUB.md 40.6), or with a reply the site can't read.</summary>
    Error,

    /// <summary>No answer: no socket, no secret, refused, or out of time. The site says "Unreachable".</summary>
    Unreachable,
}

/// <summary>Round WB1: one internal-API call's result.</summary>
/// <param name="Outcome">How it ended.</param>
/// <param name="Value">The reply, for <see cref="HubOutcome.Ok"/>.</param>
/// <param name="ETag">The reply's ETag, where the call has one.</param>
/// <param name="Status">The HTTP status (0 when unreachable).</param>
/// <param name="Error">The hub's error word, or the site's own (<c>unreachable</c>, <c>bad_reply</c>, ...).</param>
/// <param name="Message">The hub's message, or why the hub could not be reached.</param>
public sealed record HubResult<T>(HubOutcome Outcome, T? Value, string? ETag, int Status, string? Error,
    string? Message)
{
    /// <summary>A 200 reply.</summary>
    public static HubResult<T> Ok(T value, string? etag) => new(HubOutcome.Ok, value, etag, 200, null, null);

    /// <summary>A 304 reply.</summary>
    public static HubResult<T> NotModified(string etag) => new(HubOutcome.NotModified, default, etag, 304, null, null);

    /// <summary>An error reply.</summary>
    public static HubResult<T> Fail(int status, string error, string message) =>
        new(HubOutcome.Error, default, null, status, error, message);

    /// <summary>No reply.</summary>
    public static HubResult<T> Unreachable(string why) =>
        new(HubOutcome.Unreachable, default, null, 0, "unreachable", why);
}
