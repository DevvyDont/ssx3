// The screens and states the UI tests render (ScreenTests: the goldens) and measure (LayoutTests: nothing cut off or
// overlapping), each with its model and what the player did to get there. Round LC1: one list for both.
using Avalonia.Headless;
using Avalonia.Input;
using SSX3Plus.Core;
using SSX3Plus.Launcher;
using SSX3Plus.Launcher.Pad;

namespace SSX3Plus.UiTests;

/// <summary>One screen in one state.</summary>
public sealed record Shown(string Name, ScreenModel Model, Action<MainWindow>? Act = null)
{
    public override string ToString() => Name;
}

public static class Screens
{
    // 0.7.3's converter version (tools/tracks/convert_pack.py --version: 64 hex digits)
    public const string Conv = "4e6e217ebe42cc1f0c879ff0b97fdb077fbf51cd1d77a8c6536b88905d056b9b";
    public const string Id = "0.8.0-alpha+3f2a91c0";
    const string Images = @"D:\Discs";

    /// <summary>The fixed model the goldens show: made-up versions and paths, no user name.</summary>
    public static ScreenModel Model(Action<ScreenModel>? change = null)
    {
        var m = new ScreenModel {
            LauncherVersion = "1.0.0",
            Installed = new Installed(InstallStatus.Ready, new InstallState("alpha", 12, Id, "1.0.0"),
                                      new ReleaseInfo(Id, "ALPHA 0.8.0 (3f2a91c0)", Conv),
                                      $@"C:\Games\SSX3\game\{Id}\ssx3.exe", ""),
            Online = new OnlineStatus(OnlineState.Open, 7, 1, "Alpha weekend: events every evening."),
            Update = new UpdateView(UpdateStage.UpToDate, "Up to date", "ALPHA 0.8.0 (3f2a91c0), release 12. Checked at "
                                    + "18:05.", Action: UpdateAction.CheckNow, ActionText: "Check now"),
            SignIn = new SignInView(SignInState.SignedIn, "Rider7"),
            InstallDir = @"C:\Games\SSX3",
            RoamingDir = @"C:\Users\Rider\AppData\Roaming\SSX3",
            LogsDir = @"C:\Users\Rider\AppData\Local\SSX3\logs",
            CrashDir = @"C:\Users\Rider\AppData\Local\SSX3\crashes",
            UpdateSource = "ssx3-plus.example (alpha channel)",
            FilesState = "files OK",
            LinkedPc = "PC 1a2b3c4d",
            CanLink = true,
        };
        PacksModel(m, Packs(PackState.Ready, PackState.Ready));
        change?.Invoke(m);
        return m;
    }

    public static PacksView Packs(PackState tricky, PackState og, PackJobKind job = PackJobKind.None, string head = "",
                                  string body = "", double? progress = null, string message = "", bool bad = false,
                                  PackJob trickyJob = PackJob.None, PackJob ogJob = PackJob.None, string course = "",
                                  int at = 0, int of = 0, bool held = false) =>
        new(true, [new PackRow(PackDef.Tricky, tricky, tricky == PackState.NotAdded ? 0 : tricky == PackState.Partial
                                   ? 4 : 11, tricky == PackState.Ready ? 402 : 0, "SSX Tricky (USA).iso", false,
                               trickyJob, held),
                   new PackRow(PackDef.Og, og, og == PackState.NotAdded ? 0 : og == PackState.Partial ? 4 : 9,
                               og == PackState.Ready ? 214 : 0,
                               "SSX (USA).cue", false, ogJob, false)],
            job, head, body, progress, "", message, bad, false, course, at, of);

    public static readonly DiscFound TrickyDisc = new($@"{Images}\SSX Tricky (USA).iso", DiscFrom.FoundBeside, false);
    public static readonly DiscFound OgDisc = new($@"{Images}\SSX (USA)\SSX (USA).cue", DiscFrom.Remembered, false);
    public static readonly DiscFound NoDisc = new(null, DiscFrom.None, false);
    public static readonly DiscFound GoneDisc = new(null, DiscFrom.None, true);

    public static DiscsView Discs(DiscFound? tricky = null, DiscFound? og = null) =>
        new($@"{Images}\SSX 3 (USA).iso", tricky ?? TrickyDisc, og ?? OgDisc, false);

