using Bunit;
using Microsoft.AspNetCore.Components;

namespace Ssx3Web.Components.Tests;

/// <summary>
/// Round WB0: bUnit for the Hub components, rendered as static SSR renders them (no circuit, so no JS calls).
/// </summary>
public abstract class HubTestContext : BunitContext
{
    /// <summary>A static renderer and loose JS interop.</summary>
    protected HubTestContext()
    {
        SetRendererInfo(new RendererInfo("Static", isInteractive: false));
        JSInterop.Mode = JSRuntimeMode.Loose;
    }
}
