// Round L1c1 (DESIGN.md 2.2, 8.3 test 4): the release manifest and its envelope on the shared vectors that
// tools/pc/release_manifest.py passes too (launcher/tests/vectors/release/; `release_manifest.py vectors DIR --run`),
// the canonical form, the seq rule with the first install's floor, and release.txt as release.sh writes it.
using System.Security.Cryptography;
using System.Text;
using SSX3Plus.Core;

namespace SSX3Plus.Tests;

public sealed class ManifestTests
{
    // 0.7.3's converter version (tools/tracks/convert_pack.py --version: 64 hex digits)
    const string Conv = "4e6e217ebe42cc1f0c879ff0b97fdb077fbf51cd1d77a8c6536b88905d056b9b";

    static readonly string Dir = Path.Combine(AppContext.BaseDirectory, "release_vectors");

    static byte[] Vec(string name) => File.ReadAllBytes(Path.Combine(Dir, name));

    static TrustedKey Key(string n, KeyRole role) =>
        TrustedKey.FromPem(role, File.ReadAllText(Path.Combine(Dir, $"test_key_{n}.pub.pem")));

    static readonly TrustedKey[] Trusted = [Key("a", KeyRole.Release), Key("b", KeyRole.Backup)];

    static IEnumerable<string[]> Lines(string file) =>
        File.ReadAllLines(Path.Combine(Dir, file), Encoding.UTF8).Where(l => l.Length > 0 && l[0] != '#')
            .Select(l => l.Split('\t'));

    static string Outcome(Func<string> f)
    {
        try {
            return f();
        } catch (ManifestRefusedException e) {
            return "refused:" + e.Code.ToString().ToLowerInvariant();
        }
    }

    [Fact]
    public void TheSharedCasesPass()
    {
        int n = 0;
        foreach (var c in Lines("cases.txt")) {
            var got = Outcome(() => "ok:" + ManifestVerifier.Open(Vec(c[0]), Trusted, c[1]).SignedBy.ToString()
                                                                                            .ToLowerInvariant());
            Assert.True(got == c[2], $"{c[0]} ({c[3]}): {got}, not {c[2]}");
            n++;
        }
        Assert.True(n >= 39, $"only {n} cases");
    }

    [Fact]
    public void TheSharedSeqCasesPass()
    {
        int n = 0;
        foreach (var c in Lines("seq_cases.txt")) {
            SeqFloor? floor = c[0] == "-" ? null : SeqFloor.Of(ManifestVerifier.Open(Vec(c[0]), Trusted, "alpha"));
            var cand = ManifestVerifier.Open(Vec(c[1]), Trusted, "alpha");
            var got = Outcome(() => SeqRule.Check(floor, cand).ToString().ToLowerInvariant());
            Assert.True(got == c[2], $"{c[0]} -> {c[1]}: {got}, not {c[2]}");
            n++;
        }
        Assert.Equal(6, n);
    }

    [Fact]
    public void TheFirstInstallSeedsTheFloor()
    {
        // the first-install zip's envelope (seq 7) verified at the first start: an older signed release served
        // afterwards (seq 6) is refused although state.txt did not exist before
        var zipped = ManifestVerifier.Open(Vec("seq7.txt"), Trusted, "alpha");
        var floor = SeqFloor.Of(zipped);
        var older = ManifestVerifier.Open(Vec("seq6.txt"), Trusted, "alpha");
        Assert.Equal(RefusalCode.Seq, Assert.Throws<ManifestRefusedException>(() => SeqRule.Check(floor, older)).Code);
        Assert.Equal(SeqOutcome.Same, SeqRule.Check(floor, ManifestVerifier.Open(Vec("seq7.txt"), Trusted, "alpha")));
        Assert.Equal(SeqOutcome.Newer, SeqRule.Check(floor, ManifestVerifier.Open(Vec("seq8.txt"), Trusted, "alpha")));
        // the floor goes into state.txt as the launcher writes it, and reads back
        var st = new InstallState(zipped.Manifest.Channel, zipped.Manifest.Seq, zipped.Manifest.Game.Id,
                                  zipped.Manifest.Launcher.Version);
        Assert.Equal(st, InstallState.Parse(st.Format()));
    }

    [Fact]
    public void TheManifestReadsAsWritten()
    {
        var bytes = Vec("ok_release.manifest.json");
        var m = ReleaseManifest.Parse(bytes, "alpha");
        Assert.Equal(7, m.Seq);
        Assert.Equal("0.8.0-alpha+3f2a91c0", m.Game.Id);
        Assert.Equal("ssx3-game-0.8.0-alpha+3f2a91c0.zip", m.Game.Zip.Name);
        Assert.Equal(7627264, m.Game.Files["ssx3.exe"].Size);
        Assert.Contains("C:\\ in a note", m.Game.Notes);
        Assert.Equal("1.0.0", m.Launcher.Min);
        Assert.Null(m.MovedTo);
        Assert.Equal(bytes, Envelope.Parse(Vec("ok_release.txt")).Manifest);
    }

