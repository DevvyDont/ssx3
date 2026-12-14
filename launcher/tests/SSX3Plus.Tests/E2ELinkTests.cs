// Round L1d (DESIGN.md 8.3 test 7): the link end to end against the website run locally, the launcher's own classes
// (the link flow, the key holder over the owner-only file, the update source, the updater) with real HTTP; the
// rider's half (sign-in, /link, the account page) by a headless browser (approve.js). launcher/tests/e2e/run.sh starts
// the site, its hub stub and the fake Discord, makes the test releases and sets SSX3PLUS_E2E_*; without them the test
// is skipped. Its numbers go to SSX3PLUS_E2E_OUT (no key, link code or user code).
using System.Diagnostics;
using System.IO.Compression;
using SSX3Plus.Core;

namespace SSX3Plus.Tests;

public sealed class E2ELinkTests
{
    static CancellationToken Ct => TestContext.Current.CancellationToken;
    static string? Env(string name) => Environment.GetEnvironmentVariable("SSX3PLUS_E2E_" + name);

    readonly List<string> _out = [];
    readonly Stopwatch _clock = Stopwatch.StartNew();

    void Note(string line)
    {
        _out.Add($"{_clock.Elapsed.TotalSeconds,7:F1} s  {line}");
        if (Env("OUT") is { } o)
            File.AppendAllText(o, _out[^1] + "\n");
    }

    // The browser's half: approve.js through the shell command run.sh gives (no secret is printed by it).
    static async Task<string> Browser(string what, string arg)
    {
        var psi = new ProcessStartInfo("/bin/sh") { RedirectStandardOutput = true, RedirectStandardError = true };
        psi.ArgumentList.Add("-c");
        psi.ArgumentList.Add(Env("APPROVE") + " \"$0\" \"$1\"");
        psi.ArgumentList.Add(what);
        psi.ArgumentList.Add(arg);
        using var p = Process.Start(psi)!;
        var text = await p.StandardOutput.ReadToEndAsync(Ct) + await p.StandardError.ReadToEndAsync(Ct);
        await p.WaitForExitAsync(Ct);
        Assert.True(p.ExitCode == 0, "approve.js: " + text.Trim());
        return text.Trim();
    }

    static async Task Shell(string command)
    {
        using var p = Process.Start("/bin/sh", ["-c", command])!;
        await p.WaitForExitAsync(Ct);
        Assert.Equal(0, p.ExitCode);
    }

    /// <summary>One link: a code, the browser's answer while the launcher polls, the end.</summary>
    async Task<(LinkView End, LinkFlow Flow, string UserCode)> Link(HttpLinkApi api, KeyHolder keys, LauncherLog log,
                                                                   string answer)
    {
        var flow = new LinkFlow(api, keys, log.Line);
        var shown = new TaskCompletionSource<(Uri Page, string Code)>(
            TaskCreationOptions.RunContinuationsAsynchronously);
        flow.Changed += v => {
            if (v.State == LinkState.Code && flow.Page is { } page)
                shown.TrySetResult((page, v.UserCode));
        };
        var sw = Stopwatch.StartNew();
        var run = flow.RunAsync(Ct);
        var (pageUri, code) = await shown.Task.WaitAsync(TimeSpan.FromSeconds(30), Ct);
        Assert.Equal(new Uri(Env("ORIGIN")!).GetLeftPart(UriPartial.Authority),
                     pageUri.GetLeftPart(UriPartial.Authority));
        Note($"link: a code shown after {sw.ElapsedMilliseconds} ms; the browser {answer}s it");
        var said = await Browser(answer, pageUri.AbsoluteUri);
        var end = await run.WaitAsync(TimeSpan.FromSeconds(90), Ct);
        Note($"link: {end.State} after {sw.Elapsed.TotalSeconds:F1} s and {flow.Polls} polls ({said})");
        return (end, flow, code);
    }

