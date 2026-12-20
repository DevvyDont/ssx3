// Round L1c2 (DESIGN.md 2.2-2.6, 8.3 tests 4-6): the update state machine on Linux: the first start's seeding, a
// game update installed and switched, a kill at each step and the next start, the seq and channel rules on L1c1's
// shared vectors, a half-written download resumed, a wrong hash, the disk-full stand-in, leftovers cleaned at the next
// start, Verify files and Repair, Install from a file, the zip refusals at unpack, the self-update's journal (each
// step killed and recovered, the handover's failures), a rollback re-issue (a lower version, a newer seq) and an older
// seq refused.
using System.IO.Compression;
using System.Text;
using SSX3Plus.Core;

namespace SSX3Plus.Tests;

[Collection("update")]                              // AtomicFile's retry settings are static: one at a time
public sealed class UpdateTests
{
    static CancellationToken Ct => TestContext.Current.CancellationToken;

    static readonly string[] GameSteps = ["downloaded", "unpacked", "renamed", "switch-manifest", "switched"];

    static async Task<List<FileProblem>> UpdateGame(Updater u, IUpdateSource src)
    {
        var plan = await u.CheckAsync(src, Ct);
        Assert.Equal(PlanKind.Game, plan.Kind);
        var v = u.Open(plan.Envelope!, u.State!.Channel);
        var zip = await u.DownloadGameAsync(src, v.M, null, Ct);
        return u.InstallGame(v, zip, null, Ct);
    }

    [Fact]
    public void TheFirstStartSeedsStateFromTheEnvelope()
    {
        using var f = new UpdateFixture();
        var r1 = f.Release(1, "0.8.0-alpha+11111111", "1.0.0");
        f.Unzipped(r1);
        var u = f.Updater();
        var rep = u.Start(false);
        Assert.True(rep.FullChecked);
        Assert.Empty(rep.Problems);
        Assert.Equal(new InstallState("alpha", 1, r1.GameId, "1.0.0"), InstallState.Read(f.L.StatePath));
        Assert.True(u.Seeded);                              // round L1f: the welcome notice's first start
        var u2 = f.Updater();
        u2.Start(false);
        Assert.False(u2.Seeded);                            // the next start: seeded already
        // a game folder that doesn't match the envelope seeds nothing
        using var g = new UpdateFixture();
        g.Unzipped(g.Release(1, r1.GameId, "1.0.0"));
        File.WriteAllBytes(Path.Combine(g.L.GameDir(r1.GameId), "ssx3.exe"), "MZ other"u8.ToArray());
        var rep2 = g.Updater().Start(false);
        Assert.Null(InstallState.Read(g.L.StatePath));
        Assert.True(rep2.Problem?.Contains("Install from a file") == true, rep2.Problem ?? "(null) " + string.Join("; ", rep2.Notes));
    }

    [Fact]
    public async Task AGameUpdateInstallsSwitchesAndChecks()
    {
        using var f = new UpdateFixture();
        var r1 = f.Release(1, "0.8.0-alpha+11111111", "1.0.0");
        var r2 = f.Release(2, "0.8.1-alpha+22222222", "1.0.0");
        var u = f.Installed(r1);
        var bad = await UpdateGame(u, FakeSource.Of(r2));
        Assert.Empty(bad);
        Assert.Equal(new InstallState("alpha", 2, r2.GameId, "1.0.0"), InstallState.Read(f.L.StatePath));
        Assert.Equal(r2.Envelope, File.ReadAllBytes(f.L.ManifestPath));
        Assert.False(Directory.Exists(f.L.GameDir(r1.GameId)));
        Assert.False(File.Exists(f.L.CheckMarkPath));
        Assert.Empty(Directory.GetFiles(f.L.DownloadsDir));
        // the same envelope again: up to date
        var again = f.Updater();
        again.Start(false);
        Assert.Equal(PlanKind.UpToDate, (await again.CheckAsync(FakeSource.Of(r2), Ct)).Kind);
    }

