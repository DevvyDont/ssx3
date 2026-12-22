// SSX3Plus.exe, the SSX3+ Launcher (notes/launcher/DESIGN.md; round L1a: its base). Program.Main takes the
// per-install lock before any window exists: a second start of the same install asks the first one to show its
// window (the Show event) and exits; when the first can't be asked (another Windows session) the window shows the
// "already open" screen.
using System.Diagnostics;
using System.Reflection;
using Avalonia;

namespace SSX3Plus.Launcher;

public static class Program
{
    /// <summary>The running launcher's session (null in the UI tests).</summary>
    public static LauncherSession? Session { get; private set; }

    [STAThread]
    public static int Main(string[] args)
    {
        var opts = Options.Parse(args, Environment.GetEnvironmentVariable("SSX3PLUS_TEST") == "1");
        using var session = LauncherSession.Start(opts, Version);
        if (session.ExitNow)
            return session.ExitCode;
        Session = session;
        return BuildAvaloniaApp().StartWithClassicDesktopLifetime(args);
    }

    public static AppBuilder BuildAvaloniaApp() => AppBuilder.Configure<App>().UsePlatformDetect().LogToTrace();

    /// <summary>launcher/VERSION, as the build wrote it into the assembly.</summary>
    public static string Version { get; } =
        typeof(Program).Assembly.GetCustomAttribute<AssemblyInformationalVersionAttribute>()?.InformationalVersion
        ?? "0.0.0";

    /// <summary>The update source a release build compiles in (SSX3PLUS_ORIGIN at publish), or "".</summary>
    public static string CompiledOrigin { get; } =
        typeof(Program).Assembly.GetCustomAttributes<AssemblyMetadataAttribute>()
            .FirstOrDefault(a => a.Key == "SSX3PlusOrigin")?.Value ?? "";

    /// <summary>"release" (launcher/keys/ compiled in) or "test" (a test build's SSX3PLUS_TEST_KEYS).</summary>
    public static string KeysKind { get; } =
        typeof(Program).Assembly.GetCustomAttributes<AssemblyMetadataAttribute>()
            .FirstOrDefault(a => a.Key == "SSX3PlusKeys")?.Value ?? "release";

    /// <summary>Milliseconds since Windows created this process (the first frame's measurement).</summary>
    public static double SinceProcessStart() =>
        (DateTime.Now - Process.GetCurrentProcess().StartTime).TotalMilliseconds;
}

/// <summary>The command line. The test switches count only with SSX3PLUS_TEST=1 in the environment (the Windows
/// tests, DESIGN.md 8.2 test 4); a player's launcher ignores them.</summary>
public sealed class Options
{
    /// <summary>--install DIR: the install folder (default: the exe's).</summary>
    public string? Install;
    /// <summary>--background: off screen, never activated, no taskbar button, no controller of the PC opened (a test
    /// beside the user's work).</summary>
    public bool Background;
    /// <summary>--shot PATH: the window as a PNG, after the first frame (or after the game's end, with
    /// --exit-after-game).</summary>
    public string? ShotPath;
    /// <summary>--exit: quit after the shot.</summary>
    public bool Exit;
    /// <summary>--auto-play: press Play once the home screen shows.</summary>
    public bool AutoPlay;
    /// <summary>--quit-after-start: quit right after the game started (the game must keep running).</summary>
    public bool QuitAfterStart;
    /// <summary>--exit-after-game: quit once the game ended and its outcome shows.</summary>
    public bool ExitAfterGame;
    /// <summary>--hold MS: quit after MS milliseconds.</summary>
    public int HoldMs;
    /// <summary>--pad-selftest: SDL3 virtual gamepads (Xbox, PlayStation 5 and 4, Switch): LauncherSession's
    /// PadSelfTest.</summary>
    public bool PadSelfTest;
    /// <summary>--updated N: started by the old launcher after a self-update's moves (DESIGN.md 2.6): prove, signal,
    /// take the lock, commit. Not a test switch.</summary>
    public int? Updated;
    /// <summary>--install-file ZIP: Install from a file without the file picker (also the Repair's zip); not a test
    /// switch: a self-update from a file hands the zip on to the new launcher this way.</summary>
    public string? InstallFile;
    /// <summary>--verify: Verify files after the first frame (--repair: then Repair).</summary>
    public bool Verify, Repair;
    /// <summary>--exit-when-idle: quit once the update work ends (its outcome shown and logged).</summary>
    public bool ExitWhenIdle;
    /// <summary>--no-auto: no check at the start.</summary>
    public bool NoAuto;
    /// <summary>Round L1d: --link: the link screen at the first frame, the website opened once the code shows (through
    /// SSX3PLUS_TEST_BROWSER only), a shot at each state with --shot, and with --exit-when-idle the end once the link
    /// ends; --unlink: Unlink at the first frame (no notice first); --key-selftest: the DPAPI store's self-test on a
    /// throwaway key beside the key file, then the exit (0: passed).</summary>
    public bool Link, Unlink, KeySelfTest;
    /// <summary>Round AV3: --sign-in: the online sign-in started at the first frame (its page through
    /// SSX3PLUS_TEST_BROWSER only), the launcher quits when it ends (a shot first, with --shot); --sign-out: Sign out
    /// at the first frame (no notice first), then the exit.</summary>
    public bool SignIn, SignOut;
    /// <summary>Round L1f: --notice-first: the start's notice's first button pressed (after the shot, with --shot),
    /// as a player would (the 0.7.x files' Delete old files).</summary>
    public bool NoticeFirst;
    /// <summary>Round L1B: --first-start: the first start's Track Packs offer even if it was made before;
    /// --convert-now: its Convert now pressed (without the offer: every pack with a disc that isn't ready converts);
    /// --play-now-at N: Play pressed when the conversion's course N starts (Play now: the cancel, the game);
    /// --shots DIR: a shot at each of the pack work's milestones (offer, discs, packs, converting, pictures, done);
    /// --no-pictures: no thumbnails' run after the conversions.</summary>
    public bool FirstStart, ConvertNow, NoPictures;
    public int PlayNowAt;
    public string? ShotsDir;
    /// <summary>Round LC1: --then-play (with --sign-in): as Sign in in Play's question does; --size WxH: the window's
    /// size; --screen home|general|updates|games|about: the screen of the first shot (-1: Home, else the tab).</summary>
    public bool ThenPlay;
    /// <summary>--shot-after MS: the shot that long after the first frame (default 300 ms).</summary>
    public int ShotAfterMs = 300;
    public Avalonia.Size? Size;
    public int? Screen;
    /// <summary>--choose-disc KEY=PATH (iso, tricky, ssx): a disc image chosen as the file dialog would.</summary>
    public readonly List<(string Key, string Path)> ChooseDiscs = [];
    /// <summary>A test that drives the link: the update work's idle end waits for it.</summary>
    public bool LinkTest => Link || Unlink;
    /// <summary>The switches given that only tests may use, for the log.</summary>
    public readonly List<string> TestSwitches = [];
    /// <summary>Switches ignored (not a test run, or unknown).</summary>
    public readonly List<string> Ignored = [];