    [Fact]
    public async Task ALauncherWithNoKeyLinks_Downloads_IsUnlinkedOnTheWebsite_GetsA401_LinksAgain()
    {
        if (Env("ORIGIN") is not { } originText) {
            Assert.Skip("the local website isn't running (launcher/tests/e2e/run.sh)");
            return;
        }
        var origin = new Uri(originText);
        var root = Directory.CreateTempSubdirectory("ssx3plus-e2e-").FullName;
        var secrets = new List<string>();
        try {
            // A tester's PC: the first-install zip of r1 unzipped (its one top folder onto the install), no key.
            var install = Path.Combine(root, "SSX3");
            using (var z = ZipFile.OpenRead(Env("FIRST")!)) {
                var top = z.Entries[0].FullName.Split('/')[0] + "/";
                foreach (var e in z.Entries.Where(e => e.Name.Length > 0)) {
                    var to = Path.Combine(install, e.FullName[top.Length..]);
                    Directory.CreateDirectory(Path.GetDirectoryName(to)!);
                    e.ExtractToFile(to);
                }
            }
            var layout = new InstallLayout(install, Path.Combine(root, "roaming"), Path.Combine(root, "local"));
            using var log = LauncherLog.Open(layout.LogsDir, new LogScrub(false), DateTime.Now);
            var keysDir = Env("KEYS")!;
            var trusted = new[] {
                TrustedKey.FromPem(KeyRole.Release, File.ReadAllText(Path.Combine(keysDir, "release.pub.pem"))),
                TrustedKey.FromPem(KeyRole.Backup, File.ReadAllText(Path.Combine(keysDir, "backup.pub.pem"))) };
            var u = new Updater(layout, trusted, "1.0.0", log.Line);
            var start = u.Start(false);
            Assert.Empty(start.Problems);
            var g1 = u.State!.Game;
            Note($"install: first-r1.zip: game {g1}, seq {u.State.Seq}");

            var store = KeyStores.ForThisPlatform(layout.KeyPath);
            var keys = new KeyHolder(store, log.Line);
            Assert.Null(keys.Key);
            using var http = HttpUpdateSource.NewClient("1.0.0");
            var api = new HttpLinkApi(http, origin);
            var src = new HttpUpdateSource(http, origin, "alpha", () => keys.Key, keys.Rejected);

            // 1. No key: the check works (the envelope needs none), the download asks for a link and sends nothing.
            await Shell(Env("SWITCH")! + " r2");                         // (the site serves r2: G1 -> G2)
            var plan = await u.CheckAsync(src, Ct);
            Assert.Equal(PlanKind.Game, plan.Kind);
            var m2 = plan.Manifest!.Manifest;
            var x = await Assert.ThrowsAsync<UpdateException>(() => u.DownloadGameAsync(src, m2, null, Ct));
            Assert.Equal(UpdateError.NeedsLink, x.Code);
            Note($"no key: check -> {plan.Kind} ({m2.Game.Id}, seq {m2.Seq}); the download: {x.Code}");

            // 2. Declined on the website: 403, no key.
            var (declined, _, c0) = await Link(api, keys, log, "decline");
            secrets.Add(c0);
            Assert.Equal(LinkState.Declined, declined.State);
            Assert.Null(keys.Key);

            // 3. Linked: the key stored (the owner-only file here; DPAPI on Windows).
            var (linked, _, c1) = await Link(api, keys, log, "link");
            secrets.Add(c1);
            Assert.Equal(LinkState.Linked, linked.State);
            var key1 = keys.Key!;
            secrets.Add(key1);
            Assert.True(File.Exists(layout.KeyPath));
            Assert.Equal(DownloadKey.PcName(key1), linked.Pc);

            // 4. The update with the key: downloaded, installed, checked.
            var sw = Stopwatch.StartNew();
            var zip = await u.DownloadGameAsync(src, m2, null, Ct);
            long size = new FileInfo(zip.Path).Length;
            var v2 = u.Open(plan.Envelope!, "alpha");
            Assert.Empty(u.InstallGame(v2, zip, null, Ct));
            Assert.Equal(m2.Game.Id, u.State!.Game);
            Note($"update: {m2.Game.Zip.Name} ({size} bytes) downloaded with the key and installed in "
                 + $"{sw.ElapsedMilliseconds} ms: game {u.State.Game}");

            // 5. Unlinked on the website's account page: the next request with the key is 401; the key file goes.
            Note($"website: {await Browser("unlink", linked.Pc)}");
            var again = await u.CheckAsync(src, Ct);
            Assert.Null(keys.Key);
            Assert.True(keys.Ended);
            Assert.False(File.Exists(layout.KeyPath));
            x = await Assert.ThrowsAsync<UpdateException>(() => u.DownloadForRepairAsync(src, null, Ct));
            Assert.Equal(UpdateError.NeedsLink, x.Code);
            Note($"after the website's Unlink: the envelope with the key -> 401, the key file deleted; the check "
                 + $"went on without it ({again.Kind}); a download: {x.Code}");

            // 6. Linked again: a new key, another PC name; the envelope with it is 200.
            var (relinked, _, c2) = await Link(api, keys, log, "link");
            secrets.Add(c2);
            Assert.Equal(LinkState.Linked, relinked.State);
            var key2 = keys.Key!;
            secrets.Add(key2);
            Assert.NotEqual(key1, key2);
            Assert.False(keys.Ended);
            await src.EnvelopeAsync(Ct);
            Assert.Equal(key2, keys.Key);
            Note($"linked again: {relinked.Pc} (was {linked.Pc}); the envelope with the new key: 200");

            // 7. A switch mid-download: the old release's zip is 404 no_zip; the envelope again names the new one.
            await Shell(Env("SWITCH")! + " r4");
            x = await Assert.ThrowsAsync<UpdateException>(() => src.OpenZipAsync(m2.Game.Zip.Name, 0, Ct));
            Assert.Equal(UpdateError.NoZip, x.Code);
            var p4 = await u.CheckAsync(src, Ct);
            Assert.Equal(4, p4.Manifest!.Manifest.Seq);
            Note($"switched to r4: {m2.Game.Zip.Name} -> {x.Code}; the envelope again: seq 4 ({p4.Kind})");

            // 8. The daily cap: 429 daily_cap with Retry-After (the site runs with a small cap).
            var z4 = p4.Manifest.Manifest.Game.Zip.Name;
            int served = 0;
            for (;;) {
                try {
                    var (body, _) = await src.OpenZipAsync(z4, 0, Ct);
                    await body.DisposeAsync();
                    served++;
                    Assert.True(served < 100);
                } catch (UpdateException e) {
                    x = e;
                    break;
                }
            }
            Assert.Equal(UpdateError.DailyCap, x.Code);
            Assert.True(x.RetryAfter > TimeSpan.Zero && x.RetryAfter <= TimeSpan.FromDays(1));
            Assert.Equal(4, served);                                   // (run.sh: Site__UpdateDailyCap=4, per key)
            Note($"daily cap: {served} downloads served today with the new key (the cap is per key), then "
                 + $"{x.Code} with Retry-After {x.RetryAfter!.Value.TotalSeconds:0} s");

            // 9. Unlink in the launcher: DELETE /get/link 204, the file deleted; the old key is 401 afterwards.
            var (answer, pc) = await keys.UnlinkAsync(api, Ct);
            Assert.Equal(UnlinkAnswer.Unlinked, answer);
            Assert.False(File.Exists(layout.KeyPath));
            int rejected = 0;
            var old = new HttpUpdateSource(http, origin, "alpha", () => key2, () => rejected++);
            x = await Assert.ThrowsAsync<UpdateException>(() => old.OpenZipAsync(z4, 0, Ct));
            Assert.Equal((UpdateError.LinkEnded, 1), (x.Code, rejected));
            Assert.Equal(UnlinkAnswer.EndedAlready, await api.UnlinkAsync(key2, Ct));
            var madeUp = KeyStores.Throwaway();                           // a key the website never made
            var other = new HttpUpdateSource(http, origin, "alpha", () => madeUp, () => rejected++);
            var y = await Assert.ThrowsAsync<UpdateException>(() => other.OpenZipAsync(z4, 0, Ct));
            Assert.Equal((UpdateError.LinkEnded, 2), (y.Code, rejected));
            Note($"launcher Unlink: {pc}: {answer}; its key afterwards: {x.Code}; a second DELETE: 401; a made-up "
                 + $"key: {y.Code}");

            // The launcher's log: no key, link code or user code
            log.Dispose();
            var text = File.ReadAllText(log.Path!);
            foreach (var s in secrets)
                Assert.DoesNotContain(s, text, StringComparison.Ordinal);
            Assert.DoesNotMatch(@"(dk|lc)_[A-Za-z0-9_\-]{8}", text);
            Note($"privacy: the launcher's log ({text.Split('\n').Length} lines) names no key, link code or user code");
        } finally {
            Directory.Delete(root, true);
        }
    }
}
