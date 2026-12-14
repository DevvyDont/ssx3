// Round L1d: the rider's half of the launcher's link tests (launcher/tests/e2e/run.sh): a headless Chromium driven by
// Playwright (the website's E2E tests' driver and browser, from DEPS and the NuGet cache) signs in to the local site
// through the fake Discord, then on /link presses Link or Decline, or on the account page unlinks a PC by its name.
//   node approve.js SITE DISCORD_ID link URL | decline URL | unlink "PC 1a2b3c4d" | pcs (the linked PCs' names)
// Prints one line: the outcome (never the code or a key).
const pw = require(process.env.PLAYWRIGHT_PACKAGE);

(async () => {
    const [site, discordId, what, arg] = process.argv.slice(2);
    const browser = await pw.chromium.launch({ headless: true });
    try {
        const context = await browser.newContext({ viewport: { width: 1440, height: 900 } });
        await context.addCookies([{ name: "e2e_discord_user", value: discordId, domain: "127.0.0.1",
                                    path: "/oauth2" }]);
        const page = await context.newPage();
        await page.goto(site + "/signin");
        await page.getByRole("link", { name: "Sign in with Discord" }).click();
        await page.waitForURL(u => new URL(u).pathname === "/account", { waitUntil: "commit" });
        await page.locator("footer.site-footer").waitFor();
        if (what === "link" || what === "decline") {
            if (new URL(arg).origin !== new URL(site).origin)
                throw new Error("the launcher's page is on another origin");
            await page.goto(arg);
            await page.locator("[data-test=confirm]").waitFor();
            if (what === "link") {
                await page.locator("[data-test=link-button]").click();
                await page.locator("[data-test=linked]").waitFor();
            } else {
                await page.getByRole("button", { name: "Decline" }).click();
                await page.locator("[data-test=declined]").waitFor();
            }
            console.log(`approve: ${what}: done`);
        } else if (what === "unlink") {
            await page.goto(site + "/account");
            const panel = page.locator("[data-test=linked-pcs]");
            await panel.waitFor();
            await page.getByRole("button", { name: "Unlink " + arg, exact: false }).click();
            await page.locator(".site-notice--good").waitFor();
            console.log(`approve: unlink ${arg}: done`);
        } else if (what === "pcs") {
            await page.goto(site + "/account");
            await page.locator("[data-test=linked-pcs]").waitFor();
            const names = await page.locator("button[aria-label^='Unlink PC ']")
                .evaluateAll(bs => bs.map(b => b.getAttribute("aria-label").replace(/^Unlink /, "").split(",")[0]));
            console.log("approve: linked: " + (names.join(", ") || "none"));
        } else {
            throw new Error("unknown command " + what);
        }
    } finally {
        await browser.close();
    }
})().catch(e => {
    const first = String(e.message || e).split("\n")[0];
    console.log("approve: FAIL " + first.replace(/code=[A-Za-z-]+/g, "code=<the code>"));
    process.exit(1);
});