    [Fact]
    public async Task AKillAtEachStepLeavesAWholeVersionAndTheNextStartRecovers()
    {
        foreach (var step in GameSteps) {
            using var f = new UpdateFixture();
            var r1 = f.Release(1, "0.8.0-alpha+11111111", "1.0.0");
            var r2 = f.Release(2, "0.8.1-alpha+22222222", "1.0.0");
            f.Installed(r1);
            var u = f.Updater(killAt: step);
            u.Start(false);
            await Assert.ThrowsAsync<Killed>(() => UpdateGame(u, FakeSource.Of(r2)));
            // the next start: one whole version, the leftovers gone
            var next = f.Updater();
            var rep = next.Start(uncleanExit: true);
            bool rolled = step is "switch-manifest" or "switched";
            var want = rolled ? r2 : r1;
            Assert.True(rep.Problems.Count == 0, $"{step}: {string.Join(", ", rep.Problems)}");
            Assert.Equal(want.GameId, next.State!.Game);
            Assert.Equal(want.GameId, next.GameTruth!.M.Game.Id);
            Assert.Equal([want.GameId], Directory.GetDirectories(f.L.GamesDir).Select(Path.GetFileName));
            Assert.DoesNotContain(Directory.GetFiles(f.L.DownloadsDir), p => !p.EndsWith(".part"));
            // and the update completes (or was done)
            if (!rolled)
                Assert.Empty(await UpdateGame(next, FakeSource.Of(r2)));
            Assert.Equal(r2.GameId, InstallState.Read(f.L.StatePath)!.Game);
        }
    }

    [Fact]
    public async Task AHalfWrittenDownloadResumesAndAWrongHashIsRefused()
    {
        using var f = new UpdateFixture();
        var r1 = f.Release(1, "0.8.0-alpha+11111111", "1.0.0");
        var r2 = f.Release(2, "0.8.1-alpha+22222222", "1.0.0");
        var u = f.Installed(r1);
        Downloader.Stall = TimeSpan.FromSeconds(5);
        // a cut twice: the .part resumed with a range each time
        var src = FakeSource.Of(r2);
        src.CutAfter = r2.GameZip.Length / 4;
        src.Cuts = 2;
        Assert.Empty(await UpdateGame(u, src));
        Assert.Equal(3, src.Requests.Count);
        Assert.Equal(0, src.Requests[0]);
        Assert.True(src.Requests[1] > 0 && src.Requests[2] > src.Requests[1]);
        Assert.Contains(f.Log, l => l.Contains("resumed at"));

        // a source that ignores the range: the .part starts again
        var r3 = f.Release(3, "0.8.2-alpha+33333333", "1.0.0");
        File.WriteAllBytes(Path.Combine(f.L.DownloadsDir, r3.GameZipName + ".part"), r3.GameZip[..(r3.GameZip.Length / 2)]);
        var ig = FakeSource.Of(r3);
        ig.IgnoreRange = true;
        Assert.Empty(await UpdateGame(u, ig));
        Assert.Contains(f.Log, l => l.Contains("starting again"));

        // a zip of another hash (same size): refused, deleted, nothing installed
        var r4 = f.Release(4, "0.8.3-alpha+44444444", "1.0.0");
        var bad = (byte[])r4.GameZip.Clone();
        bad[100] ^= 0xFF;
        var x = await Assert.ThrowsAsync<UpdateException>(() => UpdateGame(u, new FakeSource(r4.Envelope, new() {
            [r4.GameZipName] = bad })));
        Assert.Equal(UpdateError.Hash, x.Code);
        Assert.Empty(Directory.GetFiles(f.L.DownloadsDir));
        Assert.Equal(r3.GameId, InstallState.Read(f.L.StatePath)!.Game);
    }

    [Fact]
    public async Task AFullDiskStopsTheUpdateAndLeavesTheVersion()
    {
        using var f = new UpdateFixture();
        var r1 = f.Release(1, "0.8.0-alpha+11111111", "1.0.0");
        var r2 = f.Release(2, "0.8.1-alpha+22222222", "1.0.0");
        var u = f.Installed(r1);
        // the free-space check before the download
        u.FreeBytes = _ => 1 << 20;
        Assert.Equal(UpdateError.DiskFull,
                     (await Assert.ThrowsAsync<UpdateException>(() => UpdateGame(u, FakeSource.Of(r2)))).Code);
        // the disk filling up while unpacking (ERROR_DISK_FULL from a write)
        u.FreeBytes = Updater.DefaultFreeBytes;
        UpdateFiles.WrapWrite = s => s.CanSeek && s is FileStream fs && fs.Name.Contains(".tmp") ? new FullDisk(s, 30000) : s;
        Assert.Equal(UpdateError.DiskFull,
                     (await Assert.ThrowsAsync<UpdateException>(() => UpdateGame(u, FakeSource.Of(r2)))).Code);
        UpdateFiles.WrapWrite = null;
        Assert.Equal(r1.GameId, InstallState.Read(f.L.StatePath)!.Game);
        Assert.Empty(f.Updater().Start(false).Problems);
        Assert.False(Directory.Exists(f.L.GameDir(r2.GameId) + ".tmp"));
    }

