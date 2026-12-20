// Round L1c2 (DESIGN.md 2.2 R-9, 2.5 R-4 / R-14): the update chain's file work. A release zip's members are unpacked
// only when they are exactly the manifest's files (one top folder mapped onto the target; no folder or link entries;
// the bytes actually written counted and capped at the manifest's size, hashed while written, each file flushed to
// the disk); installed files compared with the manifest; folders deleted and moved with the retries.
using System.IO.Compression;
using System.Security.Cryptography;

namespace SSX3Plus.Core;

/// <summary>Why an update step failed (the screens' messages and the tests' outcomes).</summary>
public enum UpdateError
{
    Network, NotFound, Refused, Hash, Zip, DiskFull, GameRunning, FileInUse, Io, NoManifest, NoKeys, Repaired,
    LauncherFailed, NotInstalled,
    // round L1d (DESIGN.md 2.4): no download key; the website ended the link (401); the daily cap (429); the zip
    // isn't the release in use any more (404 no_zip: fetch the envelope again)
    NeedsLink, LinkEnded, DailyCap, NoZip,
    // round LT: the source's manifest is of a newer format than this launcher reads (DESIGN.md 2.2): only a new
    // launcher from the website's Get page installs it
    NewLauncher
}

/// <summary>A failed update step; the installed version is left as it was.</summary>
public sealed class UpdateException(UpdateError code, string message, Exception? inner = null)
    : Exception(message, inner)
{
    public UpdateError Code { get; } = code;
    /// <summary>The website's Retry-After (the daily cap), if it gave one.</summary>
    public TimeSpan? RetryAfter { get; init; }
}

/// <summary>A zip and which of its members are one part's files: those under <see cref="Prefix"/> (its top folder,
/// or for the first-install zip a folder inside it), except those <see cref="Exclude"/> names (relative to the
/// prefix).</summary>
public sealed record ZipInput(string Path, string Prefix, Func<string, bool>? Exclude = null, bool Downloaded = false);

/// <summary>A file the install lacks or holds with other bytes than the manifest's.</summary>
public sealed record FileProblem(string Part, string Path, bool Missing)
{
    public override string ToString() => $"{Part}:{Path} ({(Missing ? "missing" : "changed")})";
}

public static class UpdateFiles
{
    const int Chunk = 1 << 16;

    /// <summary>Test hook (the disk-full stand-in): wraps every stream the update chain writes.</summary>
    public static Func<Stream, Stream>? WrapWrite { get; set; }

    /// <summary>A file's SHA-256 (lower-case hex), or null when it is missing.</summary>
    public static string? Sha256Of(string path)
    {
        try {
            using var fs = new FileStream(path, FileMode.Open, FileAccess.Read, FileShare.ReadWrite | FileShare.Delete,
                                          Chunk);
            return Convert.ToHexStringLower(SHA256.HashData(fs));
        } catch (FileNotFoundException) {
            return null;
        } catch (DirectoryNotFoundException) {
            return null;
        }
    }

    /// <summary>The files of <paramref name="files"/> missing from <paramref name="dir"/> or holding other bytes
    /// (size first, then the SHA-256).</summary>
    public static List<FileProblem> Compare(string part, string dir, IReadOnlyDictionary<string, FileEntry> files,
                                            Action<long>? hashed = null)
    {
        var bad = new List<FileProblem>();
        foreach (var (rel, e) in files.OrderBy(f => f.Key, StringComparer.Ordinal)) {
            var p = Path.Combine(dir, rel.Replace('/', Path.DirectorySeparatorChar));
            var fi = new FileInfo(p);
            if (!fi.Exists) {
                bad.Add(new(part, rel, true));
                continue;
            }
            if (fi.Length != e.Size || Sha256Of(p) != e.Sha256)
                bad.Add(new(part, rel, false));
            hashed?.Invoke(fi.Length);
        }
        return bad;
    }

    /// <summary>Whether two file lists are the same files (names, sizes, hashes).</summary>
    public static bool SameFiles(IReadOnlyDictionary<string, FileEntry>? a, IReadOnlyDictionary<string, FileEntry>? b)
        => a is not null && b is not null && a.Count == b.Count
           && a.All(kv => b.TryGetValue(kv.Key, out var o) && o == kv.Value);