    public static void PacksModel(ScreenModel m, PacksView p, DiscsView? d = null)
    {
        m.Packs = p;
        m.Discs = d ?? Discs();
        m.PacksDir = @"C:\Users\Rider\AppData\Local\SSX3\TrackPacks";
    }

    static PacksView Adding => Packs(PackState.Partial, PackState.NotAdded, PackJobKind.Converting,
        "Adding SSX Tricky", "Elysium Alps: 4 of 11 courses. SSX (2000) next.", 3 / 11.0,
        trickyJob: PackJob.Converting, ogJob: PackJob.Waiting, course: "Elysium Alps", at: 4, of: 11);

    static PacksView Pictures => Packs(PackState.Ready, PackState.Ready, PackJobKind.Pictures,
        "Making the course pictures", "2 of 20 courses.", 1 / 20.0);

    static UpdateView Update(UpdateStage stage, string head, string body, UpdateAction action = UpdateAction.None,
                             string text = "", double? progress = null) => new(stage, head, body, progress, action, text);

    static Installed Missing(ScreenModel m) => new(InstallStatus.GameMissing, m.Installed.State, null, null,
                                                   $@"game\{Id}\ssx3.exe is missing");

    static void Tab(MainWindow w, int tab) => w.ShowScreen(Screen.Settings, tab);

    static SignInView Code(bool opened, string detail = "") =>
        new(SignInState.Code, UserCode: "BCDF-GHJK", Opened: opened, Detail: detail);

    // the sign-in layer after a sign-in that ended: it was running first
    static Action<MainWindow> Ended(ScreenModel m, SignInView end) => w => {
        m.SignIn = Code(true);
        w.Refresh();
        m.SignIn = end;
        w.Refresh();
    };

