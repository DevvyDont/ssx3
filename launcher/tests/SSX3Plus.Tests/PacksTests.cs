// Round L1B (notes/launcher/DESIGN.md 1.2, 1.3): the launcher's Track Packs parts: disc.ini read and written as
// host/plat/discini.c does, the packs' states from their manifests, the writer lock against a reader and another
// writer, the converter's progress lines, a conversion cancelled and resumed (a stand-in converter speaking
// convert_pack.py's protocol), the disc search by serial and the menu's refusals, launcher.ini's new keys.
using System.Diagnostics;
using System.Text;
using SSX3Plus.Core;

namespace SSX3Plus.Tests;

public sealed class PacksTests : IDisposable
{
    const string V1 = "1111111111111111111111111111111111111111111111111111111111111111";
    const string V2 = "2222222222222222222222222222222222222222222222222222222222222222";

    readonly string _dir = Directory.CreateTempSubdirectory("ssx3plus-packs-").FullName;

    public void Dispose() => Directory.Delete(_dir, true);

    // ---- disc.ini ----------------------------------------------------------------------------------------------

    [Fact]
    public void DiscIniReadsAndWritesAsTheGameDoes()
    {
        // a new file: the game's two comment lines, then the key
        var t = DiscIni.Set(null, "tricky_path", @"D:\Discs\SSX Tricky.iso");
        Assert.Equal(DiscIni.NewHeader + "tricky_path = D:\\Discs\\SSX Tricky.iso\n", t);
        Assert.Equal(@"D:\Discs\SSX Tricky.iso", DiscIni.Get(t, "tricky_path"));
        Assert.Null(DiscIni.Get(t, "ssx_path"));

        // spaces and tabs around the key and '=', CRs, an empty value skipped, the first value wins
        var crlf = "; comment\r\n  iso_path\t=  C:\\a b.iso \r\nssx_path=\r\nssx_path = E:\\x.cue\r\n"
                   + "ssx_path = F:\\y\r\n";
        Assert.Equal(@"C:\a b.iso", DiscIni.Get(crlf, "iso_path"));
        Assert.Equal(@"E:\x.cue", DiscIni.Get(crlf, "ssx_path"));
        Assert.Null(DiscIni.Get("iso_path2 = x\n", "iso_path"));

        // setting a key: its first line replaced, later ones gone, the rest kept without CRs, empty lines kept
        Assert.Equal("; comment\n  iso_path\t=  C:\\a b.iso \n\nssx_path = G:\\z.cue\ntail\n",
                     DiscIni.Set("; comment\r\n  iso_path\t=  C:\\a b.iso \r\n\r\nssx_path=\r\nssx_path = E:\\x\r\n"
                                 + "tail", "ssx_path", @"G:\z.cue"));
        Assert.Equal("a\nssx_path = v\n", DiscIni.Set("a\n", "ssx_path", "v"));
        Assert.Throws<ArgumentException>(() => DiscIni.Set("", "ssx_path", "a\nb"));

        // the file: atomic, created with its folder
        var path = Path.Combine(_dir, "SSX3", "disc.ini");
        Assert.Null(DiscIni.Read(path));
        DiscIni.Write(path, "iso_path", "C:\\SSX 3.iso");
        DiscIni.Write(path, "tricky_path", "C:\\Tricky.iso");
        DiscIni.Write(path, "iso_path", "D:\\SSX 3.iso");
        Assert.Equal(DiscIni.NewHeader + "iso_path = D:\\SSX 3.iso\ntricky_path = C:\\Tricky.iso\n",
                     File.ReadAllText(path));
        Assert.False(File.Exists(path + ".tmp"));
    }

    // ---- the packs' states ---------------------------------------------------------------------------------------

