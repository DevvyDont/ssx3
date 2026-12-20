// Round L1c2: the update chain's test fixture: an install folder in a temporary directory, keys made in this
// process (nothing kept), releases built here as release.sh builds them (the zips' one top folder, the canonical
// manifest, the envelope), a stand-in update source (cuts, ignored ranges, a wrong zip) and a stand-in handover.
using System.IO.Compression;
using System.Security.Cryptography;
using System.Text;
using SSX3Plus.Core;

namespace SSX3Plus.Tests;

/// <summary>A test's simulated kill: thrown at a named step, nothing after it runs.</summary>
public sealed class Killed(string step) : Exception("killed at " + step);

/// <summary>A release made here: its envelope and its two zips.</summary>
sealed record TestRelease(long Seq, string GameId, string Launcher, byte[] Envelope, byte[] GameZip,
                                 byte[] LauncherZip, Dictionary<string, byte[]> GameFiles,
                                 Dictionary<string, byte[]> LauncherFiles)
{
    public string GameZipName => $"ssx3-game-{GameId}.zip";
    public string LauncherZipName => $"ssx3-launcher-{Launcher}.zip";

    /// <summary>The first-install zip (DESIGN.md 2.3): the launcher's files at the root, launcher/manifest.txt,
    /// README.txt and game/&lt;id&gt;/.</summary>
    public byte[] FirstInstallZip(Action<ZipArchive>? extra = null)
    {
        var top = $"ssx3-{GameId}/";
        var m = new Dictionary<string, byte[]>(StringComparer.Ordinal);
        foreach (var (p, b) in LauncherFiles)
            m[top + p] = b;
        foreach (var (p, b) in GameFiles)
            m[$"{top}game/{GameId}/{p}"] = b;
        m[top + "launcher/manifest.txt"] = Envelope;
        m[top + "README.txt"] = "readme\n"u8.ToArray();
        return UpdateFixture.Zip(m, extra);
    }
}

sealed class UpdateFixture : IDisposable
{
    public const string Conv = "4e6e217ebe42cc1f0c879ff0b97fdb077fbf51cd1d77a8c6536b88905d056b9b";
    public readonly string Dir = Directory.CreateTempSubdirectory("ssx3plus-upd-").FullName;
    public readonly ECDsa ReleaseKey = ECDsa.Create(ECCurve.NamedCurves.nistP256);
    public readonly ECDsa BackupKey = ECDsa.Create(ECCurve.NamedCurves.nistP256);
    public readonly List<string> Log = [];
    public InstallLayout L { get; }
    public IReadOnlyList<TrustedKey> Keys { get; }

    public UpdateFixture()
    {
        L = new InstallLayout(Path.Combine(Dir, "install"), Path.Combine(Dir, "roaming"), Path.Combine(Dir, "local"));
        Directory.CreateDirectory(L.LauncherDir);
        Keys = [TrustedKey.FromPem(KeyRole.Release, ReleaseKey.ExportSubjectPublicKeyInfoPem()),
                TrustedKey.FromPem(KeyRole.Backup, BackupKey.ExportSubjectPublicKeyInfoPem())];
        AtomicFile.Tries = 3;
        AtomicFile.Pause = TimeSpan.FromMilliseconds(10);
    }

    public void Dispose()
    {
        UpdateFiles.WrapWrite = null;
        ReleaseKey.Dispose();
        BackupKey.Dispose();
        try {
            Directory.Delete(Dir, true);
        } catch (IOException) {
        }
    }

    /// <summary>An updater for this install as launcher <paramref name="version"/>; <paramref name="killAt"/> throws
    /// <see cref="Killed"/> at that step.</summary>
    public Updater Updater(string version = "1.0.0", string? killAt = null) =>
        new(L, Keys, version, Log.Add) { Fault = killAt is null ? null : s => { if (s == killAt) throw new Killed(s); } };

    public SelfUpdater Self(Updater u, string? killAt = null) =>
        new(u, Log.Add) { Fault = u.Fault ?? (killAt is null ? null : s => { if (s == killAt) throw new Killed(s); }),
                          ProcessPath = () => L.ExePath };