    [Fact]
    public void ACanonicalManifestIsItsOwnFormOnly()
    {
        var bytes = Vec("ok_release.manifest.json");
        Assert.Equal((byte)'\n', bytes[^1]);
        Assert.StartsWith("{\n \"channel\": \"alpha\",\n \"format\": 1,\n \"game\": {\n  \"converter\"",
                          Encoding.ASCII.GetString(bytes));
        foreach (var (from, to) in new[] { ("\n \"seq\": 7", "\n \"seq\":  7"), ("\"seq\": 7\n", "\"seq\": 07\n"),
                                           ("\"alpha\"", "\"\\u0061lpha\""), ("\n}\n", "\n}"), ("\n}\n", "\n}\n\n"),
                                           ("/news/", "\\/news\\/") }) {
            var text = Encoding.ASCII.GetString(bytes);
            Assert.Contains(from, text);
            var e = Assert.Throws<ManifestRefusedException>(() =>
                ReleaseManifest.Parse(Encoding.ASCII.GetBytes(text.Replace(from, to))));
            Assert.Equal(RefusalCode.Canonical, e.Code);
        }
    }

    [Fact]
    public void TheEnvelopeRoundTrips()
    {
        var (man, sig) = Envelope.Parse(Vec("ok_release.txt"));
        Assert.Equal(Vec("ok_release.txt"), Envelope.Format(man, sig));
        // no length check on the DER signature (R-8): a short one is a signature question, not the envelope's
        var shortSig = Envelope.Format(man, sig[..60]);
        Assert.Equal(RefusalCode.Signature, Assert.Throws<ManifestRefusedException>(() =>
            ManifestVerifier.Open(shortSig, Trusted, "alpha")).Code);
    }

    [Fact]
    public void AKeyMadeHereSignsWhatTheReaderTakes()
    {
        // the round trip with a key of this process (nothing kept): the writer's bytes, a .NET signature, the envelope
        using var k = ECDsa.Create(ECCurve.NamedCurves.nistP256);
        var trusted = new[] { TrustedKey.FromPem(KeyRole.Release, k.ExportSubjectPublicKeyInfoPem()) };
        var man = Vec("ok_release.manifest.json");
        var sig = k.SignData(man, HashAlgorithmName.SHA256, DSASignatureFormat.Rfc3279DerSequence);
        var env = Envelope.Format(man, sig);
        Assert.Equal(KeyRole.Release, ManifestVerifier.Open(env, trusted, "alpha").SignedBy);
        Assert.Equal(RefusalCode.Signature,
                     Assert.Throws<ManifestRefusedException>(() => ManifestVerifier.Open(env, Trusted, "alpha")).Code);
        using var p384 = ECDsa.Create(ECCurve.NamedCurves.nistP384);
        var pem384 = p384.ExportSubjectPublicKeyInfoPem();
        Assert.Throws<ArgumentException>(() => TrustedKey.FromPem(KeyRole.Release, pem384));
    }

    [Theory]
    [InlineData("ssx3.exe", true)]
    [InlineData("converter/python/python312.zip", true)]
    [InlineData("launcher/licenses/SDL3_zlib.txt", true)]
    [InlineData("COM10.txt", true)]
    [InlineData("../x", false)]
    [InlineData("./x", false)]
    [InlineData("a/../x", false)]
    [InlineData("/x", false)]
    [InlineData("C:x", false)]
    [InlineData("x:stream", false)]
    [InlineData("a\\b", false)]
    [InlineData("a/b.", false)]
    [InlineData("a /b", false)]
    [InlineData("con", false)]
    [InlineData("LPT1.log", false)]
    [InlineData("conout$", false)]
    [InlineData("a\tb", false)]
    [InlineData("caf\u00e9", false)]
    [InlineData("", false)]
    public void PathRules(string path, bool ok)
    {
        if (ok)
            ManifestPaths.Check(path);
        else
            Assert.Equal(RefusalCode.Path,
                         Assert.Throws<ManifestRefusedException>(() => ManifestPaths.Check(path)).Code);
    }

    [Fact]
    public void PathsTogether()
    {
        ManifestPaths.CheckAll(["a/b", "a/c", "A/d"]);      // one folder, spelled two ways: fine
        Assert.Throws<ManifestRefusedException>(() => ManifestPaths.CheckAll(["SDL3.dll", "sdl3.DLL"]));
        Assert.Throws<ManifestRefusedException>(() => ManifestPaths.CheckAll(["prompts", "Prompts/a.png"]));
        Assert.Throws<ManifestRefusedException>(() => ManifestPaths.CheckAll([new string('a', 241)]));
    }

    [Fact]
    public void ReleaseTxtAsReleaseShWritesIt()
    {
        var r = ReleaseInfo.Parse(Vec("release_txt.txt"));
        Assert.Equal(new ReleaseInfo("0.8.0-alpha+3f2a91c0", "ALPHA 0.8.0 (3f2a91c0)", Conv), r);
        Assert.Equal(Vec("release_txt.txt"), r.Format());
    }

    [Fact]
    public void Versions()
    {
        Assert.True(ReleaseManifest.CompareVersions("1.0.0", "1.0.10") < 0);
        Assert.True(ReleaseManifest.CompareVersions("2.0.0", "1.9.9") > 0);
        Assert.Equal(0, ReleaseManifest.CompareVersions("1.2.3", "1.2.3"));
        Assert.False(ReleaseManifest.IsGameId("0.8.0-alpha+3f2a91c0\n"));
        Assert.True(ReleaseManifest.IsGameId("0.8.0-alpha+3f2a91c0"));
    }
}
