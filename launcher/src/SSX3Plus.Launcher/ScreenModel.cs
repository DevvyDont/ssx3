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
    /// <summary>The update area (round L1c2: Home's panel, Settings > Updates).</summary>
    public UpdateView Update { get; set; } = UpdateView.Idle;
    /// <summary>Settings > Updates: where updates come from, and the last Verify files.</summary>
    public string UpdateSource { get; set; } = "";
    public string FilesState { get; set; } = "";
    /// <summary>Round L1d: the link screen's state (DESIGN.md 2.4, mockup 05).</summary>
    public LinkView Link { get; set; } = LinkView.Idle;
    /// <summary>The linked PC's name as the website's account page shows it ("PC 1a2b3c4d"), or "" when this PC has
    /// no download key.</summary>
    public string LinkedPc { get; set; } = "";
    /// <summary>The website ended this PC's link during this session (a 401): "Link this PC again".</summary>
    public bool LinkEnded { get; set; }
    /// <summary>The build has an origin to link with (else the link rows say why not).</summary>
    public bool CanLink { get; set; } = true;
    /// <summary>Round L1B: the Track Packs and the discs (Home's panel, Settings > Games) and the first start's
    /// offer.</summary>
    public PacksView Packs { get; set; } = PacksView.None;
    public DiscsView Discs { get; set; } = DiscsView.None;
    public string PacksDir { get; set; } = "";
    public bool FirstRun { get; set; }
    /// <summary>Round AV3: the online sign-in; Off when the build has no origin.</summary>
    public SignInView SignIn { get; set; } = SignInView.Off;
    /// <summary>Round LC1: the sign-in running (or just ended) was asked for by Play: the game starts once it is
    /// done.</summary>
    public bool SignInThenPlay { get; set; }

    /// <summary>Signed out with SSX 3 Online open (or not known yet): signing in is worth offering first. Not while it is
    /// unreachable, in maintenance or needs an update: then the screens already say why there is no online
    /// play.</summary>
    public bool SignInHelps => SignIn.State is not (SignInState.Off or SignInState.SignedIn or SignInState.Checking)
                               && Online.State is OnlineState.Open or OnlineState.Checking;
}

/// <summary>Where an update stands (DESIGN.md 4.5's Home: up to date, downloading, update ready, ...).</summary>
public enum UpdateStage { Off, Checking, UpToDate, Available, Waiting, Downloading, Installing, Failed, Problems,
                          Repaired }

/// <summary>The update area's button.</summary>
public enum UpdateAction { None, Install, Retry, Repair, CheckNow, Link }

/// <summary>The update area: a head line, plain text, a progress bar (0 to 1) and one button.</summary>
public sealed record UpdateView(UpdateStage Stage, string Head, string Body, double? Progress = null,
                                UpdateAction Action = UpdateAction.None, string ActionText = "")
{
    public static readonly UpdateView Idle = new(UpdateStage.Off, "Updates", "");

    /// <summary>Busy: Play and the update buttons wait (an install, a switch, a self-update).</summary>
    public bool Busy => Stage is UpdateStage.Installing || Stage == UpdateStage.Downloading && Progress is null;
}

/// <summary>What a notice's button does.</summary>
public enum NoticeAction { Dismiss, OpenCrashFolder, OpenLogs, Play, Repair, Unlink, DeleteOldGame, RemoveTricky,
                           RemoveOg, ChooseIso, SignOut, SignInToPlay, PlayOffline }

/// <summary>A notice's button; <paramref name="Main"/>: the orange one.</summary>
public sealed record NoticeButton(string Text, NoticeAction Action, bool Main = false);

/// <summary>A notice over the screen: a title, plain text, its buttons and an optional tick. Its close button, Esc and
/// a controller's back button dismiss it.</summary>
public sealed record Notice(string Title, string Body, IReadOnlyList<NoticeButton> Buttons, string Tick = "")
{
    static readonly NoticeButton Ok = new("OK", NoticeAction.Dismiss);