    /// <summary>The zip's one top folder (every member under it), or a <see cref="UpdateException"/>.</summary>
    public static string TopOf(ZipArchive z)
    {
        string? top = null;
        foreach (var e in z.Entries) {
            int i = e.FullName.IndexOf('/');
            var t = i > 0 ? e.FullName[..i] : "";
            if (t.Length == 0 || top is not null && t != top)
                throw new UpdateException(UpdateError.Zip, $"'{e.FullName}' is not under the zip's one top folder");
            top = t;
        }
        return top ?? throw new UpdateException(UpdateError.Zip, "an empty zip");
    }

    /// <summary>One member's bytes (at most <paramref name="max"/>), or null when the zip has no such member.</summary>
    public static byte[]? ReadMember(ZipArchive z, string name, int max)
    {
        var e = z.GetEntry(name);
        if (e is null)
            return null;
        using var s = e.Open();
        var ms = new MemoryStream();
        var buf = new byte[Chunk];
        for (int n; (n = s.Read(buf)) > 0;) {
            if (ms.Length + n > max)
                throw new UpdateException(UpdateError.Zip, $"{name}: more than {max} bytes");
            ms.Write(buf, 0, n);
        }
        return ms.ToArray();
    }

    /// <summary>Checks that the members of <paramref name="input"/>'s part are exactly <paramref name="files"/>
    /// (R-9): no folder or link entry, paths by the manifest's rules, no two equal ignoring case, nothing missing,
    /// nothing more. -> the entries by path.</summary>
    public static Dictionary<string, ZipArchiveEntry> Members(ZipArchive z, ZipInput input,
                                                              IReadOnlyDictionary<string, FileEntry> files)
    {
        var got = new Dictionary<string, ZipArchiveEntry>(StringComparer.Ordinal);
        var lower = new HashSet<string>(StringComparer.Ordinal);
        foreach (var e in z.Entries) {
            if (!e.FullName.StartsWith(input.Prefix, StringComparison.Ordinal))
                continue;
            var rel = e.FullName[input.Prefix.Length..];
            if (input.Exclude?.Invoke(rel) == true)
                continue;
            if (rel.Length == 0 || rel.EndsWith('/'))
                throw new UpdateException(UpdateError.Zip, $"'{e.FullName}' is a folder entry");
            int mode = (e.ExternalAttributes >> 16) & 0xF000;
            if (mode == 0xA000)
                throw new UpdateException(UpdateError.Zip, $"'{e.FullName}' is a link entry");
            try {
                ManifestPaths.Check(rel);
            } catch (ManifestRefusedException x) {
                throw new UpdateException(UpdateError.Zip, x.Message);
            }
            if (!lower.Add(rel.ToLowerInvariant()))
                throw new UpdateException(UpdateError.Zip, $"'{rel}' twice (ignoring case)");
            if (!files.ContainsKey(rel))
                throw new UpdateException(UpdateError.Zip, $"'{rel}' is not a file the manifest names");
            got[rel] = e;
        }
        var missing = files.Keys.Where(k => !got.ContainsKey(k)).Order(StringComparer.Ordinal).ToList();
        if (missing.Count > 0)
            throw new UpdateException(UpdateError.Zip, $"the zip lacks {missing.Count} of the manifest's files "
                                                       + $"(first: {missing[0]})");
        return got;
    }

