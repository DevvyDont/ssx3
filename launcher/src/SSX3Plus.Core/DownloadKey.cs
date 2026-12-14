// Round L1d (DESIGN.md 2.4): the download key, `dk_` and 43 base64url characters, which the website hands to this
// PC's launcher once the tester approved its code on /link. It can only download the update channel's zips. Kept in
// %APPDATA%\SSX3\launcher\download_key.bin, protected by Windows DPAPI in the current user's scope with an entropy
// string of the launcher's own (crypt32's CryptProtectData through LibraryImport, R-20): another Windows user, or a
// copy of the file on another PC, can't read it. The key is never written to a log, a shot or another file.
// On Linux (DESIGN.md 7.1, later) the store is a plain file only its owner can read: today the tests' double.
using System.Runtime.InteropServices;
using System.Runtime.InteropServices.Marshalling;
using System.Runtime.Versioning;
using System.Security.Cryptography;
using System.Text;

namespace SSX3Plus.Core;

/// <summary>The download key's shape and the name the website's account page gives it.</summary>
public static class DownloadKey
{
    /// <summary>The website's prefix (WEB.md 14: LinkStore.KeyPrefix).</summary>
    public const string Prefix = "dk_";

    /// <summary>A key: <c>dk_</c> and 43 base64url characters (32 random bytes).</summary>
    public static bool IsKey(string? s) => IsSecret(s, Prefix);

    /// <summary><paramref name="prefix"/> and 43 base64url characters (a key, or a link code with
    /// <c>lc_</c>).</summary>
    public static bool IsSecret(string? s, string prefix) =>
        s is not null && s.Length == prefix.Length + 43 && s.StartsWith(prefix, StringComparison.Ordinal)
        && s.AsSpan(prefix.Length).IndexOfAnyExcept(Base64Url) < 0;

    static readonly System.Buffers.SearchValues<char> Base64Url = System.Buffers.SearchValues.Create(
        "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_");

    /// <summary>How the website's account page names the link: <c>PC</c> and the first 8 hex digits of the key's
    /// SHA-256 (DESIGN.md 2.4's "As built"); safe to show and to log.</summary>
    public static string PcName(string key) =>
        "PC " + Convert.ToHexStringLower(SHA256.HashData(Encoding.UTF8.GetBytes(key)))[..8];
}

/// <summary>Where the download key is kept.</summary>
public interface IKeyStore
{
    /// <summary>For the log: how the key is protected.</summary>
    string Describe { get; }

    /// <summary>The stored key, or null (none, or a file that can't be read: <paramref name="problem"/> says why,
    /// and the file is deleted so the next link starts clean).</summary>
    string? Load(out string? problem);

    /// <summary>Stores <paramref name="key"/> (whole or not at all).</summary>
    void Save(string key);

    /// <summary>Deletes the stored key; true when there was one.</summary>
    bool Delete();
}

/// <summary>The store of this platform: DPAPI on Windows, else the owner-only file.</summary>
public static class KeyStores
{
    public static IKeyStore ForThisPlatform(string path) =>
        OperatingSystem.IsWindows() ? new DpapiKeyStore(path) : new OwnerFileKeyStore(path);

    /// <summary>A made-up key of the right shape (the tests and the self-test; never a website's).</summary>
    public static string Throwaway() => DownloadKey.Prefix + Base64UrlNoPad(RandomNumberGenerator.GetBytes(32));

    static string Base64UrlNoPad(byte[] b) =>
        Convert.ToBase64String(b).TrimEnd('=').Replace('+', '-').Replace('/', '_');