    public static Dictionary<string, byte[]> Game(string tag) => new(StringComparer.Ordinal) {
        ["ssx3.exe"] = Encoding.ASCII.GetBytes("MZ game exe " + tag + new string('x', 3000)),
        ["SDL3.dll"] = Encoding.ASCII.GetBytes("MZ sdl3 i686 (the same in every release)"),
        ["release.txt"] = Encoding.ASCII.GetBytes($"id={tag}\n"),
        ["converter/python/python312.zip"] = Enumerable.Range(0, 70000).Select(i => (byte)(i * 7)).ToArray(),
        ["prompts/a.png"] = Encoding.ASCII.GetBytes("png " + tag),
    };

    public static Dictionary<string, byte[]> Launcher(string version) => new(StringComparer.Ordinal) {
        // round LT: the folder publish's shape: the root's apphost and launcher/bin/ (the app, its natives)
        ["SSX3Plus.exe"] = Encoding.ASCII.GetBytes("MZ launcher " + version + new string('y', 5000)),
        ["launcher/bin/SSX3Plus.exe"] = Encoding.ASCII.GetBytes("MZ apphost " + version),
        ["launcher/bin/SSX3Plus.dll"] = Encoding.ASCII.GetBytes("MZ app " + version),
        ["launcher/bin/coreclr.dll"] = Encoding.ASCII.GetBytes("MZ coreclr (the same in every release)"),
        ["launcher/bin/SDL3.dll"] = Encoding.ASCII.GetBytes("MZ sdl3 x86-64"),
        ["launcher/bin/libSkiaSharp.dll"] = Encoding.ASCII.GetBytes("skia " + version),
        ["launcher/licenses/README.txt"] = Encoding.ASCII.GetBytes("licences"),
    };

    public static byte[] Zip(Dictionary<string, byte[]> members, Action<ZipArchive>? extra = null)
    {
        var ms = new MemoryStream();
        using (var z = new ZipArchive(ms, ZipArchiveMode.Create, true)) {
            foreach (var (name, data) in members.OrderBy(m => m.Key, StringComparer.Ordinal)) {
                var e = z.CreateEntry(name, CompressionLevel.Optimal);
                using var s = e.Open();
                s.Write(data);
            }
            extra?.Invoke(z);
        }
        return ms.ToArray();
    }

    static string Hex(byte[] b) => Convert.ToHexStringLower(SHA256.HashData(b));

    static JObj Files(Dictionary<string, byte[]> f) => new(f.Select(kv => new KeyValuePair<string, JNode>(kv.Key,
        new JObj([new("sha256", new JStr(Hex(kv.Value))), new("size", new JInt(kv.Value.Length))]))).ToList());

    static JObj ZipRefOf(string name, byte[] z) =>
        new([new("name", new JStr(name)), new("sha256", new JStr(Hex(z))), new("size", new JInt(z.Length))]);

    /// <summary>A release signed by the release key (or the backup key), as release.sh and sign_release.sh make
    /// it.</summary>
    public TestRelease Release(long seq, string gameId, string launcher, Dictionary<string, byte[]>? game = null,
                               Dictionary<string, byte[]>? lfiles = null, bool backup = false, string channel = "alpha",
                               Func<JObj, JObj>? edit = null)
    {
        game ??= Game(gameId);
        lfiles ??= Launcher(launcher);
        var gz = Zip(game.ToDictionary(kv => $"ssx3-game-{gameId}/" + kv.Key, kv => kv.Value));
        var lz = Zip(lfiles.ToDictionary(kv => $"ssx3-launcher-{launcher}/" + kv.Key, kv => kv.Value));
        var m = new JObj([
            new("channel", new JStr(channel)), new("format", new JInt(ReleaseManifest.KnownFormat)),
            new("game", new JObj([new("converter", new JStr(Conv)), new("files", Files(game)), new("id", new JStr(gameId)),
                                  new("label", new JStr("ALPHA " + gameId)), new("notes", new JStr("notes")),
                                  new("notes_url", new JNull()), new("zip", ZipRefOf($"ssx3-game-{gameId}.zip", gz))])),
            new("issued", new JStr("2026-12-14T12:00:00Z")),
            new("launcher", new JObj([new("files", Files(lfiles)), new("min", new JStr(launcher)),
                                      new("version", new JStr(launcher)),
                                      new("zip", ZipRefOf($"ssx3-launcher-{launcher}.zip", lz))])),
            new("moved_to", new JNull()), new("seq", new JInt(seq))]);
        if (edit is not null)
            m = edit(m);
        var bytes = Json.Canonical(m);
        var sig = (backup ? BackupKey : ReleaseKey).SignData(bytes, HashAlgorithmName.SHA256,
                                                              DSASignatureFormat.Rfc3279DerSequence);
        return new TestRelease(seq, gameId, launcher, Envelope.Format(bytes, sig), gz, lz, game, lfiles);
    }

