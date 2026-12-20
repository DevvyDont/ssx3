// The move from a tester's 0.7.x folder (DESIGN.md 3.2, round L1f). Data never moves: settings, saves, the sign-in
// and disc.ini stay in %APPDATA%\SSX3, the Track Packs and logs in %LOCALAPPDATA%\SSX3, and the new game reads them.
// Program files: the first launcher release is a new folder. Unzipped over a 0.7.x folder (0.7.x's README said to
// unzip each new zip over the old folder), the old game's files stay at the root beside the launcher's: found by
// ssx3.exe at the root (R-22: README.txt is the new one now), offered for deletion with the reason (to 1.1.2 the root
// SDL3.dll was the launcher's x86-64 one, so the old i686 ssx3.exe no longer started there; since 1.2.0 the launcher's
// files are in launcher\bin\ and a root SDL3.dll is left alone, unused: .NET probes the app's folder first). Unzipped
// elsewhere, the old folder is left alone: the first start says it can be deleted (only when %APPDATA%\SSX3 shows an
// earlier game was played).
namespace SSX3Plus.Core;

/// <summary>A 0.7.x game's files at an install's root, and an earlier game's data.</summary>
public static class OldGame
{
    /// <summary>The files 0.7.x's zip put at its root that no launcher install has there (README.txt is the
    /// launcher's now, SDL3.dll was to 1.1.2; crash reports and anything else the player put there are left
    /// alone).</summary>
    public static readonly IReadOnlyList<string> Files = ["ssx3.exe", "SOURCE_OFFER.txt"];

    /// <summary>The folders 0.7.x's zip put at its root (the launcher's own licences are in
    /// launcher\licenses\).</summary>
    public static readonly IReadOnlyList<string> Folders = ["prompts", "converter", "licenses"];

    /// <summary>The old game's files and folders at <paramref name="l"/>'s root, as relative names (folders with a
    /// trailing separator): none unless ssx3.exe is there.</summary>
    public static IReadOnlyList<string> Find(InstallLayout l)
    {
        if (!File.Exists(Path.Combine(l.Root, "ssx3.exe")))
            return [];
        var found = new List<string>();
        foreach (var f in Files)
            if (File.Exists(Path.Combine(l.Root, f)))
                found.Add(f);
        foreach (var d in Folders)
            if (Directory.Exists(Path.Combine(l.Root, d)))
                found.Add(d + Path.DirectorySeparatorChar);
        return found;
    }

    /// <summary>Deletes what <see cref="Find"/> lists (ssx3.exe last: until it goes, the next start offers again).
    /// Returns what could not be deleted (an old game still running holds ssx3.exe; a file open elsewhere).</summary>
    public static IReadOnlyList<string> Delete(InstallLayout l, Action<string> log)
    {
        var left = new List<string>();
        var found = Find(l);
        foreach (var name in found.OrderBy(n => n == "ssx3.exe" ? 1 : 0)) {
            var path = Path.Combine(l.Root, name.TrimEnd(Path.DirectorySeparatorChar));
            try {
                if (name.EndsWith(Path.DirectorySeparatorChar))
                    DeleteTree(path);
                else
                    DeleteFile(path);
                log($"old game: deleted {name}");
            } catch (Exception e) when (e is IOException or UnauthorizedAccessException) {
                log($"old game: {name} not deleted: {e.GetType().Name}: {e.Message}");
                left.Add(name);
            }
        }
        return left;
    }

    /// <summary>An earlier game was played on this PC: %APPDATA%\SSX3 holds its settings, disc.ini or memory card
    /// (a fresh PC has none of them; the launcher's own launcher\ folder there doesn't count).</summary>
    public static bool HasEarlierData(InstallLayout l) =>
        File.Exists(Path.Combine(l.Roaming, "settings.ini")) || File.Exists(Path.Combine(l.Roaming, "disc.ini"))
        || Directory.Exists(Path.Combine(l.Roaming, "mc0"));

    static void DeleteFile(string path)
    {
        var fi = new FileInfo(path);
        if (fi.Exists && fi.IsReadOnly)
            fi.IsReadOnly = false;
        Retry(() => File.Delete(path));
    }

    // Files first (read-only ones made writable), then the folders deepest first; a link is removed, never followed.
    static void DeleteTree(string path)
    {
        var top = new DirectoryInfo(path);
        if (top.LinkTarget is not null) {
            Retry(() => top.Delete());
            return;
        }
        foreach (var e in top.EnumerateFileSystemInfos()) {
            if (e is DirectoryInfo d && d.LinkTarget is null)
                DeleteTree(d.FullName);
            else if (e is DirectoryInfo link)
                Retry(() => link.Delete());
            else
                DeleteFile(e.FullName);
        }
        Retry(() => top.Delete());
    }

    // A virus scanner or the indexer may hold a file for a moment after it was read (UpdateFiles' rule).
    static void Retry(Action a)
    {
        for (int k = 0; ; k++) {
            try {
                a();
                return;
            } catch (Exception e) when (k < 4 && e is IOException or UnauthorizedAccessException) {
                Thread.Sleep(250);
            }
        }
    }
}
