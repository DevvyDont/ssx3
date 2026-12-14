// Round L1f (DESIGN.md 3.2): the move from a tester's 0.7.x folder. The old game's files at an install's root found
// by ssx3.exe there and deleted on the player's word, the launcher's own files untouched; an earlier game's data in
// %APPDATA%\SSX3 found for the first start's welcome notice; the first start seeding state.txt says so.
using SSX3Plus.Core;

namespace SSX3Plus.Tests;

public sealed class MigrationTests : IDisposable
{
    readonly string _dir = Directory.CreateTempSubdirectory("ssx3plus-migration-").FullName;
    readonly InstallLayout _l;

    public MigrationTests() =>
        _l = new InstallLayout(Path.Combine(_dir, "SSX3"), Path.Combine(_dir, "roaming"), Path.Combine(_dir, "local"));

    public void Dispose() => Directory.Delete(_dir, true);

    void Put(string rel, string text = "x")
    {
        var p = Path.Combine(_l.Root, rel);
        Directory.CreateDirectory(Path.GetDirectoryName(p)!);
        File.WriteAllText(p, text);
    }

    // a first-install zip unzipped over a 0.7.3 folder: the old game's members beside the launcher's
    void UnzippedOver073()
    {
        foreach (var f in new[] { "ssx3.exe", "SDL3.dll", "README.txt", "SOURCE_OFFER.txt", "prompts/xbox.png",
                                  "prompts/atlas.txt", "licenses/SDL3_zlib.txt", "converter/python/python.exe",
                                  "converter/tools/tracks/convert_pack.py", "ssx3.crash-20261213-101500.txt" })
            Put(f);
        foreach (var f in new[] { "SSX3Plus.exe", "av_libglesv2.dll", "libSkiaSharp.dll", "libHarfBuzzSharp.dll",
                                  "launcher/manifest.txt", "launcher/licenses/README.txt",
                                  "game/0.8.0-alpha+3f2a91c0/ssx3.exe", "game/0.8.0-alpha+3f2a91c0/SDL3.dll" })
            Put(f);
    }

    [Fact]
    public void NoOldGameInAFreshInstall()
    {
        Put("SSX3Plus.exe");
        Put("launcher/licenses/README.txt");
        Put("game/0.8.0-alpha+3f2a91c0/ssx3.exe");
        Assert.Empty(OldGame.Find(_l));
        Assert.Empty(OldGame.Delete(_l, _ => { }));
        Assert.True(File.Exists(Path.Combine(_l.Root, "game/0.8.0-alpha+3f2a91c0/ssx3.exe")));
    }

    [Fact]
    public void WithoutTheRootExeNothingIsOffered()
    {
        // prompts\ or licenses\ alone may be anything: ssx3.exe at the root is the sign (R-22)
        Put("SSX3Plus.exe");
        Put("prompts/a.png");
        Put("licenses/x.txt");
        Assert.Empty(OldGame.Find(_l));
    }

    [Fact]
    public void TheOldGamesFilesAreFoundAndDeletedTheLaunchersKept()
    {
        UnzippedOver073();
        var sep = Path.DirectorySeparatorChar;
        Assert.Equal(new[] { "ssx3.exe", "SOURCE_OFFER.txt", $"prompts{sep}", $"converter{sep}", $"licenses{sep}" },
                     OldGame.Find(_l));
        File.SetAttributes(Path.Combine(_l.Root, "prompts/atlas.txt"), FileAttributes.ReadOnly);
        var log = new List<string>();
        Assert.Empty(OldGame.Delete(_l, log.Add));
        Assert.Equal(5, log.Count(x => x.StartsWith("old game: deleted ", StringComparison.Ordinal)));
        Assert.EndsWith("deleted ssx3.exe", log[^1], StringComparison.Ordinal);    // the exe last
        Assert.Empty(OldGame.Find(_l));
        foreach (var gone in new[] { "ssx3.exe", "SOURCE_OFFER.txt", "prompts", "converter", "licenses" })
            Assert.False(Path.Exists(Path.Combine(_l.Root, gone)), gone);
        foreach (var kept in new[] { "SSX3Plus.exe", "SDL3.dll", "README.txt", "av_libglesv2.dll", "libSkiaSharp.dll",
                                     "libHarfBuzzSharp.dll", "launcher/manifest.txt", "launcher/licenses/README.txt",
                                     "game/0.8.0-alpha+3f2a91c0/ssx3.exe", "ssx3.crash-20261213-101500.txt" })
            Assert.True(File.Exists(Path.Combine(_l.Root, kept)), kept);
    }

    [Fact]
    public void ALinkInsideAnOldFolderIsRemovedNeverFollowed()
    {
        UnzippedOver073();
        var outside = Path.Combine(_dir, "outside");
        Directory.CreateDirectory(outside);
        File.WriteAllText(Path.Combine(outside, "keep.txt"), "mine");
        try {
            Directory.CreateSymbolicLink(Path.Combine(_l.Root, "converter", "elsewhere"), outside);
        } catch (Exception e) when (e is IOException or UnauthorizedAccessException) {
            Assert.Skip("symbolic links need a privilege here");
        }
        Assert.Empty(OldGame.Delete(_l, _ => { }));
        Assert.True(File.Exists(Path.Combine(outside, "keep.txt")));
        Assert.False(Directory.Exists(Path.Combine(_l.Root, "converter")));
    }

    [Fact]
    public void AnEarlierGamesDataIsItsSettingsDiscIniOrMemoryCard()
    {
        Assert.False(OldGame.HasEarlierData(_l));
        Directory.CreateDirectory(Path.Combine(_l.Roaming, "launcher"));      // the launcher's own folder: not it
        Assert.False(OldGame.HasEarlierData(_l));
        Directory.CreateDirectory(Path.Combine(_l.Roaming, "mc0"));
        Assert.True(OldGame.HasEarlierData(_l));
        Directory.Delete(Path.Combine(_l.Roaming, "mc0"));
        File.WriteAllText(Path.Combine(_l.Roaming, "disc.ini"), "iso_path = C:\\Games\\SSX3.iso\r\n");
        Assert.True(OldGame.HasEarlierData(_l));
        File.Delete(Path.Combine(_l.Roaming, "disc.ini"));
        File.WriteAllText(Path.Combine(_l.Roaming, "settings.ini"), "");
        Assert.True(OldGame.HasEarlierData(_l));
    }
}