    /// <summary>The install as the first-install zip leaves it once unzipped (state.txt not yet written: the first
    /// start seeds it).</summary>
    public void Unzipped(TestRelease r)
    {
        foreach (var (p, b) in r.LauncherFiles)
            Write(Path.Combine(L.Root, p), b);
        foreach (var (p, b) in r.GameFiles)
            Write(Path.Combine(L.GameDir(r.GameId), p), b);
        Write(L.ManifestPath, r.Envelope);
    }

    /// <summary>An installed release (seeded by a first start).</summary>
    public Updater Installed(TestRelease r, string version = "1.0.0")
    {
        Unzipped(r);
        var u = Updater(version);
        var rep = u.Start(false);
        Assert.Empty(rep.Problems);
        Assert.Equal(r.GameId, u.State!.Game);
        return u;
    }

    public static void Write(string path, byte[] b)
    {
        Directory.CreateDirectory(Path.GetDirectoryName(path)!);
        File.WriteAllBytes(path, b);
    }

    public string SaveZip(string name, byte[] zip)
    {
        var p = Path.Combine(Dir, name);
        File.WriteAllBytes(p, zip);
        return p;
    }
}

/// <summary>The update source's stand-in: the envelope and zips by name; a cut after some bytes for the first
/// requests; ranges honoured unless told not to.</summary>
sealed class FakeSource(byte[] envelope, Dictionary<string, byte[]> zips) : IUpdateSource
{
    public byte[] EnvelopeBytes = envelope;
    public int CutAfter = -1, Cuts;
    public bool IgnoreRange;
    public readonly List<long> Requests = [];
    public string Describe => "fake";

    public static FakeSource Of(TestRelease r) => new(r.Envelope, new() {
        [r.GameZipName] = r.GameZip, [r.LauncherZipName] = r.LauncherZip });

    public Task<byte[]> EnvelopeAsync(CancellationToken ct) => Task.FromResult(EnvelopeBytes);

    public Task<(Stream Body, bool Resumed)> OpenZipAsync(string name, long from, CancellationToken ct)
    {
        Requests.Add(from);
        if (!zips.TryGetValue(name, out var z))
            throw new UpdateException(UpdateError.NotFound, name);
        if (IgnoreRange)
            from = 0;
        var rest = z.AsMemory((int)from).ToArray();
        Stream s = new MemoryStream(rest);
        if (Cuts > 0 && CutAfter >= 0) {
            Cuts--;
            s = new CutStream(rest, CutAfter);
        }
        return Task.FromResult((s, from > 0));
    }

    sealed class CutStream(byte[] data, int after) : MemoryStream(data)
    {
        public override int Read(byte[] buffer, int offset, int count)
        {
            if (Position >= after)
                throw new IOException("the connection was reset (a test's cut)");
            return base.Read(buffer, offset, (int)Math.Min(count, after - Position));
        }

        public override ValueTask<int> ReadAsync(Memory<byte> buffer, CancellationToken ct = default)
        {
            if (Position >= after)
                throw new IOException("the connection was reset (a test's cut)");
            return base.ReadAsync(buffer[..(int)Math.Min(buffer.Length, after - Position)], ct);
        }
    }
}

/// <summary>The handover's stand-in: what the new process does.</summary>
sealed class FakeHandover(Func<int, HandoverResult> run) : IHandover
{
    public HandoverResult Run(string exe, int n, TimeSpan timeout) => run(n);
}

/// <summary>A stream that fails with ERROR_DISK_FULL after some bytes (the disk-full stand-in).</summary>
sealed class FullDisk(Stream inner, long room) : Stream
{
    long _written;
    public override bool CanRead => false;
    public override bool CanSeek => false;
    public override bool CanWrite => true;
    public override long Length => inner.Length;
    public override long Position { get => inner.Position; set => inner.Position = value; }
    public override void Flush() => inner.Flush();
    public override int Read(byte[] buffer, int offset, int count) => throw new NotSupportedException();
    public override long Seek(long offset, SeekOrigin origin) => throw new NotSupportedException();
    public override void SetLength(long value) => inner.SetLength(value);
    public override void Write(byte[] buffer, int offset, int count)
    {
        if (_written + count > room)
            throw new IOException("There is not enough space on the disk.", unchecked((int)0x80070070));
        _written += count;
        inner.Write(buffer, offset, count);
    }
}