    /// <summary>Unpacks the part's members into <paramref name="dest"/> (all of them, or only
    /// <paramref name="only"/>): each written through a capped, hashing copy and flushed to the disk; a member whose
    /// bytes exceed or differ from the manifest's is refused (its file deleted).</summary>
    public static void Unpack(ZipInput input, IReadOnlyDictionary<string, FileEntry> files, string dest,
                              IReadOnlyCollection<string>? only = null, Action<long>? progress = null,
                              CancellationToken ct = default)
    {
        using var z = OpenZip(input.Path);
        var members = Members(z, input, files);
        Directory.CreateDirectory(dest);
        var buf = new byte[Chunk];
        foreach (var (rel, entry) in members.OrderBy(m => m.Key, StringComparer.Ordinal)) {
            if (only is not null && !only.Contains(rel))
                continue;
            ct.ThrowIfCancellationRequested();
            var want = files[rel];
            var path = Path.Combine(dest, rel.Replace('/', Path.DirectorySeparatorChar));
            Directory.CreateDirectory(Path.GetDirectoryName(path)!);
            using var hash = IncrementalHash.CreateHash(HashAlgorithmName.SHA256);
            long written = 0;
            try {
                using (var raw = new FileStream(path, FileMode.Create, FileAccess.Write, FileShare.None, Chunk))
                using (var outs = WrapWrite?.Invoke(raw) ?? raw)
                using (var ins = entry.Open()) {
                    for (int n; (n = ins.Read(buf)) > 0;) {
                        written += n;
                        if (written > want.Size)
                            throw new UpdateException(UpdateError.Zip,
                                $"'{rel}' holds more than the manifest's {want.Size} bytes");
                        hash.AppendData(buf, 0, n);
                        outs.Write(buf, 0, n);
                        progress?.Invoke(n);
                    }
                    outs.Flush();
                    raw.Flush(true);            // the data on the disk before any rename (R-4)
                }
                if (written != want.Size)
                    throw new UpdateException(UpdateError.Zip, $"'{rel}': {written} bytes, not {want.Size}");
                if (Convert.ToHexStringLower(hash.GetHashAndReset()) != want.Sha256)
                    throw new UpdateException(UpdateError.Hash, $"'{rel}': its SHA-256 is not the manifest's");
            } catch (Exception x) when (x is IOException && IsDiskFull(x)) {
                TryDelete(path);
                throw new UpdateException(UpdateError.DiskFull, $"the disk is full ({rel})", x);
            } catch (Exception x) when (x is UpdateException or InvalidDataException) {
                TryDelete(path);
                if (x is InvalidDataException)
                    throw new UpdateException(UpdateError.Zip, $"'{rel}': {x.Message}", x);
                throw;
            }
        }
    }

    /// <summary>Opens a zip; a damaged one is a <see cref="UpdateException"/>.</summary>
    public static ZipArchive OpenZip(string path)
    {
        try {
            return ZipFile.OpenRead(path);
        } catch (InvalidDataException x) {
            throw new UpdateException(UpdateError.Zip, $"{Path.GetFileName(path)} is not a zip: {x.Message}", x);
        }
    }

    /// <summary>ERROR_DISK_FULL, ERROR_HANDLE_DISK_FULL (Windows) or ENOSPC.</summary>
    public static bool IsDiskFull(Exception x) =>
        x is IOException && ((x.HResult & 0xFFFF) is 0x70 or 0x27 || x.HResult == 28);

    /// <summary>Deletes a folder and everything in it, with the retries (R-14); a missing one is fine.</summary>
    public static void DeleteDir(string dir) => AtomicFile.Retry(() => {
        if (Directory.Exists(dir))
            Directory.Delete(dir, true);
    });

    /// <summary>One try: true when the folder is gone (a leftover in use stays for the next start).</summary>
    public static bool TryDeleteDir(string dir)
    {
        try {
            if (Directory.Exists(dir))
                Directory.Delete(dir, true);
            return true;
        } catch (Exception x) when (x is IOException or UnauthorizedAccessException) {
            return false;
        }
    }

    public static bool TryDelete(string path)
    {
        try {
            File.Delete(path);
            return true;
        } catch (Exception x) when (x is IOException or UnauthorizedAccessException) {
            return false;
        }
    }

    /// <summary>Moves a file (its folder made), replacing nothing, with the retries.</summary>
    public static void MoveFile(string from, string to)
    {
        Directory.CreateDirectory(Path.GetDirectoryName(to)!);
        if (File.Exists(to))
            throw new UpdateException(UpdateError.Io, $"{to} is there already");
        AtomicFile.Retry(() => File.Move(from, to, false));
    }
}