    /// <summary>The notice after a game run (DESIGN.md 5.4): none for a normal exit.</summary>
    public static Notice? ForOutcome(GameOutcome o) => o.Kind switch {
        GameEnd.Normal => null,
        GameEnd.Crashed => new("SSX 3 closed unexpectedly",
            $"Error {o.CodeText}{(o.CrashName is null ? "" : $" ({o.CrashName})")}. The game wrote a crash report in "
            + "its crash folder; it stays on this PC.", [new("Open crash folder", NoticeAction.OpenCrashFolder), Ok]),
        GameEnd.DiscCheckFailed => new("SSX 3 couldn't check your disc image",
            "Your SSX 3 (USA) disc image isn't where it was, or it is another disc. Choose it (Settings > Games), then "
            + "press Play.", [new("Choose disc image...", NoticeAction.ChooseIso, true), Ok]),
        GameEnd.UpdateRequested => new("SSX 3 needs an update",
            "SSX 3 Online asked for a newer version: the launcher checks for it now.", [Ok]),
        _ => new($"SSX 3 ended with code {o.CodeText}", "Its log is in the logs folder.",
                 [new("Open logs folder", NoticeAction.OpenLogs), Ok]),
    };

    /// <summary>Round AV3: what to do when Windows Security removed the game's exe (Home's line, Play's
    /// notice).</summary>
    public const string RestoreText = "Windows Security may have quarantined it. To restore it: Windows Security > "
                                      + "Virus & threat protection > Protection history > Restore.";

    /// <summary>Play when the install isn't ready (round AV3: the exe missing has its own notice).</summary>
    public static Notice NotReady(Installed i) => i.Status == InstallStatus.GameMissing
        ? new("ssx3.exe is missing", RestoreText, [Ok])
        : new("SSX 3 isn't installed here",
              $"{i.Problem}. Unzip the release from the website into this folder again; the launcher's next version "
              + "installs and repairs it by itself.", [Ok]);

    /// <summary>Round AV3: Sign out asks first.</summary>
    public static Notice ConfirmSignOut() => new("Sign out of SSX 3 Online?", "Sign in here again to play online.",
        [new("Sign out", NoticeAction.SignOut), new("Back", NoticeAction.Dismiss)]);

    /// <summary>Round LC1: Play while signed out: sign in first, or play offline (<paramref name="why"/>: why the last
    /// sign-in ended, if known).</summary>
    public static Notice NotSignedIn(string why) => new("You're not signed in",
        why.Length > 0 ? why : "Online play needs a sign-in.",
        [new("Sign in", NoticeAction.SignInToPlay, true), new("Play offline", NoticeAction.PlayOffline)],
        "Don't ask again");

    /// <summary>Round LC1: signed in for Play, but the game can't start this moment.</summary>
    public static Notice PlayWaits() => new("You're signed in",
        "An update is installing: press Play when it ends.", [Ok]);

    /// <summary>Play's check (DESIGN.md 6.1, R-14) found the exe or its DLL missing or changed: repair waits for
    /// the player.</summary>
    public static Notice FilesChanged(IReadOnlyList<FileProblem> bad, bool canRepair) => new(
        "SSX 3's files changed",
        $"Windows Security may have removed {string.Join(" and ", bad.Select(b => b.Path))}"
        + (bad.Any(b => !b.Missing) ? " (or something changed it)" : "") + ". To restore it: Windows Security > "
        + "Virus & threat protection > Protection history > Restore. The launcher never downloads it again by itself."
        + (canRepair ? " Repair downloads this release's files once." : ""),
        canRepair ? [new("Repair", NoticeAction.Repair, true), Ok] : [Ok]);

    /// <summary>Settings > Updates' Unlink asks first (DESIGN.md 2.4's end of a link).</summary>
    public static Notice ConfirmUnlink(string pc) => new("Unlink this PC?",
        $"The launcher deletes its download key and tells the website, which then lists {pc} as unlinked. Play keeps "
        + "working; to download updates again, link this PC again.",
        [new("Unlink", NoticeAction.Unlink), new("Back", NoticeAction.Dismiss)]);

    /// <summary>After Unlink: the website told, or not reached.</summary>
    public static Notice Unlinked(string pc, bool websiteTold) => websiteTold
        ? new("This PC is unlinked", $"The website lists {pc} as unlinked and the key is deleted from this PC. Play "
              + "works as before; Settings > Updates links it again.", [Ok])
        : new("Unlinked on this PC only", $"The key is deleted from this PC, but the website didn't answer: on your "
              + $"account page, Linked PCs, unlink {pc} too.", [Ok]);

