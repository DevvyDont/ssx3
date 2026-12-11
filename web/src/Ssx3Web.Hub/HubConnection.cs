using System.Net;
using System.Net.Sockets;

namespace Ssx3Web.Hub;

/// <summary>
/// Round WB1 (WEB.md 3.5 H2; HUB.md 40.1): HTTP over the hub's Unix socket. The hub answers one request per
/// connection (HTTP/1.0, Connection: close), so every call connects afresh; the Host header is ignored there.
/// </summary>
public static class HubConnection
{
    /// <summary>Every call's base address; the socket, not this name, says where the hub is.</summary>
    public static readonly Uri BaseAddress = new("http://hub/");

    /// <summary>A handler whose connections all go to <paramref name="socketPath"/>.</summary>
    public static SocketsHttpHandler CreateHandler(string socketPath, TimeSpan connectTimeout) => new()
    {
        ConnectCallback = async (_, cancel) =>
        {
            var socket = new Socket(AddressFamily.Unix, SocketType.Stream, ProtocolType.Unspecified);
            try
            {
                await socket.ConnectAsync(new UnixDomainSocketEndPoint(socketPath), cancel);
                return new NetworkStream(socket, ownsSocket: true);
            }
            catch
            {
                socket.Dispose();
                throw;
            }
        },
        ConnectTimeout = connectTimeout,
        PooledConnectionLifetime = TimeSpan.FromMinutes(1),
        AutomaticDecompression = DecompressionMethods.None,
        AllowAutoRedirect = false,
        UseCookies = false,
        UseProxy = false,
    };
}