    [Fact]
    public void LeftoversAreCleanedAtTheNextStart()
    {
        using var f = new UpdateFixture();
        var r1 = f.Release(1, "0.8.0-alpha+11111111", "1.0.0");
        f.Installed(r1);
        foreach (var d in new[] { f.L.GameDir("0.8.1-alpha+22222222") + ".tmp", f.L.GameDir("0.7.9-alpha+99999999"),
                                  f.L.NextDir, f.L.OldDir(3), f.L.FailedDir(2), Path.Combine(f.L.DownloadsDir, "repair-x") })
            UpdateFixture.Write(Path.Combine(d, "a.bin"), [1, 2, 3]);
        foreach (var p in new[] { Path.Combine(f.L.DownloadsDir, "old.zip"), Path.Combine(f.L.DownloadsDir, "next.zip.part"),
                                  f.L.StatePath + ".tmp", f.L.UpdateEnvelopePath })
            UpdateFixture.Write(p, [1]);
        var rep = f.Updater().Start(false);
        Assert.Equal([r1.GameId], Directory.GetDirectories(f.L.GamesDir).Select(Path.GetFileName));
        Assert.False(Directory.Exists(f.L.NextDir) || Directory.Exists(f.L.OldDir(3)) || Directory.Exists(f.L.FailedDir(2)));
        Assert.Equal(["next.zip.part"], Directory.GetFileSystemEntries(f.L.DownloadsDir).Select(Path.GetFileName));
        Assert.False(File.Exists(f.L.StatePath + ".tmp") || File.Exists(f.L.UpdateEnvelopePath));
        Assert.True(rep.Notes.Count >= 8, string.Join("; ", rep.Notes));
        // a lost state.txt is rebuilt from manifest.txt and the matching game folder
        File.Delete(f.L.StatePath);
        f.Updater().Start(false);
        Assert.Equal(r1.GameId, InstallState.Read(f.L.StatePath)!.Game);
    }

    [Fact]
    public void TheSeqAndChannelRulesOnTheSharedVectors()
    {
        var dir = Path.Combine(AppContext.BaseDirectory, "release_vectors");
        byte[] Vec(string n) => File.ReadAllBytes(Path.Combine(dir, n));
        var keys = new[] {
            TrustedKey.FromPem(KeyRole.Release, File.ReadAllText(Path.Combine(dir, "test_key_a.pub.pem"))),
            TrustedKey.FromPem(KeyRole.Backup, File.ReadAllText(Path.Combine(dir, "test_key_b.pub.pem"))) };
        int n = 0;
        foreach (var c in File.ReadAllLines(Path.Combine(dir, "seq_cases.txt")).Where(l => l.Length > 0 && l[0] != '#')
                              .Select(l => l.Split('\t'))) {
            using var f = new UpdateFixture();
            if (c[0] != "-") {
                File.WriteAllBytes(f.L.ManifestPath, Vec(c[0]));
                var floor = ReleaseManifest.Parse(Envelope.Parse(Vec(c[0])).Manifest);
                new InstallState("alpha", floor.Seq, floor.Game.Id, floor.Launcher.Version).Write(f.L.StatePath);
            }
            var u = new Updater(f.L, keys, "9.9.9", f.Log.Add);
            u.Start(false);
            string got;
            try {
                var plan = u.Consider(Vec(c[1]), c[1]);
                got = plan.Kind == PlanKind.UpToDate || c[0] == c[1] ? "same" : "newer";
            } catch (UpdateException x) when (x.Code == UpdateError.Refused) {
                got = "refused:" + ((ManifestRefusedException)x.InnerException!).Code.ToString().ToLowerInvariant();
            }
            Assert.True(got == c[2], $"{c[0]} -> {c[1]}: {got}, not {c[2]}");
            n++;
        }
        Assert.Equal(6, n);
        // another channel: refused (the install's channel is the floor's)
        using var g = new UpdateFixture();
        File.WriteAllBytes(g.L.ManifestPath, Vec("seq7.txt"));
        new InstallState("alpha", 7, "0.8.0-alpha+3f2a91c0", "1.0.0").Write(g.L.StatePath);
        var ug = new Updater(g.L, keys, "1.0.0", g.Log.Add);
        ug.Start(false);
        var y = Assert.Throws<UpdateException>(() => ug.Consider(Vec("bad_channel.txt"), "x"));
        Assert.Equal(RefusalCode.Channel, ((ManifestRefusedException)y.InnerException!).Code);
    }

