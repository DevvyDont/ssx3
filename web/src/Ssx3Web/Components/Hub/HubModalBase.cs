using Microsoft.AspNetCore.Components;
using Microsoft.JSInterop;

namespace Ssx3Web.Components.Hub;

/// <summary>
/// Round WB0 (WEB.md 6.5): what <see cref="HubDialog"/> and <see cref="HubSheet"/> share: a native
/// <c>&lt;dialog&gt;</c> opened with <c>showModal()</c> (wwwroot/js/hub.js) when the component runs interactively
/// (the admin panel). <see cref="Preview"/> renders the box in place instead, for static pages and the gallery.
/// </summary>
public abstract class HubModalBase : ComponentBase, IAsyncDisposable
{
    private IJSObjectReference? module;
    private DotNetObjectReference<HubModalBase>? self;
    private bool shown;

    [Inject]
    private IJSRuntime JS { get; set; } = default!;

    /// <summary>Whether the dialog is open; bind it with <c>@bind-Open</c>.</summary>
    [Parameter]
    public bool Open { get; set; }

    /// <summary>Raised when the dialog closes itself (Esc, or a close button).</summary>
    [Parameter]
    public EventCallback<bool> OpenChanged { get; set; }

    /// <summary>Render the box in place, not as a modal (static pages, the gallery).</summary>
    [Parameter]
    public bool Preview { get; set; }

    /// <summary>The title, which also names the dialog.</summary>
    [Parameter, EditorRequired]
    public string Title { get; set; } = "";

    /// <summary>The body.</summary>
    [Parameter]
    public RenderFragment? ChildContent { get; set; }

    /// <summary>The <c>&lt;dialog&gt;</c> element.</summary>
    protected ElementReference Element { get; set; }

    /// <summary>The id the title carries, for aria-labelledby.</summary>
    protected string TitleId { get; } = HubCss.NewId("dlg");

    /// <summary>Closes the dialog (a close button's handler).</summary>
    protected async Task CloseAsync()
    {
        Open = false;
        await OpenChanged.InvokeAsync(false);
    }

    /// <summary>Called by hub.js when the dialog closed in the browser (Esc included).</summary>
    [JSInvokable]
    public async Task OnClosed()
    {
        if (!shown)
        {
            return;
        }
        shown = false;
        if (Open)
        {
            await CloseAsync();
        }
    }

    /// <inheritdoc />
    protected override async Task OnAfterRenderAsync(bool firstRender)
    {
        if (Preview || !RendererInfo.IsInteractive)
        {
            return;
        }
        try
        {
            if (module is null)
            {
                module = await JS.InvokeAsync<IJSObjectReference>("import", "./" + Assets["js/hub.js"]);
                self = DotNetObjectReference.Create(this);
                await module.InvokeVoidAsync("attach", Element, self);
            }
            if (Open != shown)
            {
                shown = Open;
                await module.InvokeVoidAsync(Open ? "show" : "hide", Element);
            }
        }
        catch (JSDisconnectedException)
        {
            // The circuit closed while rendering: nothing is on screen to open or close.
        }
        catch (TaskCanceledException)
        {
            // The same, seen as a cancelled call.
        }
    }

    /// <inheritdoc />
    public async ValueTask DisposeAsync()
    {
        if (module is not null)
        {
            try
            {
                await module.DisposeAsync();
            }
            catch (JSDisconnectedException)
            {
                // The circuit is gone; the browser dropped the module with it.
            }
        }
        self?.Dispose();
        GC.SuppressFinalize(this);
    }
}
