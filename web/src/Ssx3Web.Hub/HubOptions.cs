namespace Ssx3Web.Hub;

/// <summary>
/// Round WB1 (WEB.md 3.5 H2, 3.8): where the hub's internal API is and how the site reads it. Bound from the
/// <c>Hub</c> configuration section (web.env on the box: <c>Hub__SocketPath</c>, <c>Hub__SecretSource</c>).
/// </summary>
public sealed class HubOptions
{
    /// <summary>The configuration section's name.</summary>
    public const string Section = "Hub";

    /// <summary>The internal API's Unix socket. Empty: no hub (the site shows "Unreachable").</summary>
    public string SocketPath { get; set; } = "";

    /// <summary>
    /// Where the bearer secret comes from (<see cref="HubSecrets.Load"/>): <c>stdin</c> on the box (the unit hands
    /// /etc/ssx3/discord.env to the container's standard input), <c>file:PATH</c> for tests and local runs, or
    /// empty for none. Never an environment variable (WEB.md 7, "Secrets").
    /// </summary>
    public string SecretSource { get; set; } = "";

    /// <summary>One call's time limit, connecting included.</summary>
    public double TimeoutSeconds { get; set; } = 5;

    /// <summary>How long a status read is reused (WEB.md 4: /status's 15 s).</summary>
    public double StatusCacheSeconds { get; set; } = 15;

    /// <summary>How long an unreachable hub is believed before the site asks again.</summary>
    public double UnreachableCacheSeconds { get; set; } = 5;
}