    public static List<Shown> All()
    {
        var signedOut = SignInView.SignedOut;
        var ended = signedOut with { Detail = "Your sign-in ended. Sign in again." };
        var failedModel = Model(m => { m.SignIn = signedOut; m.SignInThenPlay = true; });
        var failedAlone = Model(m => m.SignIn = signedOut);
        var list = new List<Shown> {
            // Home, signed in and out
            new("01_home", Model()),
            new("02_home_signed_out", Model(m => m.SignIn = signedOut)),
            new("03_home_sign_in_ended", Model(m => m.SignIn = ended)),
            new("04_home_signed_out_unreachable", Model(m => {
                m.SignIn = signedOut;
                m.Online = new OnlineStatus(OnlineState.Unreachable, Message: "timed out");
            })),
            new("05_home_signed_out_maintenance", Model(m => {
                m.SignIn = signedOut;
                m.Online = new OnlineStatus(OnlineState.Maintenance, Message: "Back at 20:00.");
            })),
            new("06_home_maintenance", Model(m => m.Online = new OnlineStatus(OnlineState.Maintenance,
                                                                              Message: "Back at 20:00."))),
            new("07_home_unreachable", Model(m => m.Online = new OnlineStatus(OnlineState.Unreachable,
                                                                              Message: "timed out"))),
            new("08_home_game_running", Model(m => m.GameRunning = true)),
            new("09_home_game_running_signed_out", Model(m => { m.GameRunning = true; m.SignIn = signedOut; })),
            new("10_home_not_installed", Model(m => {
                m.Installed = new Installed(InstallStatus.NotInstalled, null, null, null,
                                            @"launcher\state.txt is missing");
                m.Update = Update(UpdateStage.Failed, "SSX 3 isn't installed here", @"launcher\state.txt is missing");
                m.SignIn = signedOut;
                m.Packs = PacksView.None;
            })),
            new("11_home_exe_missing", Model(m => m.Installed = Missing(m))),
            new("12_home_no_origin", Model(m => {
                m.SignIn = SignInView.Off;
                m.Online = new OnlineStatus(OnlineState.NotConfigured);
                m.Update = UpdateView.Idle;
            })),
            // Play signed out, the sign-in
            new("13_notice_not_signed_in", Model(m => m.SignIn = signedOut), w => w.PlayButton.RaiseEvent(Click)),
            new("14_notice_not_signed_in_ended", Model(m => m.SignIn = ended), w => {
                w.PlayButton.RaiseEvent(Click);
                w.NoticeTick.IsChecked = true;
            }),
            new("15_signin_starting", Model(m => m.SignIn = new SignInView(SignInState.Starting))),
            new("16_signin_code", Model(m => { m.SignIn = Code(true); m.SignInThenPlay = true; })),
            new("17_signin_still_trying", Model(m => m.SignIn = Code(false, "Can't reach SSX 3 Online: still "
                                                                             + "trying."))),
            new("18_signin_failed_at_play", failedModel, Ended(failedModel, signedOut with {
                Detail = "The code expired. Sign in again for a new one." })),
            new("19_signin_declined", failedAlone, Ended(failedAlone, signedOut with {
                Detail = "The sign-in was declined." })),
            new("20_notice_sign_out", Model(), w => w.SignOutButton.RaiseEvent(Click)),
            // the updates on Home
            new("21_update_available", Model(m => m.Update = Update(UpdateStage.Available,
                "ALPHA 0.8.1 (7c0d55e2) is available", "Faster loading on Track Packs courses; the podium online.",
                UpdateAction.Install, "Install update"))),
            new("22_update_downloading", Model(m => m.Update = Update(UpdateStage.Downloading,
                "Downloading ALPHA 0.8.1 (7c0d55e2)", "ssx3-game-0.8.1-alpha+7c0d55e2.zip: 7.0 of 16.5 MB",
                progress: 0.42))),
            new("23_update_installing", Model(m => m.Update = Update(UpdateStage.Installing,
                "Installing ALPHA 0.8.1 (7c0d55e2)", "Unpacking and checking 112 files.", progress: 0.8))),
            new("24_update_failed", Model(m => m.Update = Update(UpdateStage.Failed, "The update failed",
                "ssx3-game-0.8.1-alpha+7c0d55e2.zip: 16512345 bytes with another SHA-256 than the signed manifest's; "
                + "deleted. The installed version is unchanged.", UpdateAction.Retry, "Try again"))),
            new("25_update_repaired", Model(m => m.Update = Update(UpdateStage.Repaired, "Repaired",
                "2 files restored from the signed release; every file matches.", UpdateAction.CheckNow, "Check now"))),
            new("26_files_problems", Model(m => m.Update = Update(UpdateStage.Problems, "2 files need repair",
                "Windows Security may have removed or changed ssx3.exe, SDL3.dll. Its Protection history names the "
                + "file and the detection. Repair downloads this release's files once.", UpdateAction.Repair,
                "Repair"))),
            new("27_home_link_needed", Model(m => m.Update = Update(UpdateStage.Available,
                "ALPHA 0.8.1 (7c0d55e2) is available", "Link this PC to your account on the website to download it. "
                + "Play works as before.", UpdateAction.Link, "Link this PC"))),
            // the Track Packs on Home
            new("28_home_packs_not_added", Model(m => PacksModel(m, Packs(PackState.NotAdded, PackState.NotAdded)))),
            new("29_home_packs_adding", Model(m => PacksModel(m, Adding))),
            new("30_home_packs_adding_signed_out", Model(m => { PacksModel(m, Adding); m.SignIn = signedOut; })),
            new("31_home_packs_pictures", Model(m => PacksModel(m, Pictures))),
            new("32_home_packs_update_and_message", Model(m => PacksModel(m, Packs(PackState.NeedsUpdate,
                PackState.Partial, message: "SSX (2000): 4 of 9 courses ready; the rest are added at the next "
                                            + "start.")))),
            // Settings
            new("33_settings_general", Model(), w => Tab(w, SettingsTab.General)),
            new("34_settings_general_changed", Model(m => m.Settings = m.Settings with {
                CheckUpdates = false, AskSignIn = false, WhilePlaying = WhilePlaying.Minimize }),
                w => Tab(w, SettingsTab.General)),
            new("35_settings_updates", Model(), w => Tab(w, SettingsTab.Updates)),
            new("36_settings_updates_unlinked", Model(m => {
                m.LinkedPc = "";
                m.Update = Update(UpdateStage.Checking, "Checking for updates", "ssx3-plus.example");
            }), w => Tab(w, SettingsTab.Updates)),
            new("36b_settings_updates_available", Model(m => m.Update = Update(UpdateStage.Available,
                "ALPHA 0.8.1 (7c0d55e2) is available", "Faster loading.", UpdateAction.Install, "Install update")),
                w => Tab(w, SettingsTab.Updates)),
            new("36c_settings_updates_failed", Model(m => m.Update = Update(UpdateStage.Failed,
                "Can't reach the update source", "HTTP 503. The installed version is unchanged.", UpdateAction.Retry,
                "Try again")), w => Tab(w, SettingsTab.Updates)),
            new("37_settings_games_ready", Model(), w => Tab(w, SettingsTab.Games)),
            new("38_settings_games_first", Model(m => PacksModel(m, Packs(PackState.NotAdded, PackState.NotAdded),
                Discs(og: NoDisc))), w => Tab(w, SettingsTab.Games)),
            new("39_settings_games_adding", Model(m => PacksModel(m, Adding)), w => Tab(w, SettingsTab.Games)),
            new("40_settings_games_update", Model(m => PacksModel(m, Packs(PackState.NeedsUpdate, PackState.Partial,
                message: "SSX (2000): 2 courses failed; 4 of 9 are ready. The log: TrackPacks\\ssx.log.",
                bad: true), Discs(tricky: GoneDisc))), w => Tab(w, SettingsTab.Games)),
            new("40b_settings_games_in_use", Model(m => PacksModel(m, Packs(PackState.NeedsUpdate, PackState.Ready,
                message: "SSX Tricky is in use by SSX 3 (another window or user): close it, then try again.", bad: true,
                held: true))), w => Tab(w, SettingsTab.Games)),
            new("41_settings_games_no_discs", Model(m => PacksModel(m, Packs(PackState.Ready, PackState.NotAdded),
                new DiscsView(@"D:\Discs\SSX 3 (USA).iso", GoneDisc, GoneDisc, false, true))),
                w => Tab(w, SettingsTab.Games)),
            new("42_settings_games_no_disc_yet", Model(m => PacksModel(m, Packs(PackState.NotAdded,
                PackState.NotAdded), new DiscsView("", NoDisc, NoDisc, false))), w => Tab(w, SettingsTab.Games)),
            new("43_settings_games_running", Model(m => m.GameRunning = true), w => Tab(w, SettingsTab.Games)),
            new("44_settings_games_advanced", Model(m => PacksModel(m, Pictures)), w => {
                Tab(w, SettingsTab.Games);
                w.AdvancedButton.RaiseEvent(Click);
            }),
            new("45_settings_about", Model(), w => Tab(w, SettingsTab.About)),
            new("46_settings_signed_out", Model(m => m.SignIn = signedOut), w => Tab(w, SettingsTab.General)),
            new("47_notice_remove", Model(), w => {
                Tab(w, SettingsTab.Games);
                w.CardOg.Remove.RaiseEvent(Click);
            }),
            new("48_offer", Model(m => {
                PacksModel(m, Packs(PackState.NotAdded, PackState.NotAdded), Discs(og: NoDisc));
                m.FirstRun = true;
            })),
            // round L1d: the link screen's states (mockup 05)
            new("49_link_code", Model(m => m.Link = new LinkView(LinkState.Code, "KMPT-RWXZ")),
                w => w.ShowScreen(Screen.Link)),
            new("50_link_waiting", Model(m => m.Link = new LinkView(LinkState.Code, "KMPT-RWXZ", Opened: true)),
                w => w.ShowScreen(Screen.Link)),
            new("51_link_linked", Model(m => m.Link = new LinkView(LinkState.Linked, Pc: "PC 1a2b3c4d")),
                w => w.ShowScreen(Screen.Link)),
            new("52_link_declined", Model(m => m.Link = new LinkView(LinkState.Declined)),
                w => w.ShowScreen(Screen.Link)),
            new("53_link_expired", Model(m => m.Link = new LinkView(LinkState.Expired)),
                w => w.ShowScreen(Screen.Link)),
            new("54_link_offline", Model(m => m.Link = new LinkView(LinkState.Offline,
                Detail: "Connection refused (ssx3-plus.example:443)")), w => w.ShowScreen(Screen.Link)),
            // the other notices
            new("55_already_open", Model(m => m.AlreadyOpen = true)),
            new("56_notice_crash", Model(m => m.Notice = Notice.ForOutcome(
                GameOutcome.FromExitCode(unchecked((int)0xC0000005))))),
            new("57_notice_disc_check", Model(m => m.Notice = Notice.ForOutcome(GameOutcome.FromExitCode(3)))),
            new("58_notice_files_changed", Model(m => m.Notice = Notice.FilesChanged(
                [new FileProblem("game", "ssx3.exe", true)], true))),
            new("59_notice_unlink", Model(), w => {
                Tab(w, SettingsTab.Updates);
                w.LinkButton.RaiseEvent(Click);
            }),
            new("60_notice_old_game", Model(m => m.Notice = Notice.OldGameFiles(
                ["ssx3.exe", "SOURCE_OFFER.txt", "prompts\\", "converter\\", "licenses\\"]))),
            new("61_notice_old_game_left", Model(m => m.Notice = Notice.OldGameLeft(["ssx3.exe"]))),
            new("62_notice_welcome", Model(m => m.Notice = Notice.EarlierKept())),
            new("63_notice_exe_missing", Model(m => {
                m.Installed = Missing(m);
                m.Notice = Notice.NotReady(m.Installed);
            })),
            new("64_notice_play_waits", Model(m => {
                m.Update = Update(UpdateStage.Installing, "Installing ALPHA 0.8.1 (7c0d55e2)",
                                  "Unpacking and checking 112 files.", progress: 0.3);
                m.Notice = Notice.PlayWaits();
            })),
            // the keyboard and the controllers
            new("65_keyboard", Model(), w => w.KeyPress(Key.Down, RawInputModifiers.None, PhysicalKey.ArrowDown, null)),
            new("66_pad_xbox", Model(), w => w.DoPad(PadAction.Down, PadFamily.Xbox)),
            new("67_pad_ps5_settings", Model(), w => {
                w.DoPad(PadAction.Settings, PadFamily.Ps5);
                w.DoPad(PadAction.Down, PadFamily.Ps5);
            }),
            new("68_pad_ps4_signed_out", Model(m => m.SignIn = signedOut),
                w => w.DoPad(PadAction.Right, PadFamily.Ps4)),
            new("69_pad_switch_games", Model(), w => {
                w.DoPad(PadAction.Settings, PadFamily.Switch);
                w.DoPad(PadAction.TabRight, PadFamily.Switch);
                w.DoPad(PadAction.TabRight, PadFamily.Switch);
            }),
            new("70_pad_notice", Model(m => m.SignIn = signedOut), w => {
                w.DoPad(PadAction.Right, PadFamily.Ps5);
                w.DoPad(PadAction.Select, PadFamily.Ps5);
            }),
        };
        return list;
    }