    [Fact]
    public async Task ARollbackReissueIsTakenAndAnOlderSeqRefused()
    {
        using var f = new UpdateFixture();
        var r1 = f.Release(1, "0.8.0-alpha+11111111", "1.0.0");
        var r2 = f.Release(2, "0.8.1-alpha+22222222", "1.0.0");
        var u = f.Installed(r1);
        Assert.Empty(await UpdateGame(u, FakeSource.Of(r2)));
        // the old seq again: refused, nothing changes
        var x = await Assert.ThrowsAsync<UpdateException>(() => u.CheckAsync(FakeSource.Of(r1), Ct));
        Assert.Equal(RefusalCode.Seq, ((ManifestRefusedException)x.InnerException!).Code);
        // the re-issue: r1's parts under seq 3: a lower game version, taken
        var r3 = f.Release(3, r1.GameId, "1.0.0", r1.GameFiles, r1.LauncherFiles);
        Assert.Empty(await UpdateGame(u, FakeSource.Of(r3)));
        Assert.Equal(new InstallState("alpha", 3, r1.GameId, "1.0.0"), InstallState.Read(f.L.StatePath));
        // a re-issue naming a lower launcher: the launcher part is replaced too (the seq orders releases)
        var r4 = f.Release(4, r1.GameId, "0.9.0", r1.GameFiles);
        Assert.Equal(PlanKind.Launcher, (await u.CheckAsync(FakeSource.Of(r4), Ct)).Kind);
        // a newer seq with the same files: accepted, the floor raised
        var r5 = f.Release(5, r1.GameId, "1.0.0", r1.GameFiles, r1.LauncherFiles);
        foreach (var (p, b) in r1.LauncherFiles)
            UpdateFixture.Write(Path.Combine(f.L.Root, p), b);
        var plan5 = await u.CheckAsync(FakeSource.Of(r5), Ct);
        Assert.Equal(PlanKind.SeqOnly, plan5.Kind);
        u.AcceptSeq(u.Open(plan5.Envelope!, "alpha"));
        Assert.Equal(5, InstallState.Read(f.L.StatePath)!.Seq);
        Assert.Throws<UpdateException>(() => u.Consider(r3.Envelope, "r3"));
    }

    [Fact]
    public async Task VerifyFindsAPlantedByteAndADeletedFileAndRepairRestoresThemOnce()
    {
        using var f = new UpdateFixture();
        var r1 = f.Release(1, "0.8.0-alpha+11111111", "1.0.0");
        var u = f.Installed(r1);
        var gd = f.L.GameDir(r1.GameId);
        var exe = File.ReadAllBytes(Path.Combine(gd, "ssx3.exe"));
        exe[10] ^= 1;
        File.WriteAllBytes(Path.Combine(gd, "ssx3.exe"), exe);
        File.Delete(Path.Combine(gd, "prompts", "a.png"));
        var bad = u.Verify();
        Assert.Equal(["game:prompts/a.png (missing)", "game:ssx3.exe (changed)"], bad.Select(b => b.ToString()));
        Assert.Equal(["game:ssx3.exe (changed)"], u.PlayCheck().Select(b => b.ToString()));
        var zip = await u.DownloadForRepairAsync(FakeSource.Of(r1), null, Ct);
        Assert.Empty(u.Repair(zip, bad));
        Assert.Empty(u.Verify());
        Assert.True(u.RepairedAlready);
        File.Delete(Path.Combine(gd, "ssx3.exe"));
        Assert.Equal(UpdateError.Repaired,
                     Assert.Throws<UpdateException>(() => u.Repair(new ZipInput(zip.Path, zip.Prefix), u.Verify())).Code);
    }

    [Fact]
    public async Task InstallFromAFileWorksOfflineAndRefusesStrangeZips()
    {
        using var f = new UpdateFixture();
        var r1 = f.Release(1, "0.8.0-alpha+11111111", "1.0.0");
        var r2 = f.Release(2, "0.8.1-alpha+22222222", "1.0.0");
        var u = f.Installed(r1);
        // the first-install zip of a newer release: its envelope checked, its game installed
        var offer = u.OpenFile(f.SaveZip("ssx3-" + r2.GameId + ".zip", r2.FirstInstallZip()));
        Assert.Equal(PlanKind.Game, offer.Plan.Kind);
        Assert.Empty(u.InstallGame(offer.Envelope!, offer.Game, null, Ct));
        Assert.Equal(r2.GameId, InstallState.Read(f.L.StatePath)!.Game);
        // an older first-install zip: refused by the seq rule
        Assert.Equal(UpdateError.Refused, Assert.Throws<UpdateException>(() =>
            u.OpenFile(f.SaveZip("old.zip", r1.FirstInstallZip()))).Code);
        // a member the manifest doesn't name
        var r3 = f.Release(3, "0.8.2-alpha+33333333", "1.0.0");
        Assert.Equal(UpdateError.Zip, Assert.Throws<UpdateException>(() => u.OpenFile(f.SaveZip("extra.zip",
            r3.FirstInstallZip(z => z.CreateEntry($"ssx3-{r3.GameId}/game/{r3.GameId}/extra.dll"))))).Code);
        // the game zip the stored manifest names (a repair offline), and one it doesn't
        var gz = u.OpenFile(f.SaveZip("g.zip", r2.GameZip));
        Assert.Equal(PlanKind.UpToDate, gz.Plan.Kind);
        Assert.Equal(UpdateError.Refused, Assert.Throws<UpdateException>(() =>
            u.OpenFile(f.SaveZip("g3.zip", r3.GameZip))).Code);
        // offline into a folder whose game is gone: the first-install zip installs it
        using var g = new UpdateFixture();
        var g1 = g.Release(1, r1.GameId, "1.0.0");
        g.Unzipped(g1);
        Directory.Delete(g.L.GameDir(r1.GameId), true);
        var ug = g.Updater();
        ug.Start(false);
        Assert.Null(ug.State);
        var o = ug.OpenFile(g.SaveZip("fi.zip", g1.FirstInstallZip()));
        Assert.Equal(PlanKind.Game, o.Plan.Kind);
        Assert.Empty(ug.InstallGame(o.Envelope!, o.Game, null, Ct));
        Assert.Equal(r1.GameId, InstallState.Read(g.L.StatePath)!.Game);
        await Task.CompletedTask;
    }

