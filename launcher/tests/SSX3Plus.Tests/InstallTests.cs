// DESIGN.md 8.2 test 1: the install id from a path; the per-install lock and running.txt; what the home screen reads.
using System.Security.Cryptography;
using System.Text;
using SSX3Plus.Core;

namespace SSX3Plus.Tests;

public sealed class InstallTests : IDisposable
{
    // 0.7.3's converter version (tools/tracks/convert_pack.py --version: 64 hex digits)
    const string Conv = "4e6e217ebe42cc1f0c879ff0b97fdb077fbf51cd1d77a8c6536b88905d056b9b";

    readonly string _dir = Directory.CreateTempSubdirectory("ssx3plus-install-").FullName;

    public void Dispose() => Directory.Delete(_dir, true);

    [Fact]
    public void TheInstallIdIsTheFirst16HexOfThePathsSha256()
    {
        var want = Convert.ToHexStringLower(SHA256.HashData(Encoding.UTF8.GetBytes(@"c:\games\ssx3")))[..16];
        Assert.Equal(want, InstallLayout.InstallIdOf(@"C:\Games\SSX3", windows: true));
        Assert.Equal(want, InstallLayout.InstallIdOf(@"c:/games/SSX3/", windows: true));
        Assert.Equal(want, InstallLayout.InstallIdOf(@"C:\GAMES\ssx3\\", windows: true));
        Assert.NotEqual(want, InstallLayout.InstallIdOf(@"C:\Games\SSX3 (2)", windows: true));
        Assert.Equal("5a4a0d0cf1e1e2a3".Length, want.Length);
        var lin = Convert.ToHexStringLower(SHA256.HashData(Encoding.UTF8.GetBytes("/home/a/SSX3")))[..16];
        Assert.Equal(lin, InstallLayout.InstallIdOf("/home/a/SSX3/", windows: false));
        Assert.NotEqual(lin, InstallLayout.InstallIdOf("/home/a/ssx3", windows: false));   // Linux: case counts
        Assert.Equal(InstallLayout.InstallIdOf(@"C:\", windows: true),
                     InstallLayout.InstallIdOf(@"c:\", windows: true));                 // a drive's root keeps its \
    }

    [Fact]
    public void TheLockIsHeldAloneAndNeverDeleted()
    {
        var path = Path.Combine(_dir, "launcher", "launcher.lock");
        using (var first = InstallLock.TryAcquire(path, TimeSpan.Zero)) {
            Assert.NotNull(first);
            var t0 = DateTime.UtcNow;
            Assert.Null(InstallLock.TryAcquire(path, TimeSpan.FromMilliseconds(300)));
            Assert.True(DateTime.UtcNow - t0 >= TimeSpan.FromMilliseconds(250));          // it retried
        }
        Assert.True(File.Exists(path));
        using var again = InstallLock.TryAcquire(path, TimeSpan.Zero);
        Assert.NotNull(again);
        var other = Path.Combine(_dir, "other", "launcher", "launcher.lock");             // a second install
        using var second = InstallLock.TryAcquire(other, TimeSpan.Zero);
        Assert.NotNull(second);
    }

    [Fact]
    public void RunningTxtTellsAnUncleanExit()
    {
        var path = Path.Combine(_dir, "launcher", "running.txt");
        Assert.False(RunningMarker.Begin(path, DateTime.Now));
        Assert.Contains($"pid={Environment.ProcessId}", File.ReadAllText(path));
        Assert.True(RunningMarker.Begin(path, DateTime.Now));    // left behind: an unclean exit
        RunningMarker.End(path);
        Assert.False(File.Exists(path));
        Assert.False(RunningMarker.Begin(path, DateTime.Now));
    }

    [Fact]
    public void TheHomeScreenReadsStateReleaseAndTheExe()
    {
        var layout = new InstallLayout(_dir, Path.Combine(_dir, "roaming"), Path.Combine(_dir, "local"));
        Assert.Equal(InstallStatus.NotInstalled, Installed.Read(layout).Status);
        Directory.CreateDirectory(layout.LauncherDir);
        File.WriteAllText(layout.StatePath, "garbage");
        Assert.Equal(InstallStatus.StateMalformed, Installed.Read(layout).Status);
        const string id = "0.8.0-alpha+3f2a91c0";
        new InstallState("alpha", 3, id, "1.0.0").Write(layout.StatePath);
        Assert.Equal(InstallStatus.GameMissing, Installed.Read(layout).Status);
        Directory.CreateDirectory(layout.GameDir(id));
        File.WriteAllText(layout.GameExe(id), "MZ");
        Assert.Equal(InstallStatus.ReleaseMalformed, Installed.Read(layout).Status);
        new ReleaseInfo("0.7.3-alpha+d09e13c7", "ALPHA 0.7.3 (d09e13c7)", Conv)
            .Write(layout.ReleasePath(id));
        Assert.Contains("names 0.7.3-alpha+d09e13c7", Installed.Read(layout).Problem);
        new ReleaseInfo(id, "ALPHA 0.8.0 (3f2a91c0)", Conv).Write(layout.ReleasePath(id));
        var ok = Installed.Read(layout);
        Assert.Equal(InstallStatus.Ready, ok.Status);
        Assert.Equal("ALPHA 0.8.0 (3f2a91c0)", ok.Label);
        Assert.Equal(Path.Combine(_dir, "game", id, "ssx3.exe"), ok.Exe);
        Assert.Equal(Path.Combine(_dir, "local", "logs"), layout.LogsDir);
        Assert.Equal(Path.Combine(_dir, "local", "crashes"), layout.CrashDir);
        Assert.Equal(Path.Combine(_dir, "roaming", "launcher", "launcher.ini"), layout.SettingsPath);
    }
}