    /// <summary>The store's self-test (the launcher's --key-selftest; the Windows run of DESIGN.md 8.3 test 7): a
    /// throwaway key in <paramref name="path"/>'s folder, stored, its file read raw (the magic, and neither the key nor
    /// its random part in it), loaded back, unprotected without the entropy (DPAPI: refused), one byte of the blob
    /// changed (refused, the file deleted), stored again and deleted. Each check is logged; no key is.</summary>
    public static bool SelfTest(string path, Action<string> log)
    {
        var store = ForThisPlatform(path);
        var key = Throwaway();
        bool ok = true;
        void Check(bool pass, string what)
        {
            log($"key self-test: {(pass ? "PASS" : "FAIL")} {what}");
            ok &= pass;
        }
        try {
            store.Delete();
            store.Save(key);
            var raw = File.ReadAllBytes(path);
            var text = Encoding.Latin1.GetString(raw);
            Check(File.Exists(path) && !File.Exists(path + ".tmp"), $"stored ({raw.Length} bytes; no .tmp left)");
            bool clear = text.Contains(key[3..], StringComparison.Ordinal);       // the key's random part
            Check(clear != OperatingSystem.IsWindows(),
                  OperatingSystem.IsWindows() ? "the file holds no clear key" : "the owner-only file holds the key");
            Check(store.Load(out var p1) == key && p1 is null, "loaded back");
            if (OperatingSystem.IsWindows()) {
                Check(raw.AsSpan(0, 8).SequenceEqual("SSX3PDK1"u8), "the file starts with SSX3PDK1");
                Check(DpapiKeyStore.Unprotect(raw.AsSpan(8), withEntropy: false) is null,
                      "unprotecting without the launcher's entropy is refused");
                raw[raw.Length / 2] ^= 0x5A;
                File.WriteAllBytes(path, raw);
                Check(store.Load(out var p2) is null && p2 is not null && !File.Exists(path),
                      $"a changed byte is refused and the file deleted ({p2})");
            } else {
                Check((File.GetUnixFileMode(path) & (UnixFileMode.GroupRead | UnixFileMode.OtherRead)) == 0,
                      "mode 0600");
            }
            store.Save(key);
            Check(store.Delete() && !File.Exists(path) && store.Load(out _) is null, "deleted");
        } catch (Exception x) when (x is IOException or UnauthorizedAccessException or ArgumentException) {
            Check(false, $"{x.GetType().Name}: {x.Message}");
        } finally {
            store.Delete();
        }
        log($"key self-test: {(ok ? "PASS" : "FAIL")} ({store.Describe})");
        return ok;
    }
}

/// <summary>The key protected by Windows DPAPI (CryptProtectData, the current user's scope, the launcher's
/// entropy): the file is <c>SSX3PDK1</c> and the protected blob.</summary>
[SupportedOSPlatform("windows")]
public sealed partial class DpapiKeyStore(string path) : IKeyStore
{
    static readonly byte[] Magic = "SSX3PDK1"u8.ToArray();
    /// <summary>The optional entropy: a value of the launcher's own, so another program of this user that calls
    /// CryptUnprotectData on the file without it gets nothing.</summary>
    static readonly byte[] Entropy = "SSX3+ launcher download key, v1"u8.ToArray();
    const uint UiForbidden = 0x1;                   // CRYPTPROTECT_UI_FORBIDDEN; no LOCAL_MACHINE flag: this user only

    public string Path { get; } = path;
    public string Describe => "Windows DPAPI, this Windows user";

    public string? Load(out string? problem)
    {
        problem = null;
        byte[]? raw;
        try {
            raw = AtomicFile.ReadSmall(Path);
        } catch (Exception e) when (e is IOException or UnauthorizedAccessException or MalformedFileException) {
            problem = $"the key file can't be read ({e.GetType().Name})";
            return Drop();
        }
        if (raw is null)
            return null;
        if (raw.Length <= Magic.Length || !raw.AsSpan(0, Magic.Length).SequenceEqual(Magic)) {
            problem = "the key file isn't the launcher's";
            return Drop();
        }
        var clear = Unprotect(raw.AsSpan(Magic.Length));
        if (clear is null) {
            problem = "the key file can't be unprotected (another Windows user's or another PC's)";
            return Drop();
        }
        var key = Encoding.ASCII.GetString(clear);
        CryptographicOperations.ZeroMemory(clear);
        if (!DownloadKey.IsKey(key)) {
            problem = "the key file holds no download key";
            return Drop();
        }
        return key;
    }

    public void Save(string key)
    {
        if (!DownloadKey.IsKey(key))
            throw new ArgumentException("not a download key", nameof(key));
        var clear = Encoding.ASCII.GetBytes(key);
        var blob = Protect(clear) ?? throw new IOException("CryptProtectData failed: error "
                                                           + Marshal.GetLastPInvokeError());
        CryptographicOperations.ZeroMemory(clear);
        AtomicFile.Write(Path, [.. Magic, .. blob]);
    }

    public bool Delete() => KeyFiles.Delete(Path);

    string? Drop()
    {
        KeyFiles.Delete(Path);
        return null;
    }

    /// <summary>The blob CryptProtectData makes of <paramref name="clear"/> (null on failure).</summary>
    public static unsafe byte[]? Protect(ReadOnlySpan<byte> clear)
    {
        fixed (byte* c = clear)
        fixed (byte* e = Entropy) {
            var input = new DataBlob { Size = (uint)clear.Length, Data = c };
            var entropy = new DataBlob { Size = (uint)Entropy.Length, Data = e };
            if (!CryptProtectData(ref input, null, ref entropy, 0, 0, UiForbidden, out var output))
                return null;
            return Take(output);
        }
    }

