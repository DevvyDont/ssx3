// DESIGN.md 8.2 test 3 (Linux, headless): every screen and state (Screens.cs) rendered off screen by Avalonia's headless
// platform with Skia, each frame's pixels hashed and compared with goldens.txt (launcher/build.sh goldens accepts new
// ones; the PNGs go to SSX3PLUS_SHOTS). What the mouse, the keyboard and the pads do: InputTests; that nothing is cut
// off at any size: LayoutTests.
using System.Security.Cryptography;
using Avalonia;
using Avalonia.Controls;
using Avalonia.Headless;
using Avalonia.Input;
using Avalonia.Media.Imaging;
using Avalonia.Threading;
using SSX3Plus.Core;
using SSX3Plus.Launcher;

namespace SSX3Plus.UiTests;

/// <summary>The headless app: Skia drawing off screen, no window system.</summary>
public static class HeadlessApp
{
    public static AppBuilder BuildAvaloniaApp() => AppBuilder.Configure<App>().UseSkia()
        .UseHeadless(new AvaloniaHeadlessPlatformOptions { UseHeadlessDrawing = false });

    /// <summary>One Avalonia session for the assembly: its own UI thread.</summary>
    public static readonly HeadlessUnitTestSession Session = HeadlessUnitTestSession.StartNew(typeof(HeadlessApp));
}

/// <summary>Records what the screens asked for.</summary>
sealed class Recorder : ILauncherActions
{
    public readonly List<string> Calls = [];
    public void Play() => Calls.Add("play");
    public void Quit() => Calls.Add("quit");
    public void OpenFolder(string path) => Calls.Add("open " + path);
    public void SaveSettings(LauncherSettings s) => Calls.Add($"save {s.CheckUpdates} {s.WhilePlaying} {s.AskSignIn}");
    public void Update(UpdateAction a) => Calls.Add("update " + a);
    public void VerifyFiles() => Calls.Add("verify");
    public void InstallFromFile() => Calls.Add("file");
    public void StartLink() => Calls.Add("link");
    public void OpenLinkPage() => Calls.Add("open website");
    public void LeaveLink() => Calls.Add("leave link");
    public void Unlink() => Calls.Add("unlink");
    public void DeleteOldGame() => Calls.Add("delete old game");
    public void PackAction(PackDef pack, PackDo what) => Calls.Add($"pack {what} {pack.Id}");
    public void FinishNextTime() => Calls.Add("finish next time");
    public void ChooseDisc(string key) => Calls.Add("choose " + key);
    public void DropDisc(string path) => Calls.Add("drop " + path);
    public void SearchDiscs() => Calls.Add("search");
    public void FirstRunAnswer(bool now) => Calls.Add(now ? "offer now" : "offer later");
    public void MakePictures() => Calls.Add("pictures");
    public void StartSignIn(bool thenPlay) => Calls.Add(thenPlay ? "sign-in then play" : "sign-in");
    public void OpenSignInPage() => Calls.Add("sign-in page");
    public void CancelSignIn() => Calls.Add("sign-in cancel");
    public void SignOut() => Calls.Add("sign-out");
    public void RetryStatus() => Calls.Add("retry status");
}

/// <summary>The UI tests' window: shown, laid out, its first button focused as the launcher does.</summary>
static class Ui
{
    public static void Tick()
    {
        Dispatcher.UIThread.RunJobs();
        AvaloniaHeadlessPlatform.ForceRenderTimerTick();
        Dispatcher.UIThread.RunJobs();
    }

    public static MainWindow Open(ScreenModel m, Recorder r, Size? size = null, double scale = 1)
    {
        var w = new MainWindow(m, r);
        if (size is { } s)
            (w.MinWidth, w.MinHeight, w.Width, w.Height) = (0, 0, s.Width, s.Height);
        w.Show();
        if (scale != 1)
            w.SetRenderScaling(scale);
        Tick();
        w.FocusFirst();
        Tick();
        return w;
    }

    public static MainWindow Open(Shown s, Size? size = null, double scale = 1)
    {
        var w = Open(s.Model, new Recorder(), size, scale);
        s.Act?.Invoke(w);
        Tick();
        return w;
    }
}

public sealed class ScreenTests
{
    // The frame's pixels (BGRA, row by row) hashed: a golden is exact for the pinned Skia and fonts.
    static unsafe string Hash(WriteableBitmap bmp)
    {
        using var fb = bmp.Lock();
        var bytes = new byte[fb.Size.Width * 4 * fb.Size.Height];
        for (int y = 0; y < fb.Size.Height; y++)
            new ReadOnlySpan<byte>((byte*)fb.Address + y * fb.RowBytes, fb.Size.Width * 4)
                .CopyTo(bytes.AsSpan(y * fb.Size.Width * 4));
        return $"{fb.Size.Width}x{fb.Size.Height} {Convert.ToHexStringLower(SHA256.HashData(bytes))}";
    }

    static string Shots()
    {
        var shots = Environment.GetEnvironmentVariable("SSX3PLUS_SHOTS")
                    ?? Path.Combine(AppContext.BaseDirectory, "shots");
        Directory.CreateDirectory(shots);
        return shots;
    }

