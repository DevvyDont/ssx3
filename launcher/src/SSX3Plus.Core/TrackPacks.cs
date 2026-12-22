// Round L1B (DESIGN.md 1.2, 1.3): the Track Packs as the launcher sees them. Each pack is a folder of
// %LOCALAPPDATA%\SSX3\TrackPacks (TrackPacks\<pack>\: DATA\WORLDS\..., manifest.json; <pack>.log and <pack>.lock beside
// it) that tools/tracks/convert_pack.py fills from the player's own disc. Its state comes from manifest.json alone:
// the converter version that made it ("converter": the pack's only once every course carries it, fork issue #72)
// against the installed game's (release.txt's "converter", the manifest's game.converter: no Python started), and the
// courses missing. The writer's lock (TrackPacks\<pack>.lock, held alone for the whole conversion) keeps every reader
// (a game mounting the pack, the thumbnails' run) out; the game's readers keep the writer out (pc/tracks/packlock.cpp).
using System.Security.Cryptography;
using System.Text;
using System.Text.Json;

namespace SSX3Plus.Core;

/// <summary>A pack the converter makes (convert_pack.py's PACKS; pc/tracks/packman.cpp's kPacks). Its size and time are
/// for the screens (round LC1: measured with the songs, converter of 0.9.11).</summary>
public sealed record PackDef(string Id, string Name, string IniKey, string Serial, string SerialShown,
                             int Courses, int ApproxMb, int ApproxMinutes)
{
    public static readonly PackDef Tricky = new("tricky", "SSX Tricky", "tricky_path", "SLUS_203.26", "SLUS-20326",
                                                11, 800, 2);
    public static readonly PackDef Og = new("ssx", "SSX (2000)", "ssx_path", "SLUS_200.95", "SLUS-20095", 9, 470, 3);
    /// <summary>The packs in the launcher's order (the game's menu's tabs: Tricky first).</summary>
    public static readonly IReadOnlyList<PackDef> All = [Tricky, Og];

    public static PackDef? ById(string id) => All.FirstOrDefault(p => p.Id == id);

    /// <summary>The other pack (a disc of the other game picked for this one).</summary>
    public PackDef Other => this == Tricky ? Og : Tricky;
}

/// <summary>A pack's state on the screens.</summary>
public enum PackState
{
    /// <summary>No manifest: never converted, or removed.</summary>
    NotAdded,
    /// <summary>Every course in place, made by the installed converter.</summary>
    Ready,
    /// <summary>Some courses missing (a cancel or a failure), the rest current: "Add the rest".</summary>
    Partial,
    /// <summary>Made by another converter version: converted again in place.</summary>
    NeedsUpdate,
}

/// <summary>What a pack's manifest says, or that it has none.</summary>
public sealed record PackInfo(PackDef Pack, PackState State, int Have, int Missing, string Converter, long Bytes)
{
    /// <summary>The folder's size in MB, rounded.</summary>
    public long Megabytes => (Bytes + (1 << 19)) >> 20;

    /// <summary>Reads pack <paramref name="def"/>'s manifest in <paramref name="packsDir"/> against the installed
    /// converter <paramref name="converter"/>.</summary>
    public static PackInfo Read(string packsDir, PackDef def, string converter)
    {
        var dir = Path.Combine(packsDir, def.Id);
        byte[] bytes;
        try {
            bytes = File.ReadAllBytes(Path.Combine(dir, "manifest.json"));
        } catch (Exception e) when (e is FileNotFoundException or DirectoryNotFoundException) {
            return new(def, PackState.NotAdded, 0, def.Courses, "", 0);
        } catch (Exception e) when (e is IOException or UnauthorizedAccessException) {
            return new(def, PackState.NotAdded, 0, def.Courses, "", 0);         // being written: read again later
        }
        int have = 0, missing = 0;
        string conv = "";
        try {
            using var doc = JsonDocument.Parse(bytes);
            var root = doc.RootElement;
            if (root.ValueKind != JsonValueKind.Object || !root.TryGetProperty("format", out var f)
                || f.ValueKind != JsonValueKind.Number || f.GetInt32() != 1)
                return new(def, PackState.NotAdded, 0, def.Courses, "", 0);
            if (root.TryGetProperty("converter", out var c) && c.ValueKind == JsonValueKind.String)
                conv = c.GetString() ?? "";
            if (root.TryGetProperty("tracks", out var t) && t.ValueKind == JsonValueKind.Object)
                have = t.EnumerateObject().Count();
            if (root.TryGetProperty("missing", out var m) && m.ValueKind == JsonValueKind.Array)
                missing = m.GetArrayLength();
        } catch (JsonException) {
            return new(def, PackState.NotAdded, 0, def.Courses, "", 0);
        }
        long size = 0;
        try {
            var data = new DirectoryInfo(Path.Combine(dir, "DATA"));     // the courses and the songs (round MI2)
            if (data.Exists)
                size = data.EnumerateFiles("*", SearchOption.AllDirectories).Sum(fi => fi.Length);
        } catch (Exception e) when (e is IOException or UnauthorizedAccessException) {
        }
        var state = have == 0 ? PackState.NotAdded
            : conv != converter ? PackState.NeedsUpdate
            : missing > 0 || have < def.Courses ? PackState.Partial
            : PackState.Ready;
        return new(def, state, have, missing, conv, size);
    }
}