    void Manifest(string pack, string conv, int have, int missing, bool trackConv = true)
    {
        var dir = Path.Combine(_dir, "TrackPacks", pack);
        Directory.CreateDirectory(Path.Combine(dir, "DATA", "WORLDS"));
        var tracks = string.Join(", ", Enumerable.Range(0, have).Select(i =>
            $"\"T{i:00}\": {{\"title\": \"Course {i}\"{(trackConv ? $", \"converter\": \"{conv}\"" : "")}}}"));
        var miss = string.Join(", ", Enumerable.Range(have, missing).Select(i => $"\"T{i:00}\""));
        File.WriteAllText(Path.Combine(dir, "manifest.json"),
                          $"{{\"converter\": \"{conv}\", \"format\": 1, \"missing\": [{miss}], \"pack\": \"{pack}\", "
                          + $"\"tracks\": {{{tracks}}}}}\n");
        File.WriteAllBytes(Path.Combine(dir, "DATA", "WORLDS", "t.ssh"), new byte[3 << 20]);
    }

    [Fact]
    public void PackStatesComeFromTheManifest()
    {
        var packs = Path.Combine(_dir, "TrackPacks");
        Assert.Equal(PackState.NotAdded, PackInfo.Read(packs, PackDef.Tricky, V1).State);
        Manifest("tricky", V1, 11, 0);
        var r = PackInfo.Read(packs, PackDef.Tricky, V1);
        Assert.Equal((PackState.Ready, 11, 3L), (r.State, r.Have, r.Megabytes));
        var songs = Path.Combine(packs, "tricky", "DATA", "AUDIO", "TRICKY");     // round MI2: the songs count too
        Directory.CreateDirectory(songs);
        File.WriteAllBytes(Path.Combine(songs, "TSONG.MUS"), new byte[2 << 20]);
        Assert.Equal(5L, PackInfo.Read(packs, PackDef.Tricky, V1).Megabytes);
        Assert.Equal(PackState.NeedsUpdate, PackInfo.Read(packs, PackDef.Tricky, V2).State);
        Manifest("ssx", V1, 4, 5);                                   // a cancelled first add
        Assert.Equal(PackState.Partial, PackInfo.Read(packs, PackDef.Og, V1).State);
        Manifest("ssx", "", 4, 5);                                   // a manifest from before round MB
        Assert.Equal(PackState.NeedsUpdate, PackInfo.Read(packs, PackDef.Og, V1).State);
        Manifest("ssx", V1, 0, 9);                                   // every course failed
        Assert.Equal(PackState.NotAdded, PackInfo.Read(packs, PackDef.Og, V1).State);
        File.WriteAllText(Path.Combine(packs, "ssx", "manifest.json"), "{\"format\": 2}");
        Assert.Equal(PackState.NotAdded, PackInfo.Read(packs, PackDef.Og, V1).State);
        File.WriteAllText(Path.Combine(packs, "ssx", "manifest.json"), "{not json");
        Assert.Equal(PackState.NotAdded, PackInfo.Read(packs, PackDef.Og, V1).State);
    }

    // ---- round AV2: when the launcher runs the thumbnails' run -------------------------------------------------

    [Fact]
    public void ThePicturesKeyChangesWithTheGameTheConversionsAndTheMissingPictures()
    {
        const string G1 = "0.9.9-alpha+11111111", G2 = "0.9.9-alpha+22222222";
        var packs = Path.Combine(_dir, "TrackPacks");
        Assert.Equal("", PackPictures.Key(packs, G1));                     // no pack: nothing to picture
        Manifest("ssx", V1, 0, 9);
        Assert.Equal("", PackPictures.Key(packs, G1));                     // no course
        Manifest("tricky", V1, 2, 9);
        var none = PackPictures.Key(packs, G1);
        Assert.Matches("^[0-9a-f]{16}$", none);
        Assert.Equal(none, PackPictures.Key(packs, G1));
        Assert.NotEqual(none, PackPictures.Key(packs, G2));                // another game version (its cameras)
        var thumbs = Path.Combine(packs, "tricky", "THUMBS");
        Directory.CreateDirectory(thumbs);
        foreach (var e in new[] { "T00", "T01" }) {
            File.WriteAllBytes(Path.Combine(thumbs, e + ".PNG"), [1]);
            File.WriteAllText(Path.Combine(thumbs, e + ".TXT"), "format 1\n");
        }
        var made = PackPictures.Key(packs, G1);
        Assert.NotEqual(none, made);                                       // both made
        File.Delete(Path.Combine(thumbs, "T01.TXT"));                      // a run ended halfway, a file deleted
        var half = PackPictures.Key(packs, G1);
        Assert.NotEqual(made, half);
        Assert.NotEqual(none, half);
        File.WriteAllText(Path.Combine(thumbs, "T01.TXT"), "format 1\n");
        Assert.Equal(made, PackPictures.Key(packs, G1));                   // the pictures' contents don't count
        Manifest("tricky", V2, 2, 9);                                      // another conversion: the courses' files
        Assert.NotEqual(made, PackPictures.Key(packs, G1));
    }

    // ---- the writer lock ---------------------------------------------------------------------------------------

    [Fact]
    public async Task TheWriterLockWaitsForReadersAndOtherWriters()
    {
        var packs = Path.Combine(_dir, "TrackPacks");
        using (var first = PackLock.TryWrite(packs, PackDef.Tricky, TimeSpan.Zero)) {
            Assert.NotNull(first);
            Assert.Null(PackLock.TryWrite(packs, PackDef.Tricky, TimeSpan.FromMilliseconds(300)));
            using var other = PackLock.TryWrite(packs, PackDef.Og, TimeSpan.Zero);       // another pack's own lock
            Assert.NotNull(other);
        }
        Assert.True(File.Exists(PackLock.PathOf(packs, PackDef.Tricky)));                 // never deleted
        if (OperatingSystem.IsWindows())
            return;                                 // the Windows test drives the game's own reader (E2E)
        // a reader as the game takes it on Linux (flock LOCK_SH, pc/tracks/packlock.cpp): the writer waits, then
        // takes the lock once the reader ends
        using var reader = Process.Start(new ProcessStartInfo("flock") {
            ArgumentList = { "-s", PackLock.PathOf(packs, PackDef.Tricky), "sleep", "1.2" },
            UseShellExecute = false })!;
        await Task.Delay(300, TestContext.Current.CancellationToken);
        Assert.Null(PackLock.TryWrite(packs, PackDef.Tricky, TimeSpan.FromMilliseconds(200)));
        using var after = PackLock.TryWrite(packs, PackDef.Tricky, TimeSpan.FromSeconds(5));
        Assert.NotNull(after);
        await reader.WaitForExitAsync(TestContext.Current.CancellationToken);
    }

    // ---- the converter -----------------------------------------------------------------------------------------

    [Theory]
    [InlineData("pack tricky 11", "pack", 0, 11, "", "tricky")]
    [InlineData("course 3 11 alaska Elysium Alps", "course", 3, 11, "alaska", "Elysium Alps")]
    [InlineData("done 3 11 alaska", "done", 3, 11, "alaska", "")]
    [InlineData("skip 4 11 merqury", "skip", 4, 11, "merqury", "")]
    [InlineData("failed 5 11 aloha the importer stopped: bad ssh", "failed", 5, 11, "aloha",
                "the importer stopped: bad ssh")]
    [InlineData("error This image is not SSX Tricky.", "error", 0, 0, "", "This image is not SSX Tricky.")]
    [InlineData("finished 10 1 11", "finished", 10, 11, "", "1")]
    public void ConverterLinesParse(string line, string kind, int i, int n, string engine, string text)
    {
        Assert.Equal(new ConverterLine(kind, i, n, engine, text), ConverterLine.Parse(line));
    }

    [Theory]
    [InlineData("thumb 2 20 garibaldi", "thumb", 2, 20, "garibaldi", "")]
    [InlineData("done 2 20 garibaldi", "done", 2, 20, "garibaldi", "")]
    [InlineData("failed 3 20 aloha no frame", "failed", 3, 20, "aloha", "no frame")]
    [InlineData("finished 18 2 20", "finished", 18, 20, "", "2")]
    public void ThumbnailLinesParse(string line, string kind, int i, int n, string engine, string text)
    {
        Assert.Equal(new ConverterLine(kind, i, n, engine, text), ThumbsRun.ParseLine(line));
        Assert.Null(ThumbsRun.ParseLine("[thumbs] a log line"));
        Assert.Null(ConverterLine.Parse("Traceback (most recent call last):"));
    }

    // A stand-in converter: convert_pack.py's command line, progress lines, exit codes, manifest rules (a course is
    // kept only when its entry names the current converter; the pack names it only when every course does) and
    // its cancel (stdin closed: the course being built dropped, exit 3). Its version: STANDIN_CONV; each course
    // takes STANDIN_MS.
    const string StandIn = """
        import json, os, sys, threading, time
        a = sys.argv[1:]
        def arg(k):
            return a[a.index(k) + 1] if k in a else None
        if "--identify" in a:
            t = open(arg("--identify")).read().strip()
            print(t)
            sys.exit(2 if t.startswith("error ") else 0)
        conv, ms = os.environ["STANDIN_CONV"], int(os.environ.get("STANDIN_MS", "50"))
        pack, out = arg("--pack"), arg("--out")
        n = 11 if pack == "tricky" else 9
        if not open(arg("--image")).read().startswith("disc " + pack):
            print("error That image is not this pack's disc.", flush=True)
            sys.exit(2)
        cancel = threading.Event()
        def watch():
            sys.stdin.read()
            cancel.set()
        threading.Thread(target=watch, daemon=True).start()
        os.makedirs(os.path.join(out, "DATA", "WORLDS"), exist_ok=True)
        mp = os.path.join(out, "manifest.json")
        try:
            old = json.load(open(mp))
        except (OSError, ValueError):
            old = {}
        tracks = dict(old.get("tracks", {}))
        def write():
            missing = ["T%02d" % i for i in range(n) if "T%02d" % i not in tracks]
            other = sorted({t.get("converter", "") for t in tracks.values()} - {conv})
            m = {"converter": other[0] if other else conv, "format": 1, "missing": missing, "pack": pack,
                 "tracks": tracks}
            open(mp + ".tmp", "w").write(json.dumps(m, sort_keys=True))
            os.replace(mp + ".tmp", mp)
        print("pack %s %d" % (pack, n), flush=True)
        done = 0
        for i in range(n):
            e = "T%02d" % i
            if tracks.get(e, {}).get("converter") == conv:
                print("skip %d %d %s" % (i + 1, n, e), flush=True)
                continue
            print("course %d %d %s Course %d" % (i + 1, n, e, i), flush=True)
            time.sleep(ms / 1000.0)
            if cancel.is_set():
                write()
                sys.exit(3)
            tracks[e] = {"title": "Course %d" % i, "converter": conv}
            open(os.path.join(out, "DATA", "WORLDS", e + ".ssh"), "wb").write(b"x" * 1000)
            write()
            done += 1
            print("done %d %d %s" % (i + 1, n, e), flush=True)
        write()
        print("finished %d 0 %d" % (done, n), flush=True)
        """;

    ConverterTool Tool()
    {
        var script = Path.Combine(_dir, "convert_pack.py");
        File.WriteAllText(script, StandIn.Replace("\r\n", "\n"));
        return new ConverterTool(OperatingSystem.IsWindows() ? "python" : "python3", script);
    }

    string Image(string name, string text)
    {
        var p = Path.Combine(_dir, name);
        File.WriteAllText(p, text);
        return p;
    }

    async Task<(int Code, List<ConverterLine> Lines)> Convert(ConverterTool tool, PackDef pack, string image,
                                                              string conv, int ms, int cancelAt = 0)
    {
        Environment.SetEnvironmentVariable("STANDIN_CONV", conv);
        Environment.SetEnvironmentVariable("STANDIN_MS", ms.ToString());
        var lines = new List<ConverterLine>();
        var outDir = Path.Combine(_dir, "TrackPacks", pack.Id);
        using var run = tool.Convert(pack, image, outDir, l => {
            lock (lines)
                lines.Add(l);
        });
        if (cancelAt > 0) {
            while (!run.Exited.IsCompleted) {
                lock (lines)
                    if (lines.Count(l => l.Kind == "done") >= cancelAt)
                        break;
                await Task.Delay(10);
            }
            await run.CancelAsync(TimeSpan.FromSeconds(5));
        }
        return (await run.Exited, lines);
    }

    [Fact]
    public async Task AConversionCancelledResumesWhereItStopped()
    {
        var tool = Tool();
        var packs = Path.Combine(_dir, "TrackPacks");
        var img = Image("tricky.iso", "disc tricky");

        // the first add, cancelled after 3 courses: exit 3, those 3 kept, the pack partial (not outdated)
        var (code, lines) = await Convert(tool, PackDef.Tricky, img, V1, 150, cancelAt: 3);
        Assert.Equal(3, code);
        var r = PackInfo.Read(packs, PackDef.Tricky, V1);
        Assert.Equal(PackState.Partial, r.State);
        Assert.InRange(r.Have, 3, 4);
        int had = r.Have;

        // resumed: the courses in place skipped, the rest converted
        (code, lines) = await Convert(tool, PackDef.Tricky, img, V1, 5);
        Assert.Equal(0, code);
        Assert.Equal(had, lines.Count(l => l.Kind == "skip"));
        Assert.Equal(11 - had, lines.Count(l => l.Kind == "done"));
        Assert.Equal(PackState.Ready, PackInfo.Read(packs, PackDef.Tricky, V1).State);

        // a new converter: outdated; its update cancelled after 4 courses still names the old converter (fork
        // issue #72), and the next run converts only the 7 left
        Assert.Equal(PackState.NeedsUpdate, PackInfo.Read(packs, PackDef.Tricky, V2).State);
        (code, _) = await Convert(tool, PackDef.Tricky, img, V2, 150, cancelAt: 4);
        Assert.Equal(3, code);
        r = PackInfo.Read(packs, PackDef.Tricky, V2);
        Assert.Equal((PackState.NeedsUpdate, V1, 11), (r.State, r.Converter, r.Have));
        (code, lines) = await Convert(tool, PackDef.Tricky, img, V2, 5);
        Assert.Equal(0, code);
        Assert.InRange(lines.Count(l => l.Kind == "done"), 6, 7);
        Assert.Equal(PackState.Ready, PackInfo.Read(packs, PackDef.Tricky, V2).State);

        // the wrong disc: exit 2 and the converter's sentence
        (code, lines) = await Convert(tool, PackDef.Og, img, V2, 5);
        Assert.Equal(2, code);
        Assert.Equal("That image is not this pack's disc.", lines.Single(l => l.Kind == "error").Text);
    }

    // ---- the discs ---------------------------------------------------------------------------------------------

    [Fact]
    public void IdentifyReadsTheConvertersAnswer()
    {
        var tool = Tool();
        var id = tool.Identify(Image("a.iso", "{\"pack\": \"tricky\", \"sector\": 2048, \"serial\": \"SLUS_203.26\"}"));
        Assert.Equal(new DiscId("SLUS_203.26", "tricky", 2048, null), id);
        id = tool.Identify(Image("b.iso", "error That file is not a disc image the converter reads."));
        Assert.Equal("That file is not a disc image the converter reads.", id.Error);
        Assert.False(id.Ok);
    }

    static readonly DiscId Tricky = new("SLUS_203.26", "tricky", 2048, null);
    static readonly DiscId TrickyRaw = new("SLUS_203.26", "tricky", 2352, null);
    static readonly DiscId Og = new("SLUS_200.95", "ssx", 2352, null);
    static readonly DiscId Ssx3 = new("SLUS_207.72", "ssx3", 2048, null);
    static readonly DiscId Pal = new("SLES_503.18", "", 2048, null);

    [Fact]
    public void TheMenusRefusalsInItsWords()
    {
        Assert.Null(DiscSearch.Refusal(PackDef.Tricky, Tricky));
        Assert.Null(DiscSearch.Refusal(PackDef.Og, Og));
        Assert.Equal("This SSX Tricky image is a raw .bin: save the disc as an .iso instead.",
                     DiscSearch.Refusal(PackDef.Tricky, TrickyRaw));
        Assert.Equal("That is SSX 3's own disc, not SSX Tricky. Choose your SSX Tricky disc image.",
                     DiscSearch.Refusal(PackDef.Tricky, Ssx3));
        Assert.Equal("That is SSX (2000), not SSX Tricky. Choose it on the SSX (2000) card.",
                     DiscSearch.Refusal(PackDef.Tricky, Og));
        Assert.Equal("That disc (SLES_503.18) is not SSX (2000) for North America (SLUS-20095). Only the USA disc "
                     + "works for now.", DiscSearch.Refusal(PackDef.Og, Pal));
        Assert.Equal("bad", DiscSearch.Refusal(PackDef.Og, new DiscId("", "", 0, "bad")));
        Assert.Null(DiscSearch.RefusalSsx3(Ssx3));
        Assert.Equal("That is SSX Tricky, not SSX 3. Choose your SSX 3 (USA) disc image.",
                     DiscSearch.RefusalSsx3(Tricky));
    }

    [Fact]
    public void TheSearchFindsTheDiscsBesideSsx3sBySerial()
    {
        var images = Path.Combine(_dir, "Discs");
        Directory.CreateDirectory(Path.Combine(images, "SSX (USA)"));
        Directory.CreateDirectory(Path.Combine(images, ".hidden"));
        var big = new byte[DiscSearch.MinBytes];
        string P(string rel) => Path.Combine(images, rel);
        foreach (var f in new[] { "SSX 3.iso", "named tricky.ISO", "renamed.img", "SSX (USA)/SSX (USA).bin",
                                  "SSX (USA)/SSX (USA).cue", ".hidden/x.iso", "notes.txt" })
            File.WriteAllBytes(P(f), f.EndsWith(".cue") ? [] : big);
        File.WriteAllBytes(P("small.iso"), new byte[1000]);
        var ids = new Dictionary<string, DiscId> {
            [P("named tricky.ISO")] = TrickyRaw,         // not a 2048-byte image: not Tricky's
            [P("renamed.img")] = Tricky,
            [P("SSX (USA)/SSX (USA).bin")] = Og,
        };
        var asked = new List<string>();
        DiscId Identify(string p)
        {
            asked.Add(Path.GetRelativePath(images, p).Replace('\\', '/'));
            return ids.GetValueOrDefault(p, Pal);
        }
        var none = new Dictionary<string, string?>();
        var found = DiscSearch.Run(none, P("SSX 3.iso"), Identify);
        Assert.Equal(new DiscFound(P("renamed.img"), DiscFrom.FoundBeside, false), found["tricky"]);
        Assert.Equal(new DiscFound(P("SSX (USA)/SSX (USA).bin"), DiscFrom.FoundBeside, false), found["ssx"]);
        // never SSX 3's own image, a small file, a hidden folder, a .txt; a .cue too small to be looked at
        Assert.Equal(["named tricky.ISO", "renamed.img", "SSX (USA)/SSX (USA).bin"], asked);

        // remembered paths first: no search when both are there; a remembered file gone is said so
        asked.Clear();
        found = DiscSearch.Run(new Dictionary<string, string?> { ["tricky"] = P("renamed.img"),
                                                                ["ssx"] = P("SSX (USA)/SSX (USA).bin") },
                               P("SSX 3.iso"), Identify);
        Assert.Equal(DiscFrom.Remembered, found["tricky"].From);
        Assert.Equal(2, asked.Count);
        found = DiscSearch.Run(new Dictionary<string, string?> { ["tricky"] = P("gone.iso") }, null, Identify);
        Assert.Equal(new DiscFound(null, DiscFrom.None, true), found["tricky"]);
        Assert.Equal(new DiscFound(null, DiscFrom.None, false), found["ssx"]);
        Assert.True(DiscSearch.IsImageName("a.CUE"));
        Assert.False(DiscSearch.IsImageName("a.iso.txt"));
    }

    // ---- launcher.ini's new keys -------------------------------------------------------------------------------

    [Fact]
    public void TheSettingsRememberTheOfferThePutOffPacksAndTheTriedConverter()
    {
        var s = LauncherSettings.Default;
        Assert.Equal("check_updates=1\nwhile_playing=tray\n",
                     string.Join("\n", Encoding.UTF8.GetString(s.Format()).Split('\n').Skip(1)));
        s = s with { PacksOffered = true };
        s = s.WithNext(PackDef.Og, true).WithNext(PackDef.Tricky, true).WithTried(PackDef.Og, V1);
        Assert.Equal("tricky ssx", s.PacksNext);
        Assert.Equal(["tricky", "ssx"], s.Next);
        var back = LauncherSettings.Parse(s.Format());
        Assert.Equal(s, back);
        Assert.Equal(V1, back.Tried(PackDef.Og));
        Assert.Equal("", back.Tried(PackDef.Tricky));
        Assert.Equal("ssx", back.WithNext(PackDef.Tricky, false).PacksNext);
        Assert.Throws<MalformedFileException>(() => LauncherSettings.Parse("packs_next=tricky onTour\n"u8));
        Assert.Throws<MalformedFileException>(() => LauncherSettings.Parse("tried_ssx=abc\n"u8));
        Assert.Throws<MalformedFileException>(() => LauncherSettings.Parse("packs_offered=yes\n"u8));
        // round AV2: the pictures' key of the last thumbnails' run that made them all
        s = s with { PicturesFor = "0123456789abcdef" };
        Assert.Contains("\npictures_for=0123456789abcdef\n", Encoding.UTF8.GetString(s.Format()));
        Assert.Equal(s, LauncherSettings.Parse(s.Format()));
        Assert.Throws<MalformedFileException>(() => LauncherSettings.Parse("pictures_for=0123456789ABCDEF\n"u8));
        Assert.Throws<MalformedFileException>(() => LauncherSettings.Parse("pictures_for=abc\n"u8));
        // round LC1: Play asks to sign in unless the player said not to; written only then
        Assert.True(LauncherSettings.Parse("check_updates=1\n"u8).AskSignIn);
        Assert.DoesNotContain("ask_sign_in", Encoding.UTF8.GetString(s.Format()), StringComparison.Ordinal);
        s = s with { AskSignIn = false };
        Assert.Contains("\nask_sign_in=0\n", Encoding.UTF8.GetString(s.Format()));
        Assert.Equal(s, LauncherSettings.Parse(s.Format()));
        Assert.Throws<MalformedFileException>(() => LauncherSettings.Parse("ask_sign_in=no\n"u8));
    }
}
