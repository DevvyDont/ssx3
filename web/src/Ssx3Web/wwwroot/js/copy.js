// Round RP4 (WEB.md 6.16): the replay codes' Copy buttons (Components/Site/ReplayCode.razor). One click handler on
// the document, so a static page needs no circuit and a page that came by Blazor's enhanced navigation needs no new
// binding. The clipboard takes the code from the button's data-copy; where it refuses (a page that isn't secure, or
// no permission), the code is selected for the browser's own copy. The button says "Copied" (or "Selected") for two
// seconds, and the chip's hidden live line (aria-live) says it too, for screen readers.
const timers = new WeakMap();

function show(button, chip, words) {
    const label = button.querySelector("[data-copy-label]");
    const status = chip ? chip.querySelector("[data-copy-status]") : null;
    if (label) {
        label.textContent = words;
    }
    if (status) {
        status.textContent = words;
    }
    button.setAttribute("data-copied", "");
    clearTimeout(timers.get(button));
    timers.set(button, setTimeout(() => {
        if (label) {
            label.textContent = "Copy";
        }
        if (status) {
            status.textContent = "";
        }
        button.removeAttribute("data-copied");
    }, 2000));
}

function select(chip) {
    const code = chip ? chip.querySelector("[data-copy-code]") : null;
    const selection = window.getSelection();
    if (!code || !selection) {
        return false;
    }
    const range = document.createRange();
    range.selectNodeContents(code);
    selection.removeAllRanges();
    selection.addRange(range);
    return true;
}

document.addEventListener("click", async (event) => {
    const button = event.target instanceof Element ? event.target.closest("button[data-copy]") : null;
    if (!button) {
        return;
    }
    const chip = button.closest(".replay");
    try {
        await navigator.clipboard.writeText(button.getAttribute("data-copy"));
        show(button, chip, "Copied");
    } catch {
        if (select(chip)) {
            show(button, chip, "Selected");
        }
    }
});