    /// <summary>CryptUnprotectData of <paramref name="blob"/> with the launcher's entropy, or without any (the
    /// self-test's check that the entropy is needed); null on failure.</summary>
    public static unsafe byte[]? Unprotect(ReadOnlySpan<byte> blob, bool withEntropy = true)
    {
        fixed (byte* b = blob)
        fixed (byte* e = Entropy) {
            var input = new DataBlob { Size = (uint)blob.Length, Data = b };
            var entropy = new DataBlob { Size = withEntropy ? (uint)Entropy.Length : 0, Data = withEntropy ? e : null };
            if (!CryptUnprotectData(ref input, 0, ref entropy, 0, 0, UiForbidden, out var output))
                return null;
            return Take(output);
        }
    }

    static unsafe byte[] Take(DataBlob output)
    {
        try {
            return new ReadOnlySpan<byte>(output.Data, (int)output.Size).ToArray();
        } finally {
            new Span<byte>(output.Data, (int)output.Size).Clear();
            LocalFree((nint)output.Data);
        }
    }

    [StructLayout(LayoutKind.Sequential)]
    unsafe struct DataBlob
    {
        public uint Size;
        public byte* Data;
    }

    [LibraryImport("crypt32.dll", EntryPoint = "CryptProtectData", SetLastError = true,
                   StringMarshalling = StringMarshalling.Utf16)]
    [return: MarshalAs(UnmanagedType.Bool)]
    private static partial bool CryptProtectData(ref DataBlob dataIn, string? description, ref DataBlob entropy,
                                                 nint reserved, nint prompt, uint flags, out DataBlob dataOut);

    [LibraryImport("crypt32.dll", EntryPoint = "CryptUnprotectData", SetLastError = true)]
    [return: MarshalAs(UnmanagedType.Bool)]
    private static partial bool CryptUnprotectData(ref DataBlob dataIn, nint description, ref DataBlob entropy,
                                                   nint reserved, nint prompt, uint flags, out DataBlob dataOut);

    [LibraryImport("kernel32.dll")]
    private static partial nint LocalFree(nint mem);
}

/// <summary>The key in a file only its owner can read (mode 0600): not Windows (the tests' double; a Linux launcher
/// later, DESIGN.md 7.1, would take the desktop's keyring). The file is <c>SSX3PDK0</c>, a newline and the
/// key.</summary>
[UnsupportedOSPlatform("windows")]
public sealed class OwnerFileKeyStore(string path) : IKeyStore
{
    const string Magic = "SSX3PDK0\n";

    public string Path { get; } = path;
    public string Describe => "a file only this user can read (mode 0600; not Windows)";

    public string? Load(out string? problem)
    {
        problem = null;
        byte[]? raw;
        try {
            raw = AtomicFile.ReadSmall(Path);
        } catch (Exception e) when (e is IOException or UnauthorizedAccessException or MalformedFileException) {
            problem = $"the key file can't be read ({e.GetType().Name})";
            KeyFiles.Delete(Path);
            return null;
        }
        if (raw is null)
            return null;
        var text = Encoding.ASCII.GetString(raw);
        var key = text.StartsWith(Magic, StringComparison.Ordinal) ? text[Magic.Length..].TrimEnd('\n') : null;
        if (!DownloadKey.IsKey(key)) {
            problem = "the key file holds no download key";
            KeyFiles.Delete(Path);
            return null;
        }
        return key;
    }

    public void Save(string key)
    {
        if (!DownloadKey.IsKey(key))
            throw new ArgumentException("not a download key", nameof(key));
        Directory.CreateDirectory(System.IO.Path.GetDirectoryName(System.IO.Path.GetFullPath(Path))!);
        var tmp = Path + ".tmp";
        KeyFiles.Delete(tmp);
        using (var fs = new FileStream(tmp, new FileStreamOptions {
                   Mode = FileMode.CreateNew, Access = FileAccess.Write, Share = FileShare.None,
                   UnixCreateMode = UnixFileMode.UserRead | UnixFileMode.UserWrite })) {
            fs.Write(Encoding.ASCII.GetBytes(Magic + key + "\n"));
            fs.Flush(true);
        }
        File.Move(tmp, Path, true);
    }

    public bool Delete() => KeyFiles.Delete(Path);
}

static class KeyFiles
{
    public static bool Delete(string path)
    {
        try {
            if (!File.Exists(path))
                return false;
            AtomicFile.Retry(() => File.Delete(path));
            return true;
        } catch (Exception e) when (e is IOException or UnauthorizedAccessException) {
            return false;
        }
    }
}