    // the longest text each place can hold (LayoutTests): the largest rider name, long paths, the longest notes, an
    // update running while courses are added, every message
    public static List<Shown> Longest()
    {
        const string deep = @"C:\Users\A Player With A Long Windows Name\Documents\My Games\Installed Games And Mods\"
                            + @"Snowboarding Games Collection\SSX 3 Plus Online Alpha Test Folder";
        const string file = "SSX Tricky (USA) (En,Fr,De) (v1.01) [redump verified good dump, the second copy].iso";
        const string label = "ALPHA 0.10.12-hotfix-2-internal-test-build (da290488da290488da2)";    // 64: Names.IsLabel
        string notes = string.Join(" ", Enumerable.Repeat("A long line of an update's notes that goes on.", 85));
        string message = string.Join(" ", Enumerable.Repeat("The hub's message goes on", 8));       // 200: Clean
        void Long(ScreenModel m)
        {
            m.LauncherVersion = "10.20.30";
            m.Installed = m.Installed with { Release = new ReleaseInfo(Id, label, Conv) };
            m.Online = new OnlineStatus(OnlineState.Open, 12345, 1234, message[..200]);
            m.SignIn = new SignInView(SignInState.SignedIn, "WWWWWWWWWWWW");
            m.Update = Update(UpdateStage.Available, $"{label} is available", notes[..Math.Min(4000, notes.Length)],
                              UpdateAction.Install, "Install update");
            (m.InstallDir, m.RoamingDir) = (deep, deep + @"\Roaming\SSX3");
            (m.LogsDir, m.CrashDir) = (deep + @"\Local\SSX3\logs", deep + @"\Local\SSX3\crashes");
            m.UpdateSource = "a-very-long-host-name-for-a-website.of-the-project.example (alpha channel); TEST KEYS";
            m.FilesState = "112 files changed";
            PacksModel(m, Packs(PackState.NeedsUpdate, PackState.Partial, bad: true, message: "SSX (2000): "
                       + "The converter did not start (The system cannot find the file specified because its folder was "
                       + "moved or removed): verify the game's files in Settings > Updates."),
                       new DiscsView($@"{deep}\{file}", new DiscFound($@"{deep}\{file}", DiscFrom.Remembered, false),
                                     new DiscFound($@"{deep}\{file}", DiscFrom.FoundBeside, false), false));
            m.PacksDir = deep + @"\Local\SSX3\TrackPacks";
        }
        void Working(ScreenModel m)
        {
            Long(m);
            m.Update = Update(UpdateStage.Downloading, $"Downloading {label}",
                              "ssx3-game-0.10.12-hotfix-2-internal-test+da290488da290488.zip: 1016.5 of 1016.5 MB",
                              progress: 0.99);
            PacksModel(m, Packs(PackState.NeedsUpdate, PackState.NeedsUpdate, PackJobKind.Converting,
                "Updating SSX Tricky", "Tokyo Megaplex Untracked Backcountry: 11 of 11 courses. SSX (2000) next.",
                0.95, trickyJob: PackJob.Converting, ogJob: PackJob.Waiting,
                course: "Tokyo Megaplex Untracked Backcountry", at: 11, of: 11), m.Discs);
        }
        const string why = "SSX 3 Online refused the sign-in because this account can't sign in from this PC at this "
                           + "moment, and here is a longer reason that the hub sent as plain text in its message.";
        var signedOut = SignInView.SignedOut with { Detail = why };
        var failed = Model(m => { Long(m); m.SignInThenPlay = true; });
        var list = new List<Shown> {
            new("L1_home", Model(Long)),
            new("L2_home_working", Model(Working)),
            new("L3_home_working_signed_out", Model(m => { Working(m); m.SignIn = signedOut; })),
            new("L4_home_signed_out_unreachable", Model(m => {
                Working(m);
                m.SignIn = signedOut;
                m.Online = new OnlineStatus(OnlineState.Unreachable, Message: "HttpRequestException");
            })),
            new("L5_home_running", Model(m => { Long(m); m.GameRunning = true; m.SignIn = signedOut; })),
            new("L6_home_exe_missing", Model(m => { Working(m); m.Installed = Missing(m); })),
            new("L7_general", Model(Long), w => Tab(w, SettingsTab.General)),
            new("L8_updates", Model(Long), w => Tab(w, SettingsTab.Updates)),
            new("L9_games", Model(Long), w => {
                Tab(w, SettingsTab.Games);
                w.AdvancedButton.RaiseEvent(Click);
            }),
            new("L10_games_working", Model(Working), w => {
                Tab(w, SettingsTab.Games);
                w.AdvancedButton.RaiseEvent(Click);
            }),
            new("L11_about", Model(Long), w => Tab(w, SettingsTab.About)),
            new("L12_signin_failed", failed, Ended(failed, signedOut)),
            new("L13_notice_not_signed_in", Model(m => {
                Long(m);
                m.SignIn = signedOut;
            }), w => w.PlayButton.RaiseEvent(Click)),
            new("L14_notice_start_failed", Model(m => m.Notice = Notice.StartFailed(string.Join(" ",
                Enumerable.Repeat("Windows gave a very long reason", 30))))),
            new("L15_notice_old_game", Model(m => m.Notice = Notice.OldGameFiles([.. Enumerable.Range(1, 60)
                .Select(i => $"an old file {i}.dll")]))),
            new("L16_link_failed", Model(m => {
                Long(m);
                m.Link = new LinkView(LinkState.Unavailable, Detail: message[..200]);
            }), w => w.ShowScreen(Screen.Link)),
            new("L17_offer", Model(m => {
                Long(m);
                PacksModel(m, Packs(PackState.NotAdded, PackState.NotAdded), m.Discs);
                m.FirstRun = true;
            })),
        };
        // and each with the controller's bar
        list.AddRange([.. list.Select(s => new Shown(s.Name + "_pad", s.Model, w => {
            s.Act?.Invoke(w);
            w.DoPad(PadAction.Up, PadFamily.Xbox);
        }))]);
        return list;
    }

    static Avalonia.Interactivity.RoutedEventArgs Click => new(Avalonia.Controls.Button.ClickEvent);
}
