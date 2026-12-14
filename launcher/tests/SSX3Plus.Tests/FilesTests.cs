// DESIGN.md 8.2 test 1: state.txt, release.txt and launcher.ini read and written (atomically) and refused when
// malformed.
using System.Text;
using SSX3Plus.Core;

namespace SSX3Plus.Tests;

public sealed class FilesTests : IDisposable
{
    // 0.7.3's converter version (tools/tracks/convert_pack.py --version: 64 hex digits)
    const string Conv = "4e6e217ebe42cc1f0c879ff0b97fdb077fbf51cd1d77a8c6536b88905d056b9b";

    readonly string _dir = Directory.CreateTempSubdirectory("ssx3plus-files-").FullName;

    public void Dispose() => Directory.Delete(_dir, true);

    static byte[] B(string s) => Encoding.UTF8.GetBytes(s);

    [Fact]
    public void StateRoundTripsAtomically()
    {
        var path = Path.Combine(_dir, "launcher", "state.txt");
        var st = new InstallState("alpha", 12, "0.8.0-alpha+3f2a91c0", "1.0.0");
        st.Write(path);
        Assert.Equal(st, InstallState.Read(path));
        Assert.False(File.Exists(path + ".tmp"));
        var next = st with { Seq = 13, Game = "0.8.1-alpha+00ff00ff" };
        next.Write(path);                           // replaces the old file
        Assert.Equal(next, InstallState.Read(path));
        Assert.StartsWith("# SSX3+ Launcher", File.ReadAllText(path));
        Assert.Null(InstallState.Read(Path.Combine(_dir, "missing.txt")));
    }

    [Theory]
    [InlineData("channel=alpha\nseq=1\ngame=0.8.0-alpha+3f2a91c0\n", "launcher is missing")]
    [InlineData("channel=alpha\nseq=1\ngame=0.8.0-alpha+3f2a91c0\nlauncher=1.0.0\nseq=2\n", "given twice")]
    [InlineData("channel=alpha\nseq 1\ngame=0.8.0-alpha+3f2a91c0\nlauncher=1.0.0\n", "no '='")]
    [InlineData("Channel=alpha\nseq=1\ngame=0.8.0-alpha+3f2a91c0\nlauncher=1.0.0\n", "not [a-z]")]
    [InlineData("channel=Alpha\nseq=1\ngame=0.8.0-alpha+3f2a91c0\nlauncher=1.0.0\n", "not a channel")]
    [InlineData("channel=alpha\nseq=-1\ngame=0.8.0-alpha+3f2a91c0\nlauncher=1.0.0\n", "not a number")]
    [InlineData("channel=alpha\nseq=01\ngame=0.8.0-alpha+3f2a91c0\nlauncher=1.0.0\n", "not a number")]
    [InlineData("channel=alpha\nseq=1\ngame=../x\nlauncher=1.0.0\n", "not a build id")]
    [InlineData("channel=alpha\nseq=1\ngame=0.8.0..x\nlauncher=1.0.0\n", "not a build id")]
    [InlineData("channel=alpha\nseq=1\ngame=con\nlauncher=1.0.0\n", "not a build id")]
    [InlineData("channel=alpha\nseq=1\ngame=COM1.x\nlauncher=1.0.0\n", "not a build id")]
    [InlineData("channel=alpha\nseq=1\ngame=a\\b\nlauncher=1.0.0\n", "not a build id")]
    [InlineData("channel=alpha\nseq=1\ngame=0.8.0-alpha+3f2a91c0\nlauncher=1.0\n", "not a version")]
    [InlineData("channel=alpha\nseq=1\ngame=0.8.0-alpha+3f2a91c0\nlauncher=1.0.0\x01\n", "control character")]
    public void MalformedStateIsRefused(string text, string why)
    {
        var e = Assert.Throws<MalformedFileException>(() => InstallState.Parse(B(text)));
        Assert.Contains(why, e.Message);
    }

