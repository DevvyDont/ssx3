// Where the launcher's and the game's files are (DESIGN.md 3.1):
//   <install>\SSX3Plus.exe (round LT: an apphost whose app is launcher\bin\SSX3Plus.dll), launcher\ (state.txt,
//   manifest.txt, launcher.lock, running.txt; bin\: the launcher's .NET folder publish), game\<id>\
//   %APPDATA%\SSX3\launcher\launcher.ini and download_key.bin (L1d); %LOCALAPPDATA%\SSX3\logs\ (the launcher's and
//   the game's logs), crashes\
// The data folders come from the APPDATA and LOCALAPPDATA environment variables, as the game reads them (logfile.c,
// savefs.c), so a test that points them at scratch folders moves both programs' files. On Linux (later, DESIGN.md
// 7.1): XDG_CONFIG_HOME and XDG_DATA_HOME, else ~/.config and ~/.local/share.
using System.Security.Cryptography;
using System.Text;

namespace SSX3Plus.Core;

/// <summary>The install's folders and files.</summary>
public sealed class InstallLayout
{
    public InstallLayout(string root, string roamingData, string localData)
    {
        Root = TrimEnd(Path.GetFullPath(root));
        Roaming = roamingData;
        Local = localData;
        Id = InstallIdOf(Root);
    }

    /// <summary>The install folder (SSX3Plus.exe's).</summary>
    public string Root { get; }
    /// <summary>%APPDATA%\SSX3.</summary>
    public string Roaming { get; }
    /// <summary>%LOCALAPPDATA%\SSX3.</summary>
    public string Local { get; }
    /// <summary>The install id: the first 16 hex digits of the SHA-256 of the install folder's full path.</summary>
    public string Id { get; }

    public string LauncherDir => Path.Combine(Root, "launcher");
    public string StatePath => Path.Combine(LauncherDir, "state.txt");
    public string LockPath => Path.Combine(LauncherDir, "launcher.lock");
    public string RunningPath => Path.Combine(LauncherDir, "running.txt");
    // The update chain (round L1c2; DESIGN.md 2.5, 2.6): the newest accepted envelope (the seq floor and the
    // launcher's truth), the installed game's envelope while a newer game waits (only then), the self-update's
    // journal, the envelope naming the new launcher, its unpacked files, the attempts, the downloads.
    public string ManifestPath => Path.Combine(LauncherDir, "manifest.txt");
    public string GameEnvelopePath => Path.Combine(LauncherDir, "game.txt");
    public string JournalPath => Path.Combine(LauncherDir, "update.txt");
    public string UpdateEnvelopePath => Path.Combine(LauncherDir, "update-manifest.txt");
    public string NextDir => Path.Combine(LauncherDir, "next");
    public string OldDir(int n) => Path.Combine(LauncherDir, $"old-{n}");
    public string FailedDir(int n) => Path.Combine(LauncherDir, $"failed-{n}");
    public string AttemptsPath => Path.Combine(LauncherDir, "attempts.txt");
    public string CheckMarkPath => Path.Combine(LauncherDir, "check.txt");
    public string DownloadsDir => Path.Combine(Root, "downloads");
    public string GamesDir => Path.Combine(Root, "game");
    public string ExePath => Path.Combine(Root, "SSX3Plus.exe");
    public string GameDir(string id) => Path.Combine(Root, "game", id);
    public string GameExe(string id) => Path.Combine(GameDir(id), "ssx3.exe");
    public string ReleasePath(string id) => Path.Combine(GameDir(id), "release.txt");
    public string SettingsPath => Path.Combine(Roaming, "launcher", "launcher.ini");
    /// <summary>Round L1d (DESIGN.md 2.4): the download key, DPAPI-protected; one per Windows user and PC.</summary>
    public string KeyPath => Path.Combine(Roaming, "launcher", "download_key.bin");
    public string LogsDir => Path.Combine(Local, "logs");
    /// <summary>Round L1B: the Track Packs (TrackPacks\&lt;pack&gt;\, &lt;pack&gt;.log, &lt;pack&gt;.lock) and the
    /// disc images' paths the game reads (disc.ini: iso_path, tricky_path, ssx_path).</summary>
    public string PacksDir => Path.Combine(Local, "TrackPacks");
    public string DiscIniPath => Path.Combine(Roaming, "disc.ini");
    public string CrashDir => Path.Combine(Local, "crashes");

    /// <summary>The layout for an install folder, with the data folders from this process's environment.</summary>
    public static InstallLayout ForRoot(string root) => new(root, DataDir(false), DataDir(true));

    /// <summary>The launcher's own folder under the install (round LT): its .NET folder publish, the app's base
    /// directory; the root's SSX3Plus.exe is an apphost pointing here.</summary>
    public string BinDir => Path.Combine(LauncherDir, "bin");

    /// <summary>The install folder of the launcher's app folder <paramref name="appDir"/> (AppContext.BaseDirectory):
    /// two levels up from launcher\bin\ (round LT: started by the root's SSX3Plus.exe, or by launcher\bin\SSX3Plus.exe,
    /// README.txt's way in when the root exe is gone, DESIGN.md 2.6 step 8); else the folder itself (a development
    /// build's output).</summary>
    public static string RootOfExeDir(string appDir)
    {
        var d = new DirectoryInfo(TrimEnd(Path.GetFullPath(appDir)));
        if (d.Name.Equals("bin", StringComparison.OrdinalIgnoreCase) && d.Parent is { Name: var p }
            && p.Equals("launcher", StringComparison.OrdinalIgnoreCase) && d.Parent.Parent is { } root)
            return root.FullName;
        return d.FullName;
    }

    /// <summary>%APPDATA%\SSX3 (local: %LOCALAPPDATA%\SSX3), from the environment variable.</summary>
    public static string DataDir(bool local)
    {
        if (OperatingSystem.IsWindows()) {
            var v = Environment.GetEnvironmentVariable(local ? "LOCALAPPDATA" : "APPDATA");
            if (string.IsNullOrEmpty(v))
                v = Environment.GetFolderPath(local ? Environment.SpecialFolder.LocalApplicationData
                                                    : Environment.SpecialFolder.ApplicationData);
            return Path.Combine(v, "SSX3");
        }
        var home = Environment.GetEnvironmentVariable("HOME") ?? "/";
        var xdg = Environment.GetEnvironmentVariable(local ? "XDG_DATA_HOME" : "XDG_CONFIG_HOME");
        return Path.Combine(string.IsNullOrEmpty(xdg) ? Path.Combine(home, local ? ".local/share" : ".config") : xdg,
                            "SSX3");
    }

    /// <summary>The install id of a folder (DESIGN.md 2.6, 5.2: named events never cross installs): the full path
    /// without a trailing separator; on Windows with '/' as '\' and lower-cased (one folder, however it is typed);
    /// its UTF-8 bytes' SHA-256, the first 16 hex digits.</summary>
    public static string InstallIdOf(string fullPath, bool? windows = null)
    {
        var p = TrimEnd(fullPath);
        if (windows ?? OperatingSystem.IsWindows())
            p = p.Replace('/', '\\').ToLowerInvariant();
        return Convert.ToHexStringLower(SHA256.HashData(Encoding.UTF8.GetBytes(p)))[..16];
    }

    static string TrimEnd(string p)
    {
        while (p.Length > 1 && (p[^1] == '\\' || p[^1] == '/') && !(p.Length == 3 && p[1] == ':'))
            p = p[..^1];
        return p;
    }
}