/// <summary>Round AV2 (docs/port/ANTIVIRUS.md; docs/tracks/THUMBNAILS.md 4): when the launcher runs the thumbnails'
/// run at its start. The game no longer starts that run itself, so the launcher runs it whenever a thumbnail may be
/// stale or missing: a thumbnail goes stale only with another game version (its cameras, the picture format) or another
/// conversion (the course's files: the manifest changes), and goes missing when a run was ended (Play) or failed, or a
/// file was deleted. The key covers all of that: the game's id, each pack's manifest (its SHA-256) and the courses with
/// no THUMBS\&lt;ENGINE&gt;.PNG and .TXT; launcher.ini's pictures_for keeps the key of the last run that ended with
/// every picture made (exit 0), so a course the game can't picture (none of the 20 today) doesn't start a run each
/// time.
/// Settings > Track Packs' Make now runs it whatever the key.</summary>
public static class PackPictures
{
    /// <summary>The key of the packs' pictures in <paramref name="packsDir"/> for game <paramref name="gameId"/>: 16
    /// hex digits; "" when no pack has a course.</summary>
    public static string Key(string packsDir, string gameId)
    {
        var text = new StringBuilder($"game {gameId}\n");
        bool any = false;
        foreach (var def in PackDef.All) {
            var dir = Path.Combine(packsDir, def.Id);
            byte[] bytes;
            try {
                bytes = File.ReadAllBytes(Path.Combine(dir, "manifest.json"));
            } catch (Exception e) when (e is IOException or UnauthorizedAccessException) {
                text.Append($"pack {def.Id} none\n");
                continue;
            }
            var engines = new List<string>();
            try {
                using var doc = JsonDocument.Parse(bytes);
                if (doc.RootElement.ValueKind == JsonValueKind.Object
                    && doc.RootElement.TryGetProperty("tracks", out var t) && t.ValueKind == JsonValueKind.Object)
                    engines.AddRange(t.EnumerateObject().Select(p => p.Name));
            } catch (JsonException) {
            }
            any |= engines.Count > 0;
            var lacking = engines.Where(e => !File.Exists(Path.Combine(dir, "THUMBS", e + ".PNG"))
                                             || !File.Exists(Path.Combine(dir, "THUMBS", e + ".TXT")))
                                 .Order(StringComparer.Ordinal);
            text.Append($"pack {def.Id} {Convert.ToHexStringLower(SHA256.HashData(bytes))}\n");
            text.Append($"lacking {string.Join(' ', lacking)}\n");
        }
        return any ? Convert.ToHexStringLower(SHA256.HashData(Encoding.UTF8.GetBytes(text.ToString())))[..16] : "";
    }
}

/// <summary>A pack's writer lock (DESIGN.md 1.3): TrackPacks\&lt;pack&gt;.lock held alone (FileShare.None; on Linux
/// .NET takes it as flock LOCK_EX) for a whole conversion or removal. Never deleted (R-18); not inheritable (.NET's
/// FileStream default), so the converter and the game never hold it.</summary>
public sealed class PackLock : IDisposable
{
    readonly FileStream _fs;

    PackLock(FileStream fs) => _fs = fs;

    public static string PathOf(string packsDir, PackDef def) => Path.Combine(packsDir, def.Id + ".lock");

    /// <summary>Takes the writer lock, tried every 100 ms for <paramref name="retryFor"/> (a scanner may hold the
    /// file; DESIGN.md asks 2 s); null while a reader (a game) or another writer holds it.</summary>
    public static PackLock? TryWrite(string packsDir, PackDef def, TimeSpan retryFor)
    {
        Directory.CreateDirectory(packsDir);
        var path = PathOf(packsDir, def);
        var until = DateTime.UtcNow + retryFor;
        while (true) {
            try {
                return new PackLock(new FileStream(path, FileMode.OpenOrCreate, FileAccess.ReadWrite, FileShare.None));
            } catch (IOException) when (DateTime.UtcNow < until) {
                Thread.Sleep(100);
            } catch (IOException) {
                return null;
            } catch (UnauthorizedAccessException) when (DateTime.UtcNow < until) {
                Thread.Sleep(100);
            } catch (UnauthorizedAccessException) {
                return null;
            }
        }
    }

    public void Dispose() => _fs.Dispose();
}