    [Fact]
    public void StateToleratesCommentsCrlfBomAndUnknownKeys()
    {
        var st = InstallState.Parse(B("\uFEFF# a comment\r\n\r\nchannel = alpha\r\nseq=0\r\n"
                                      + "game=a1-579dd0a6-713e6c8d\r\nlauncher=1.0.0\r\n"
                                      + "newer_key=kept and ignored\r\n"));
        Assert.Equal(new InstallState("alpha", 0, "a1-579dd0a6-713e6c8d", "1.0.0"), st);
    }

    [Fact]
    public void OversizedOrNotUtf8FilesAreRefused()
    {
        Assert.Throws<MalformedFileException>(() => KeyValueText.Parse(new byte[KeyValueText.MaxBytes + 1]));
        Assert.Throws<MalformedFileException>(() => KeyValueText.Parse(new byte[] { 0x61, 0x3d, 0xff, 0xfe }));
        var big = Path.Combine(_dir, "big.txt");
        File.WriteAllBytes(big, new byte[KeyValueText.MaxBytes + 1]);
        Assert.Throws<MalformedFileException>(() => InstallState.Read(big));
    }

    [Fact]
    public void ReleaseRoundTripsAndIsChecked()
    {
        var path = Path.Combine(_dir, "game", "0.8.0-alpha+3f2a91c0", "release.txt");
        var r = new ReleaseInfo("0.8.0-alpha+3f2a91c0", "ALPHA 0.8.0 (3f2a91c0)", Conv);
        r.Write(path);
        Assert.Equal(r, ReleaseInfo.Read(path));
        Assert.Throws<MalformedFileException>(
            () => ReleaseInfo.Parse(B("id=x\nlabel=L\nconverter=4E6E217EBE42CC1F\n")));
        Assert.Throws<MalformedFileException>(() => ReleaseInfo.Parse(B("id=x\nlabel=\nconverter=" + Conv + "\n")));
        Assert.Throws<MalformedFileException>(() => ReleaseInfo.Parse(B("id=x\nlabel=" + new string('a', 65)
                                                                         + "\nconverter=" + Conv + "\n")));
        Assert.Throws<MalformedFileException>(() => ReleaseInfo.Parse(B("label=L\nconverter=" + Conv + "\n")));
        Assert.Throws<ArgumentException>(() => (r with { Id = "../x" }).Format());
    }

    [Fact]
    public void SettingsDefaultWhenMissingRoundTripAndRefuseBadValues()
    {
        var path = Path.Combine(_dir, "SSX3", "launcher", "launcher.ini");
        Assert.Equal(LauncherSettings.Default, LauncherSettings.Read(path));
        var s = new LauncherSettings(false, WhilePlaying.Minimize);
        s.Write(path);
        Assert.Equal(s, LauncherSettings.Read(path));
        Assert.Equal(LauncherSettings.Default with { CheckUpdates = false },
                     LauncherSettings.Parse(B("check_updates=0\n")));
        Assert.Throws<MalformedFileException>(() => LauncherSettings.Parse(B("check_updates=yes\n")));
        Assert.Throws<MalformedFileException>(() => LauncherSettings.Parse(B("while_playing=close\n")));
    }

    [Fact]
    public async Task AtomicWriteRetriesAHeldTargetThenSucceeds()
    {
        if (!OperatingSystem.IsWindows())
            return;                                 // Linux renames over an open file; the Windows tests cover it
        var path = Path.Combine(_dir, "held.txt");
        await File.WriteAllTextAsync(path, "old", TestContext.Current.CancellationToken);
        var held = new FileStream(path, FileMode.Open, FileAccess.Read, FileShare.Read);
        var release = Task.Run(async () => { await Task.Delay(700); held.Dispose(); },
                               TestContext.Current.CancellationToken);
        AtomicFile.Write(path, "new"u8);
        await release;
        Assert.Equal("new", await File.ReadAllTextAsync(path, TestContext.Current.CancellationToken));
    }
}
