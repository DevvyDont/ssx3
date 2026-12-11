using System.Net;
using Bunit;
using Microsoft.AspNetCore.Components;
using Microsoft.Extensions.DependencyInjection;
using Microsoft.Extensions.Logging.Abstractions;
using Microsoft.Extensions.Options;
using Ssx3Web.Hub;

namespace Ssx3Web.Components.Tests;

/// <summary>
/// Round WB0: bUnit for the Hub components, rendered as static SSR renders them (no circuit, so no JS calls).
/// Round WB1: the pages' hub, unreachable until a test says otherwise (<see cref="UseHub"/>); it can hold its
/// answer back (<see cref="HoldHub"/>), as the real socket does, so a page renders once before the status arrives.
/// </summary>
public abstract class HubTestContext : BunitContext
{
    private string? statusJson;
    private TaskCompletionSource? hold;

    /// <summary>A static renderer and loose JS interop.</summary>
    protected HubTestContext()
    {
        // Services first: the next two lines read from the container, which closes it to new services.
        var http = new HttpClient(new PageHubHandler(this)) { BaseAddress = HubConnection.BaseAddress };
        var client = new HubClient(http, HubSecrets.Parse("SSX3_INTERNAL_SECRET=" + FakeHub.Secret),
            NullLogger<HubClient>.Instance);
        Services.AddSingleton(new HubStatusService(client, Options.Create(new HubOptions()), new FakeHub.StepTime()));
        SetRendererInfo(new RendererInfo("Static", isInteractive: false));
        JSInterop.Mode = JSRuntimeMode.Loose;
    }

    /// <summary>The hub answers every status read with <paramref name="json"/>. Call before rendering.</summary>
    protected void UseHub(string json) => statusJson = json;

    /// <summary>The hub holds its answers until <see cref="ReleaseHub"/>.</summary>
    protected void HoldHub() => hold = new TaskCompletionSource(TaskCreationOptions.RunContinuationsAsynchronously);

    /// <summary>The held answers go out.</summary>
    protected void ReleaseHub() => hold?.TrySetResult();

    private sealed class PageHubHandler(HubTestContext test) : HttpMessageHandler
    {
        protected override async Task<HttpResponseMessage> SendAsync(HttpRequestMessage request,
            CancellationToken cancel)
        {
            if (test.hold is { } wait)
            {
                await wait.Task.WaitAsync(cancel);
            }
            return test.statusJson is { } json
                ? FakeHub.Json(HttpStatusCode.OK, json)
                : throw new HttpRequestException("no hub in this test");
        }
    }
}