    public bool IsTest => TestSwitches.Count > 0;

    public static Options Parse(string[] args, bool testsAllowed)
    {
        var o = new Options();
        for (int i = 0; i < args.Length; i++) {
            string a = args[i];
            string? Next() => i + 1 < args.Length ? args[++i] : null;
            if (a == "--updated") {                 // the self-update's handover (DESIGN.md 2.6)
                if (int.TryParse(Next(), out int n) && n > 0)
                    o.Updated = n;
                else
                    o.Ignored.Add(a);
                continue;
            }
            if (a == "--install-file") {            // Install from a file without the picker (a self-update from a
                o.InstallFile = Next();             // file passes it on to the new launcher, DESIGN.md 2.3)
                continue;
            }
            if (!testsAllowed) {
                o.Ignored.Add(a);
                continue;
            }
            switch (a) {
                case "--install": o.Install = Next(); break;
                case "--background": o.Background = true; break;
                case "--shot": o.ShotPath = Next(); break;
                case "--exit": o.Exit = true; break;
                case "--auto-play": o.AutoPlay = true; break;
                case "--quit-after-start": o.QuitAfterStart = true; break;
                case "--exit-after-game": o.ExitAfterGame = true; break;
                case "--hold": o.HoldMs = int.TryParse(Next(), out int ms) ? ms : 0; break;
                case "--pad-selftest": o.PadSelfTest = true; break;
                case "--verify": o.Verify = true; break;
                case "--repair": o.Verify = o.Repair = true; break;
                case "--exit-when-idle": o.ExitWhenIdle = true; break;
                case "--no-auto": o.NoAuto = true; break;
                case "--link": o.Link = true; break;
                case "--unlink": o.Unlink = true; break;
                case "--sign-in": o.SignIn = true; break;
                case "--sign-out": o.SignOut = true; break;
                case "--key-selftest": o.KeySelfTest = true; break;
                case "--notice-first": o.NoticeFirst = true; break;
                case "--first-start": o.FirstStart = true; break;
                case "--convert-now": o.ConvertNow = true; break;
                case "--play-now-at": o.PlayNowAt = int.TryParse(Next(), out int at) ? at : 0; break;
                case "--shots": o.ShotsDir = Next(); break;
                case "--no-pictures": o.NoPictures = true; break;
                case "--then-play": o.ThenPlay = true; break;
                case "--shot-after": o.ShotAfterMs = int.TryParse(Next(), out int after) ? after : 300; break;
                case "--size":
                    if (Next()?.Split('x') is [var sw, var sh] && int.TryParse(sw, out int wide)
                        && int.TryParse(sh, out int high))
                        o.Size = new Avalonia.Size(wide, high);
                    break;
                case "--screen":
                    o.Screen = Next() switch { "general" => SettingsTab.General, "updates" => SettingsTab.Updates,
                                               "games" => SettingsTab.Games, "about" => SettingsTab.About, _ => -1 };
                    break;
                case "--choose-disc":
                    if (Next() is { } kv && kv.IndexOf('=') is int eq and > 0)
                        o.ChooseDiscs.Add((kv[..eq], kv[(eq + 1)..]));
                    break;
                default: o.Ignored.Add(a); continue;
            }
            o.TestSwitches.Add(a);
        }
        return o;
    }
}
