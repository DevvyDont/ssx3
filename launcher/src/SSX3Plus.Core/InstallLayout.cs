// Where the launcher's and the game's files are (DESIGN.md 3.1):
//   <install>\SSX3Plus.exe, launcher\ (state.txt, manifest.txt, launcher.lock, running.txt), game\<id>\
//   %APPDATA%\SSX3\launcher\launcher.ini; %LOCALAPPDATA%\SSX3\logs\ (the launcher's and the game's logs), crashes\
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
    public string GameDir(string id) => Path.Combine(Root, "game", id);
    public string GameExe(string id) => Path.Combine(GameDir(id), "ssx3.exe");
    public string ReleasePath(string id) => Path.Combine(GameDir(id), "release.txt");
    public string SettingsPath => Path.Combine(Roaming, "launcher", "launcher.ini");
    public string LogsDir => Path.Combine(Local, "logs");
    public string CrashDir => Path.Combine(Local, "crashes");

    /// <summary>The layout for an install folder, with the data folders from this process's environment.</summary>
    public static InstallLayout ForRoot(string root) => new(root, DataDir(false), DataDir(true));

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
