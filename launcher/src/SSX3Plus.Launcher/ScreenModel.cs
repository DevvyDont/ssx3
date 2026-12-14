// What the screens show (DESIGN.md 4.5, 8.2 item 5) and what they can ask for. The real launcher (LauncherSession)
// fills the model from the install and the online status; the UI tests fill it with fixed values and record the
// actions, so the screens render the same on every run (the goldens).
using SSX3Plus.Core;

namespace SSX3Plus.Launcher;

/// <summary>The screens' data.</summary>
public sealed class ScreenModel
{
    public string LauncherVersion { get; set; } = "";
    public Installed Installed { get; set; } = new(InstallStatus.NotInstalled, null, null, null, "");
    public OnlineStatus Online { get; set; } = new(OnlineState.NotConfigured);
    /// <summary>A game this launcher started is running: Play is greyed.</summary>
    public bool GameRunning { get; set; }
    public LauncherSettings Settings { get; set; } = LauncherSettings.Default;
    /// <summary>The folders as About shows them.</summary>
    public string InstallDir { get; set; } = "";
    public string RoamingDir { get; set; } = "";
    public string LogsDir { get; set; } = "";
    public string CrashDir { get; set; } = "";
    /// <summary>The notice over the screen (a game run's outcome), or none.</summary>
    public Notice? Notice { get; set; }
    /// <summary>Another launcher holds this install and could not be asked to show itself (DESIGN.md 5.2).</summary>
    public bool AlreadyOpen { get; set; }
}

/// <summary>What a notice's button does.</summary>
public enum NoticeAction { Dismiss, OpenCrashFolder, OpenLogs, Play }

public sealed record NoticeButton(string Text, NoticeAction Action);

/// <summary>A notice over the screen: a title, plain text and its buttons (the last one is "Back"'s).</summary>
public sealed record Notice(string Title, string Body, IReadOnlyList<NoticeButton> Buttons)
{
    static readonly NoticeButton Ok = new("OK", NoticeAction.Dismiss);

    /// <summary>The notice after a game run (DESIGN.md 5.4): none for a normal exit.</summary>
    public static Notice? ForOutcome(GameOutcome o) => o.Kind switch {
        GameEnd.Normal => null,
        GameEnd.Crashed => new("SSX 3 closed unexpectedly",
            $"Error {o.CodeText}{(o.CrashName is null ? "" : $" ({o.CrashName})")}. The game wrote a crash report in "
            + "its crash folder; it stays on this PC.", [new("Open crash folder", NoticeAction.OpenCrashFolder), Ok]),
        GameEnd.DiscCheckFailed => new("SSX 3 couldn't check your disc image",
            "Start SSX 3 again: it asks for your SSX 3 (USA) disc image.", [new("Play", NoticeAction.Play), Ok]),
        GameEnd.UpdateRequested => new("SSX 3 needs an update",
            "SSX 3 Online asked for a newer version. This launcher can't install updates yet: get the new release "
            + "from the website.", [Ok]),
        _ => new($"SSX 3 ended with code {o.CodeText}", "Its log is in the logs folder.",
                 [new("Open logs folder", NoticeAction.OpenLogs), Ok]),
    };

    /// <summary>Play when the install isn't ready.</summary>
    public static Notice NotReady(Installed i) => new("SSX 3 isn't installed here",
        $"{i.Problem}. Unzip the release from the website into this folder again; the launcher's next version "
        + "installs and repairs it by itself.", [Ok]);

    /// <summary>Play when Windows refused to start the game.</summary>
    public static Notice StartFailed(string why) => new("SSX 3 didn't start",
        $"{why}. If Windows Security removed a file, its Protection history names it.", [Ok]);
}

/// <summary>The actions the screens ask for.</summary>
public interface ILauncherActions
{
    void Play();
    void Quit();
    void OpenFolder(string path);
    void SaveSettings(LauncherSettings settings);
}
