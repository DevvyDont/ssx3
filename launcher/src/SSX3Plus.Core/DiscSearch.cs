// Round L1B (DESIGN.md 1.2, R-19; docs/tracks/PACKAGING.md 5): the Track Packs' discs, found by the game's rules
// (pc/tracks/packman.cpp Search): the paths disc.ini remembers (tricky_path, ssx_path); else every file of 128 KB or
// more with an image extension (.iso .bin .cue .img, any case) in the SSX 3 image's folder and its direct subfolders
// (16 at most), each identified by its boot serial through the converter's --identify, never by its name. SSX Tricky
// must be a 2048-byte image (its importer reads only those). A picked or dropped file gets the menu's refusals in the
// menu's words (packman.cpp CheckDisc).
namespace SSX3Plus.Core;

/// <summary>Where a disc's path came from.</summary>
public enum DiscFrom { None, Remembered, FoundBeside, Picked }

/// <summary>One disc's outcome: its path (or none), where it came from, whether the remembered one is gone.</summary>
public sealed record DiscFound(string? Path, DiscFrom From, bool Gone, string? Problem = null);

/// <summary>The search.</summary>
public static class DiscSearch
{
    /// <summary>The smallest file looked at (64 sectors: the game's rule).</summary>
    public const long MinBytes = 64 * 2048;
    static readonly string[] Extensions = [".iso", ".bin", ".cue", ".img"];

    /// <summary>A disc image's file name.</summary>
    public static bool IsImageName(string name) =>
        Extensions.Any(e => name.EndsWith(e, StringComparison.OrdinalIgnoreCase));

    /// <summary>Whether <paramref name="id"/> is pack <paramref name="def"/>'s disc in a form its importer
    /// reads.</summary>
    public static bool Fits(PackDef def, DiscId id) =>
        id.Ok && id.Serial == def.Serial && (def != PackDef.Tricky || id.Sector == 2048);

    /// <summary>The packs' discs: <paramref name="remembered"/> (disc.ini's tricky_path / ssx_path by pack id)
    /// first, then the files beside <paramref name="ssx3Image"/>; <paramref name="identify"/> is the converter's
    /// --identify.</summary>
    public static Dictionary<string, DiscFound> Run(IReadOnlyDictionary<string, string?> remembered, string? ssx3Image,
                                                    Func<string, DiscId> identify, Action<string>? log = null)
    {
        var res = new Dictionary<string, DiscFound>();
        foreach (var def in PackDef.All) {
            if (remembered.GetValueOrDefault(def.Id) is not { Length: > 0 } path) {
                res[def.Id] = new(null, DiscFrom.None, false);
                continue;
            }
            bool ok = File.Exists(path) && Fits(def, identify(path));
            res[def.Id] = ok ? new(path, DiscFrom.Remembered, false) : new(null, DiscFrom.None, true);
            log?.Invoke($"discs: {def.Name}'s remembered image {(ok ? "is there" : "is not there any more")}");
        }
        if (res.Values.All(r => r.Path is not null) || ssx3Image is null)
            return res;
        var dir = Path.GetDirectoryName(ssx3Image);
        if (string.IsNullOrEmpty(dir) || !Directory.Exists(dir))
            return res;
        var dirs = new List<string> { dir };
        try {
            dirs.AddRange(Directory.EnumerateDirectories(dir).Where(d => !Path.GetFileName(d).StartsWith('.'))
                                   .Order(StringComparer.Ordinal).Take(16));
        } catch (Exception e) when (e is IOException or UnauthorizedAccessException) {
        }
        int looked = 0;
        foreach (var d in dirs) {
            IEnumerable<FileInfo> files;
            try {
                files = new DirectoryInfo(d).EnumerateFiles().Where(f => !f.Name.StartsWith('.') && IsImageName(f.Name)
                                                                        && f.Length >= MinBytes)
                                            .OrderBy(f => f.Name, StringComparer.Ordinal).ToList();
            } catch (Exception e) when (e is IOException or UnauthorizedAccessException) {
                continue;
            }
            foreach (var f in files) {
                if (res.Values.All(r => r.Path is not null))
                    break;
                if (string.Equals(f.FullName, ssx3Image, StringComparison.OrdinalIgnoreCase))
                    continue;
                looked++;
                var id = identify(f.FullName);
                foreach (var def in PackDef.All)
                    if (res[def.Id].Path is null && Fits(def, id))
                        res[def.Id] = new(f.FullName, DiscFrom.FoundBeside, false);
            }
        }
        log?.Invoke($"discs: {looked} images beside SSX 3's identified: SSX Tricky "
                    + $"{Shown(res[PackDef.Tricky.Id])}, SSX (2000) {Shown(res[PackDef.Og.Id])}");
        return res;
    }

    static string Shown(DiscFound f) => f.From switch {
        DiscFrom.Remembered => "remembered", DiscFrom.FoundBeside => "found beside SSX 3's", _ => "none" };

    /// <summary>Why <paramref name="id"/> can't be pack <paramref name="def"/>'s disc, in the menu's words
    /// (packman.cpp CheckDisc); null when it can.</summary>
    public static string? Refusal(PackDef def, DiscId id)
    {
        if (!id.Ok)
            return id.Error;
        if (id.Serial == def.Serial)
            return def == PackDef.Tricky && id.Sector != 2048
                ? "This SSX Tricky image is a raw .bin: save the disc as an .iso instead." : null;
        if (id.Pack == "ssx3")
            return $"That is SSX 3's own disc, not {def.Name}. Choose your {def.Name} disc image.";
        if (id.Serial == def.Other.Serial)
            return $"That is {def.Other.Name}, not {def.Name}. Choose it on the {def.Other.Name} card.";
        return $"That disc ({id.Serial}) is not {def.Name} for North America ({def.SerialShown}). Only the USA disc "
               + "works for now.";
    }

    /// <summary>Why <paramref name="id"/> can't be SSX 3's image (the game checks its ELF at every start: this is
    /// only the launcher's first look); null when its serial is SSX 3's.</summary>
    public static string? RefusalSsx3(DiscId id) =>
        !id.Ok ? id.Error
        : id.Pack == "ssx3" ? null
        : PackDef.All.FirstOrDefault(p => p.Serial == id.Serial) is { } p
            ? $"That is {p.Name}, not SSX 3. Choose your SSX 3 (USA) disc image."
            : $"That disc ({id.Serial}) is not SSX 3 for North America (SLUS-20772).";
}
