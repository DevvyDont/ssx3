// Round WB0 (WEB.md 6.5): native <dialog> for HubDialog and HubSheet. showModal() gives the focus trap, Esc and the
// inert page; the browser returns focus on close. The component hears about every close (Esc included) through
// OnClosed, so its Open parameter stays true to the screen.
export function attach(dialog, component) {
    dialog.addEventListener("close", () => component.invokeMethodAsync("OnClosed"));
}

export function show(dialog) {
    if (!dialog.open) {
        dialog.showModal();
    }
}

export function hide(dialog) {
    if (dialog.open) {
        dialog.close();
    }
}

// Round WB3b: the admin invites page's Copy button. @return whether the clipboard took it (it needs a secure page
// and the page's focus).
export async function copy(text) {
    try {
        await navigator.clipboard.writeText(text);
        return true;
    } catch {
        return false;
    }
}