    [Fact]
    public void TheUnpackRefusesWhatTheManifestDoesntSay()
    {
        using var f = new UpdateFixture();
        var files = UpdateFixture.Game("x");
        var entries = files.ToDictionary(kv => "ssx3-game-x/" + kv.Key, kv => kv.Value);
        var man = files.ToDictionary(kv => kv.Key, kv => new FileEntry(kv.Value.Length,
            Convert.ToHexStringLower(System.Security.Cryptography.SHA256.HashData(kv.Value))), StringComparer.Ordinal);
        UpdateError Try(byte[] zip, IReadOnlyDictionary<string, FileEntry>? m = null)
        {
            var p = f.SaveZip("t.zip", zip);
            var dest = Path.Combine(f.Dir, "dest");
            if (Directory.Exists(dest))
                Directory.Delete(dest, true);
            try {
                UpdateFiles.Unpack(new ZipInput(p, "ssx3-game-x/"), m ?? man, dest);
                return (UpdateError)(-1);
            } catch (UpdateException x) {
                return x.Code;
            }
        }
        Assert.Equal((UpdateError)(-1), Try(UpdateFixture.Zip(entries)));
        Assert.Equal(UpdateError.Zip, Try(UpdateFixture.Zip(entries, z => z.CreateEntry("ssx3-game-x/more.txt"))));
        Assert.Equal(UpdateError.Zip, Try(UpdateFixture.Zip(entries, z => z.CreateEntry("ssx3-game-x/../up.txt"))));
        Assert.Equal(UpdateError.Zip, Try(UpdateFixture.Zip(entries, z => z.CreateEntry("ssx3-game-x/prompts/"))));
        Assert.Equal(UpdateError.Zip, Try(UpdateFixture.Zip(entries, z => z.CreateEntry("ssx3-game-x/SSX3.EXE"))));
        Assert.Equal(UpdateError.Zip, Try(UpdateFixture.Zip(entries, z => {
            var e = z.CreateEntry("ssx3-game-x/link");
            e.ExternalAttributes = unchecked((int)(0xA1FFu << 16));
        }), new Dictionary<string, FileEntry>(man) { ["link"] = new(0, new string('0', 64)) }));
        var smaller = new Dictionary<string, FileEntry>(man) {
            ["ssx3.exe"] = man["ssx3.exe"] with { Size = man["ssx3.exe"].Size - 1 } };
        Assert.Equal(UpdateError.Zip, Try(UpdateFixture.Zip(entries), smaller));   // more bytes than the manifest's
        var other = new Dictionary<string, FileEntry>(man) { ["ssx3.exe"] = man["ssx3.exe"] with { Sha256 = new string('a', 64) } };
        Assert.Equal(UpdateError.Hash, Try(UpdateFixture.Zip(entries), other));
        var missing = new Dictionary<string, byte[]>(entries);
        missing.Remove("ssx3-game-x/SDL3.dll");
        Assert.Equal(UpdateError.Zip, Try(UpdateFixture.Zip(missing)));
    }

    // ---- the self-update ---------------------------------------------------------------------------------------

    static (UpdateFixture F, TestRelease R1, TestRelease R2) Launchers()
    {
        var f = new UpdateFixture();
        var r1 = f.Release(1, "0.8.0-alpha+11111111", "1.0.0");
        var r2 = f.Release(2, "0.8.1-alpha+22222222", "1.0.1");
        f.Installed(r1);
        return (f, r1, r2);
    }

