// Atomic writes (DESIGN.md 2.5, R-4, R-14): a temporary file beside the target, flushed to the disk, then a
// replacing rename, as the game's settings are written (SaveFsWriteAtomic). Renames and deletes are retried on
// access denied or a sharing violation (scanners and indexers hold new files briefly): 20 tries over 10 s.
namespace SSX3Plus.Core;

/// <summary>Flushed, replacing writes and retried file operations.</summary>
public static class AtomicFile
{
    /// <summary>Tries and the pause between them for a rename or delete (R-14: 20 tries over 10 s).</summary>
    public static int Tries { get; set; } = 20;
    public static TimeSpan Pause { get; set; } = TimeSpan.FromMilliseconds(500);
    /// <summary>Told of each retry (the launcher's log: R-14's retries are visible).</summary>
    public static Action<string>? OnRetry { get; set; }

    /// <summary>Writes <paramref name="bytes"/> to <paramref name="path"/>: whole or not at all.</summary>
    public static void Write(string path, ReadOnlySpan<byte> bytes)
    {
        var dir = Path.GetDirectoryName(Path.GetFullPath(path))!;
        Directory.CreateDirectory(dir);
        var tmp = path + ".tmp";
        using (var fs = new FileStream(tmp, FileMode.Create, FileAccess.Write, FileShare.None)) {
            fs.Write(bytes);
            fs.Flush(true);                         // the data on the disk before the rename (NTFS journals metadata)
        }
        Retry(() => File.Move(tmp, path, true));
    }

    /// <summary>Reads a launcher file (at most <see cref="KeyValueText.MaxBytes"/>); null when missing.</summary>
    public static byte[]? ReadSmall(string path)
    {
        try {
            using var fs = new FileStream(path, FileMode.Open, FileAccess.Read, FileShare.ReadWrite | FileShare.Delete);
            if (fs.Length > KeyValueText.MaxBytes)
                throw new MalformedFileException($"larger than {KeyValueText.MaxBytes} bytes");
            var b = new byte[fs.Length];
            fs.ReadExactly(b);
            return b;
        } catch (FileNotFoundException) {
            return null;
        } catch (DirectoryNotFoundException) {
            return null;
        }
    }

    /// <summary>Runs <paramref name="op"/>, again after a pause while it fails with access denied or a sharing
    /// violation, up to <see cref="Tries"/> times.</summary>
    public static void Retry(Action op)
    {
        for (int i = 1; ; i++) {
            try {
                op();
                return;
            } catch (Exception e) when (i < Tries && e is UnauthorizedAccessException
                                        || i < Tries && e is IOException && e is not FileNotFoundException
                                                                         and not DirectoryNotFoundException) {
                OnRetry?.Invoke($"retry {i} of {Tries - 1}: {e.Message}");
                Thread.Sleep(Pause);
            }
        }
    }
}