    /// <summary>Round L1f (DESIGN.md 3.2): a 0.7.x game's files at the root (unzipped over the old folder).</summary>
    public static Notice OldGameFiles(IReadOnlyList<string> found) => new("The old version's files can go",
        $"This folder still holds the earlier SSX 3 version's files ({Names(found)}). The launcher now starts SSX 3 "
        + "from its game folder, and the old ssx3.exe no longer starts here (the SDL3.dll beside it is the "
        + "launcher's now). Your settings, saves, sign-in and Track Packs are not in this folder: they stay in "
        + "%APPDATA%\\SSX3 and %LOCALAPPDATA%\\SSX3.",
        [new("Delete old files", NoticeAction.DeleteOldGame), new("Not now", NoticeAction.Dismiss)]);

    static string Names(IReadOnlyList<string> names) => string.Join(", ", names.Select(f => f.TrimEnd('\\', '/')));

    /// <summary>Some of the old files could not be deleted.</summary>
    public static Notice OldGameLeft(IReadOnlyList<string> left) => new("Some old files are still here",
        $"{Names(left)} couldn't be deleted: if the old SSX 3 is "
        + "running, close it. The launcher offers again at its next start.", [Ok]);

    /// <summary>The first start of an install on a PC where an earlier version was played (0.7.x's data in
    /// %APPDATA%\SSX3): its folder elsewhere can go.</summary>
    public static Notice EarlierKept() => new("Welcome to the SSX3+ Launcher",
        "Your settings, saves, sign-in and Track Packs from the earlier version are kept: they stay in "
        + "%APPDATA%\\SSX3 and %LOCALAPPDATA%\\SSX3, and this version uses them. If you unzipped the earlier "
        + "version (0.7.x) in another folder, you can delete that folder: nothing in it is needed any more. From now "
        + "on the launcher updates SSX 3 and itself; there are no zips to download.", [Ok]);

    /// <summary>Round L1B: Settings > Games' Remove asks first.</summary>
    public static Notice ConfirmRemove(PackDef p) => new($"Remove {p.Name}'s courses?",
        $"The launcher deletes the courses it made from your {p.Name} disc. Your disc image stays: Add makes "
        + "them again.",
        [new("Remove", p == PackDef.Og ? NoticeAction.RemoveOg : NoticeAction.RemoveTricky),
         new("Back", NoticeAction.Dismiss)]);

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
    /// <summary>The update area's button, Settings > Updates' rows (round L1c2).</summary>
    void Update(UpdateAction action);
    void VerifyFiles();
    void InstallFromFile();
    /// <summary>Round L1d: a new link (a code from the website, the poll); the link screen shows it.</summary>
    void StartLink();
    /// <summary>The website's /link page with the code, in the browser.</summary>
    void OpenLinkPage();
    /// <summary>Leaving the link screen (Later, Back, Continue): a running link stops; its code expires
    /// unused.</summary>
    void LeaveLink();
    /// <summary>Unlink this PC (after the confirming notice).</summary>
    void Unlink();
    /// <summary>Round L1f: delete a 0.7.x game's files at the root (after the notice).</summary>
    void DeleteOldGame();
    /// <summary>Round L1B: a pack's action (Settings > Games): add, update or add the rest (the converter
    /// skips what is current), remove (after its notice).</summary>
    void PackAction(PackDef pack, PackDo what);
    /// <summary>Finish next time: the running conversion cancelled (the courses done stay), the rest at the next
    /// start.</summary>
    void FinishNextTime();
    /// <summary>The file dialog for a disc image: "iso" (SSX 3), "tricky", "ssx".</summary>
    void ChooseDisc(string key);
    /// <summary>A file dropped on the window: identified and set as the disc it is.</summary>
    void DropDisc(string path);
    /// <summary>Look for the packs' discs again (beside SSX 3's image).</summary>
    void SearchDiscs();
    /// <summary>The first start's offer: convert the found discs now, or later.</summary>
    void FirstRunAnswer(bool now);
    /// <summary>The thumbnails' run now (the missing or stale course pictures).</summary>
    void MakePictures();
    /// <summary>Round AV3: the online sign-in: a code from the hub, its page in the browser, Cancel, Sign out (after
    /// its notice). Round LC1: <paramref name="thenPlay"/>: the game starts once signed in.</summary>
    void StartSignIn(bool thenPlay);
    void OpenSignInPage();
    void CancelSignIn();
    void SignOut();
    /// <summary>Round LC1: ask SSX 3 Online's status again.</summary>
    void RetryStatus();
}

/// <summary>A pack's action.</summary>
public enum PackDo { Convert, Remove }