    static void AssertRoot(UpdateFixture f, TestRelease r)
    {
        foreach (var (p, b) in r.LauncherFiles)
            Assert.True(File.ReadAllBytes(Path.Combine(f.L.Root, p)).AsSpan().SequenceEqual(b), p);
    }

    static async Task<Journal> PrepareAndMove(UpdateFixture f, Updater u, SelfUpdater s, TestRelease r)
    {
        var plan = await u.CheckAsync(FakeSource.Of(r), Ct);
        Assert.Equal(PlanKind.Launcher, plan.Kind);
        var v = u.Open(plan.Envelope!, "alpha");
        var zip = await s.DownloadAsync(FakeSource.Of(r), v.M, null, Ct);
        var j = s.Prepare(v, zip);
        s.MoveIn(j);
        return j;
    }

    // the new launcher's side, as Program does it: a fresh updater of the new version, its proof, then the commit
    static void NewSide(UpdateFixture f, int n)
    {
        var nu = f.Updater("1.0.1");
        nu.Start(false, readOnly: true);
        var ns = f.Self(nu);
        Assert.Null(ns.Prove(n, null));
        ns.Commit(Journal.Read(f.L.JournalPath)!);
    }

    [Fact]
    public async Task TheHandoverCommitsWhenTheNewLauncherProvesItself()
    {
        var (f, r1, r2) = Launchers();
        using var fx = f;
        var u = f.Updater();
        u.Start(false);
        var s = f.Self(u);
        var j = await PrepareAndMove(f, u, s, r2);
        Assert.Equal("SSX3Plus.exe", j.Files[^1].Path);   // the exe moves last
        Assert.True(s.Handover(new FakeHandover(n => { NewSide(f, n); return HandoverResult.Signalled; }), j,
                               TimeSpan.FromSeconds(1), out _));
        AssertRoot(f, r2);
        var st = InstallState.Read(f.L.StatePath)!;
        Assert.Equal(("1.0.1", 2L, r1.GameId), (st.Launcher, st.Seq, st.Game));
        Assert.Equal(r2.Envelope, File.ReadAllBytes(f.L.ManifestPath));
        Assert.Equal(r1.Envelope, File.ReadAllBytes(f.L.GameEnvelopePath));   // the game waits
        Assert.False(File.Exists(f.L.JournalPath) || Directory.Exists(f.L.OldDir(j.N)) || Directory.Exists(f.L.NextDir));
        // the new launcher's next start: the waiting game is the plan; installed, game.txt goes
        var nu = f.Updater("1.0.1");
        nu.Start(false);
        Assert.Equal(r1.GameId, nu.GameTruth!.M.Game.Id);
        var plan = nu.Decide(nu.Newest!);
        Assert.Equal(PlanKind.Game, plan.Kind);
        var zip = await nu.DownloadGameAsync(FakeSource.Of(r2), nu.Newest!.M, null, Ct);
        Assert.Empty(nu.InstallGame(nu.Newest!, zip, null, Ct));
        Assert.False(File.Exists(f.L.GameEnvelopePath));
        Assert.Equal(r2.GameId, InstallState.Read(f.L.StatePath)!.Game);
    }

    [Theory]
    [InlineData(HandoverResult.ExitedFirst)]
    [InlineData(HandoverResult.TimedOutEnded)]
    [InlineData(HandoverResult.StartFailed)]
    public async Task AFailedHandoverPutsTheOldLauncherBack(HandoverResult how)
    {
        var (f, r1, r2) = Launchers();
        using var fx = f;
        var u = f.Updater();
        u.Start(false);
        var s = f.Self(u);
        var j = await PrepareAndMove(f, u, s, r2);
        Assert.False(s.Handover(new FakeHandover(_ => how), j, TimeSpan.FromSeconds(1), out var why));
        Assert.Contains("1.0.0 is back", why);
        AssertRoot(f, r1);
        Assert.True(File.Exists(Path.Combine(f.L.FailedDir(j.N), "SSX3Plus.exe")));
        Assert.False(File.Exists(f.L.JournalPath));
        Assert.Equal("1.0.0", InstallState.Read(f.L.StatePath)!.Launcher);
        Assert.Equal(1, Attempts.Read(f.L.AttemptsPath).LauncherFailures);
        // the next start cleans failed-<n>; three more failures hold that version
        Assert.Empty(f.Updater().Start(false).Problems);
        Assert.False(Directory.Exists(f.L.FailedDir(j.N)));
        new Attempts("", "1.0.1", 4, j.N).Write(f.L.AttemptsPath);
        var held = f.Updater();
        held.Start(false);
        Assert.Equal(PlanKind.Held, (await held.CheckAsync(FakeSource.Of(r2), Ct)).Kind);
    }

