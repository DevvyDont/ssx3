using Microsoft.Extensions.Configuration;
using Microsoft.Extensions.DependencyInjection;
using Microsoft.Extensions.Logging;
using Microsoft.Extensions.Options;

namespace Ssx3Web.Hub;

/// <summary>Round WB1: the hub client's services.</summary>
public static class HubServiceCollectionExtensions
{
    /// <summary>
    /// Registers <see cref="HubClient"/> and <see cref="HubStatusService"/> from the <c>Hub</c> section, with the
    /// secrets read once at start (<paramref name="secrets"/>).
    /// </summary>
    public static IServiceCollection AddSsx3Hub(this IServiceCollection services, IConfiguration configuration,
        HubSecrets secrets)
    {
        services.Configure<HubOptions>(configuration.GetSection(HubOptions.Section));
        services.AddSingleton(secrets);
        services.AddSingleton(TimeProvider.System);
        services.AddSingleton(provider =>
        {
            var options = provider.GetRequiredService<IOptions<HubOptions>>().Value;
            var log = provider.GetRequiredService<ILogger<HubClient>>();
            var faults = provider.GetService<IHubFaultSink>();     // round WB7c: the site's, when it registers one
            if (string.IsNullOrWhiteSpace(options.SocketPath))
            {
                return new HubClient(null, secrets, log, faults);
            }
            var timeout = TimeSpan.FromSeconds(options.TimeoutSeconds);
            var http = new HttpClient(HubConnection.CreateHandler(options.SocketPath, timeout))
            {
                BaseAddress = HubConnection.BaseAddress,
                Timeout = timeout,
                MaxResponseContentBufferSize = HubClient.MaxReplyBytes,
            };
            return new HubClient(http, secrets, log, faults);
        });
        services.AddSingleton<HubStatusService>();
        return services;
    }
}