    static string Render(Shown s, string dir, Size? size = null, double scale = 1, string suffix = "")
    {
        var w = Ui.Open(s, size, scale);
        var frame = w.CaptureRenderedFrame() ?? throw new InvalidOperationException("nothing rendered");
        frame.Save(Path.Combine(dir, s.Name + suffix + ".png"), PngBitmapEncoderOptions.Default);
        var hash = Hash(frame);
        w.Close();
        return hash;
    }

    [Fact]
    public async Task TheScreensMatchTheirGoldens()
    {
        var shots = Shots();
        var got = await HeadlessApp.Session.Dispatch(
            () => Screens.All().Select(s => $"{s.Name} {Render(s, shots)}").ToList(),
            TestContext.Current.CancellationToken);

        // build.sh goldens names the source goldens.txt (the compiled source paths are mapped to /_/, PathMap)
        var goldens = Environment.GetEnvironmentVariable("SSX3PLUS_ACCEPT_GOLDENS");
        if (!string.IsNullOrEmpty(goldens)) {
            File.WriteAllLines(goldens, ["# The launcher's screens: NAME WIDTHxHEIGHT SHA-256 of the frame's "
                                         + "BGRA pixels (launcher/build.sh goldens)", .. got]);
            return;
        }
        var want = File.ReadAllLines(Path.Combine(AppContext.BaseDirectory, "goldens.txt"))
                       .Where(l => l.Length > 0 && l[0] != '#').ToArray();
        var differ = got.Where(g => !want.Contains(g)).Select(g => g.Split(' ')[0]).ToArray();
        Assert.True(differ.Length == 0 && want.Length == got.Count,
                    $"screens differ from goldens.txt: {string.Join(", ", differ)} (PNGs in {shots})");
    }

    /// <summary>SSX3PLUS_SHOTS_MORE=DIR: every screen at the tight sizes and the scales too, and the longest texts, to
    /// look at (round LC1's review); skipped otherwise.</summary>
    [Fact]
    public async Task MoreShotsToLookAt()
    {
        var dir = Environment.GetEnvironmentVariable("SSX3PLUS_SHOTS_MORE");
        Assert.SkipWhen(string.IsNullOrEmpty(dir), "SSX3PLUS_SHOTS_MORE isn't set");
        await HeadlessApp.Session.Dispatch(() => {
            // (the large sizes: one state of each screen and layer)
            var some = Screens.All().Where(s => new[] { "01", "02", "13", "16", "21", "29", "33", "37", "39", "44", "48",
                                                        "49", "66" }.Contains(s.Name[..2])).ToList();
            foreach (var (sub, size, scale, list) in new (string, Size, double, List<Shown>)[] {
                         ("960x540", new(960, 540), 1, Screens.All()), ("longest", new(1280, 720), 1, Screens.Longest()),
                         ("longest_960x540", new(960, 540), 1, Screens.Longest()),
                         ("1920x1016", new(1920, 1016), 1, some),
                         ("200pc_912x428", new(912, 428), 2, Screens.All()),
                         ("2560x1080", new(2560, 1080), 1, some) }) {
                Directory.CreateDirectory(Path.Combine(dir!, sub));
                foreach (var s in list)
                    Render(s, Path.Combine(dir!, sub), size, scale);
            }
            // the mouse over a button, and pressing one
            var hover = Path.Combine(dir!, "hover");
            Directory.CreateDirectory(hover);
            foreach (var (name, screen, button, down) in new[] {
                         ("home_play", "01_home", "PlayButton", false), ("home_play_pressed", "01_home", "PlayButton", true),
                         ("home_play_offline", "02_home_signed_out", "PlayButton", false),
                         ("home_not_signed_in_chip", "02_home_signed_out", "AccountButton", false),
                         ("home_cog", "01_home", "SettingsButton", false), ("home_manage", "01_home", "PacksButton", false),
                         ("settings_tab", "33_settings_general", "TabGames", false),
                         ("settings_switch", "33_settings_general", "CheckSwitch", false),
                         ("settings_back", "33_settings_general", "BackButton", false),
                         ("games_main", "40_settings_games_update", "CardTricky/Main", false),
                         ("games_quiet", "40_settings_games_update", "CardTricky/Remove", false),
                         ("notice_close", "13_notice_not_signed_in", "NoticeClose", false) }) {
                var w = Ui.Open(Screens.All().First(s => s.Name == screen));
                var parts = button.Split('/');
                var b = parts.Length == 1 ? w.FindControl<Button>(button)!
                    : w.FindControl<SSX3Plus.Launcher.Controls.GameCard>(parts[0])!
                       .FindControl<Button>(parts[1])!;
                var at = b.TranslatePoint(new Point(b.Bounds.Width / 2, b.Bounds.Height / 2), w)!.Value;
                w.MouseMove(at);
                if (down)
                    w.MouseDown(at, MouseButton.Left);
                Ui.Tick();
                w.CaptureRenderedFrame()!.Save(Path.Combine(hover, name + ".png"), PngBitmapEncoderOptions.Default);
                w.Close();
            }
        }, TestContext.Current.CancellationToken);
    }
}