    [Fact]
    public async Task ANewLauncherThatCantProveItselfNeverCommits()
    {
        var (f, _, r2) = Launchers();
        using var fx = f;
        var u = f.Updater();
        u.Start(false);
        var s = f.Self(u);
        var j = await PrepareAndMove(f, u, s, r2);
        // its keys don't verify the manifest (a launcher built with other keys): no proof
        using var other = System.Security.Cryptography.ECDsa.Create(System.Security.Cryptography.ECCurve.NamedCurves.nistP256);
        var stranger = new Updater(f.L, [TrustedKey.FromPem(KeyRole.Release, other.ExportSubjectPublicKeyInfoPem())],
                                   "1.0.1", f.Log.Add);
        stranger.Start(false, readOnly: true);
        Assert.Contains("signature", f.Self(stranger).Prove(j.N, null) ?? "", StringComparison.OrdinalIgnoreCase);
        // a version other than the journal's, and a root file changed after the moves
        var older = f.Updater("1.0.0");
        older.Start(false, readOnly: true);
        Assert.NotNull(f.Self(older).Prove(j.N, null));
        File.AppendAllText(Path.Combine(f.L.BinDir, "libSkiaSharp.dll"), "x");
        var nu = f.Updater("1.0.1");
        nu.Start(false, readOnly: true);
        Assert.Contains("root files", f.Self(nu).Prove(j.N, null));
    }

    [Theory]
    [InlineData(1, UpdateError.Refused)]
    [InlineData(3, UpdateError.NewLauncher)]
    public void AManifestOfAnotherFormatIsRefusedAndANewerOneAsksForANewLauncher(int format, UpdateError want)
    {
        // round LT (DESIGN.md 2.2): format 1 is the single-file launchers'; a newer format is a newer launcher's
        using var f = new UpdateFixture();
        var u = f.Installed(f.Release(1, "0.8.0-alpha+11111111", "1.0.0"));
        var r2 = f.Release(2, "0.8.1-alpha+22222222", "1.0.0", edit: m => new JObj(m.Members.Select(kv =>
            kv.Key == "format" ? new KeyValuePair<string, JNode>("format", new JInt(format)) : kv).ToList()));
        Assert.Equal(want, Assert.Throws<UpdateException>(() => u.Consider(r2.Envelope, "the update source")).Code);
        Assert.Equal(1, InstallState.Read(f.L.StatePath)!.Seq);
    }

    [Theory]
    [InlineData("next-ready")]
    [InlineData("journal")]
    [InlineData("exe-out")]
    [InlineData("moved")]
    [InlineData("new-commit")]
    public async Task AKillAtEachSelfUpdateStepRecoversAtTheNextStart(string step)
    {
        var (f, r1, r2) = Launchers();
        using var fx = f;
        var u = f.Updater(killAt: step == "new-commit" ? null : step);
        u.Start(false);
        var s = f.Self(u);
        Journal? j = null;
        if (step == "new-commit") {
            j = await PrepareAndMove(f, u, s, r2);
            var nu = f.Updater("1.0.1", killAt: step);
            nu.Start(false, readOnly: true);
            var ns = f.Self(nu);
            Assert.Null(ns.Prove(j.N, null));
            Assert.Throws<Killed>(() => ns.Commit(j));
        } else {
            await Assert.ThrowsAsync<Killed>(() => PrepareAndMove(f, u, s, r2));
        }
        // the root exe is missing after "exe-out": README.txt's way (round LT), launcher\bin\SSX3Plus.exe, which runs
        // the new version (launcher\bin\ moved before the root exe)
        bool exeGone = !File.Exists(f.L.ExePath);
        Assert.Equal(step == "exe-out", exeGone);
        bool allNew = step is "moved" or "new-commit";
        // the next start of the exe that is at the root (the new one when all moved, else the old one)
        var version = allNew || exeGone ? "1.0.1" : "1.0.0";
        var next = f.Updater(version);
        next.Start(false, readOnly: true);
        var ns2 = f.Self(next);
        if (exeGone)
            ns2.ProcessPath = () => Path.Combine(f.L.BinDir, "SSX3Plus.exe");
        var rec = File.Exists(f.L.JournalPath) ? ns2.Recover(null) : RecoverResult.None;
        // then the root exe's start (after RevertedRestart: the restored old one)
        var rep = f.Updater(allNew ? "1.0.1" : "1.0.0").Start(false);
        Assert.Empty(rep.Problems);
        if (allNew) {
            Assert.Equal(RecoverResult.Finished, rec);
            AssertRoot(f, r2);
            Assert.Equal("1.0.1", InstallState.Read(f.L.StatePath)!.Launcher);
        } else {
            Assert.Equal(step == "next-ready" ? RecoverResult.None
                         : exeGone ? RecoverResult.RevertedRestart : RecoverResult.Reverted, rec);
            AssertRoot(f, r1);
            Assert.Equal("1.0.0", InstallState.Read(f.L.StatePath)!.Launcher);
        }
        Assert.False(File.Exists(f.L.JournalPath) || Directory.Exists(f.L.NextDir)
                     || Directory.GetDirectories(f.L.LauncherDir).Any(d => Path.GetFileName(d) is not ("licenses" or "bin")));
        // the moved files the old launcher sees after a revert when the new one started it again
        _ = r1;
    }

