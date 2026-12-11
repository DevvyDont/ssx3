using System.Globalization;
using System.Net;
using System.Net.Sockets;

namespace Ssx3Web;

/// <summary>Round WB7c (ASVS V11.1.4): the per-caller limit on pages and endpoints (Program.cs).</summary>
internal static class SiteLimits
{
    /// <summary>The rate limiter policy's name.</summary>
    internal const string Pages = "pages";

    /// <summary>
    /// The caller a limit counts against: an IPv4 address, or an IPv6 address's /64 (one subscriber's usual share,
    /// so a caller can't step through its own addresses to dodge a limit). In memory only, never written down.
    /// </summary>
    internal static string Caller(HttpContext context)
    {
        if (context.Connection.RemoteIpAddress is not { } address)
        {
            return "-";
        }
        if (address.IsIPv4MappedToIPv6)
        {
            address = address.MapToIPv4();
        }
        if (address.AddressFamily != AddressFamily.InterNetworkV6)
        {
            return address.ToString();
        }
        var bytes = address.GetAddressBytes();
        Array.Clear(bytes, 8, 8);
        return new IPAddress(bytes) + "/64";
    }

    /// <summary>A positive whole number from the settings, or <paramref name="fallback"/> (missing, empty or not a
    /// number: never a failed start).</summary>
    internal static int Read(IConfiguration configuration, string key, int fallback) =>
        int.TryParse(configuration[key], NumberStyles.None, CultureInfo.InvariantCulture, out var value) && value > 0
            ? value
            : fallback;
}