    [Fact]
    public async Task ANewLauncherTheRootDoesntHoldWholeIsUndoneAtTheNextStart()
    {
        var (f, r1, r2) = Launchers();
        using var fx = f;
        var u = f.Updater();
        u.Start(false);
        var s = f.Self(u);
        var j = await PrepareAndMove(f, u, s, r2);
        File.Delete(Path.Combine(f.L.BinDir, "libSkiaSharp.dll"));     // a scanner took a new file
        var nu = f.Updater("1.0.1");
        nu.Start(false, readOnly: true);
        Assert.Equal(RecoverResult.RevertedRestart, f.Self(nu).Recover(null));
        AssertRoot(f, r1);
        Assert.Equal(1, Attempts.Read(f.L.AttemptsPath).LauncherFailures);
        _ = j;
    }

    [Fact]
    public async Task ABackupKeyManifestOnlyReplacesTheLauncher()
    {
        var (f, r1, _) = Launchers();
        using var fx = f;
        var rb = f.Release(2, "0.9.9-alpha+99999999", "1.0.1", backup: true);
        var u = f.Updater();
        u.Start(false);
        var plan = await u.CheckAsync(FakeSource.Of(rb), Ct);
        Assert.Equal(PlanKind.Launcher, plan.Kind);
        var v = u.Open(plan.Envelope!, "alpha");
        Assert.Equal(KeyRole.Backup, v.Verified.SignedBy);
        Assert.Equal(UpdateError.Refused, Assert.Throws<UpdateException>(() =>
            u.InstallGame(v, new ZipInput("x", "y"), null, Ct)).Code);
        var s = f.Self(u);
        var zip = await s.DownloadAsync(FakeSource.Of(rb), v.M, null, Ct);
        var j = s.Prepare(v, zip);
        s.MoveIn(j);
        var nu = f.Updater("1.0.1");
        nu.Start(false, readOnly: true);
        var ns = f.Self(nu);
        Assert.Null(ns.Prove(j.N, null));
        ns.Commit(j);
        var after = f.Updater("1.0.1");
        after.Start(false);
        Assert.Equal(r1.GameId, after.GameTruth!.M.Game.Id);
        Assert.Equal(PlanKind.UpToDate, after.Decide(after.Newest!).Kind);   // its game part is never used
    }

    [Fact]
    public void PreloadLoadsEveryReferencedAssembly()
    {
        SelfUpdater.Preload();
        var loaded = AppDomain.CurrentDomain.GetAssemblies().Select(a => a.GetName().Name).ToHashSet();
        Assert.Contains("System.Diagnostics.Process", loaded);
        Assert.Equal(0, SelfUpdater.Preload());
    }

    [Fact]
    public void TheJournalRoundTripsAndRefusesBadLines()
    {
        var j = new Journal(3, "1.0.0", "1.0.1", [new("SDL3.dll", new string('a', 64), null),
                                                  new("SSX3Plus.exe", new string('b', 64), new string('c', 64))]);
        Assert.Equal(j.Format(), Journal.Parse(j.Format()).Format());
        Assert.Throws<MalformedFileException>(() => Journal.Parse("ssx3plus-journal 1\nattempt x\n"u8.ToArray()));
        Assert.Throws<MalformedFileException>(() => Journal.Parse(Encoding.ASCII.GetBytes(
            "ssx3plus-journal 1\nattempt 1\nfrom 1.0.0\nto 1.0.1\nfile ../x - -\n")));
        Assert.Equal(@"/a/b", InstallLayout.RootOfExeDir("/a/b/launcher/bin"));
        Assert.Equal(@"/a/b", InstallLayout.RootOfExeDir("/a/b/launcher/bin/"));
        Assert.Equal(@"/a/b/launcher/old-3", InstallLayout.RootOfExeDir("/a/b/launcher/old-3"));
        Assert.Equal(@"/a/b/x/bin", InstallLayout.RootOfExeDir("/a/b/x/bin"));
    }
}
