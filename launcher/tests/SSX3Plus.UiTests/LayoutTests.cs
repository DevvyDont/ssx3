// Round LC1: nothing is cut off. Every screen and state of Screens.cs, with today's texts and with the longest each place
// can hold, at the sizes a window has (960 x 540, the smallest, to 2560 x 1080; what is left of a 1920 x 1080 screen at
// 200 %) and at Windows' scales (100, 125, 150, 200 %), measured by the laid-out tree:
//  - a text shows whole, or ends in "..." with the whole text in its tooltip; a text or a button lies inside its panel
//    (the cut shape behind it), inside its button, and between the top bar and the bottom bar; what is taller than its
//    area is in a ScrollViewer, and never wider than it;
//  - no two texts, dots, pictures or buttons overlap;
//  - today's texts need no scrolling but in Settings' pages.
using Avalonia;
using Avalonia.Controls;
using Avalonia.Controls.Shapes;
using Avalonia.Headless;
using Avalonia.Media;
using Avalonia.Threading;
using Avalonia.VisualTree;
using SSX3Plus.Launcher;
using SSX3Plus.Launcher.Controls;

namespace SSX3Plus.UiTests;

public sealed class LayoutTests
{
    const double Eps = 0.75;            // layout rounding

    static readonly Size[] Sizes = [new(960, 540), new(1280, 720), new(1280, 800), new(1600, 900), new(1920, 1016),
                                    new(1920, 1080), new(2560, 1080), new(912, 428)];
    static readonly double[] Scales = [1, 1.25, 1.5, 2];

    static Rect RectOf(Visual v, Visual root)
    {
        var m = v.TransformToVisual(root) ?? Matrix.Identity;
        return new Rect(v.Bounds.Size).TransformToAABB(m);
    }

    static bool Inside(Rect r, Rect box) =>
        r.Left >= box.Left - Eps && r.Top >= box.Top - Eps && r.Right <= box.Right + Eps && r.Bottom <= box.Bottom + Eps;

    static string Say(Visual v, Rect r) =>
        $"{v.GetType().Name} {(v is Control c ? MainWindow.NameOf(c) : "")}"
        + $"{(v is TextBlock t ? $" \"{(t.Text?.Length > 50 ? t.Text[..50] + "..." : t.Text)}\"" : "")} "
        + $"({r.X:F0},{r.Y:F0} {r.Width:F0}x{r.Height:F0})";

    /// <summary>What is wrong with what <paramref name="w"/> shows.</summary>
    static List<string> Problems(MainWindow w, bool mayScroll)
    {
        var bad = new List<string>();
        var root = (Visual)w;
        var window = new Rect(w.ClientSize);
        // canvas units: the texts are measured before the window's scale
        var canvas = w.FindControl<Grid>("Canvas")!;
        var whole = new Rect(canvas.Bounds.Size);
        double top = w.FindControl<Border>("TopBar")!.Bounds.Height;
        double bottom = w.FindControl<Border>("PadBar") is { IsVisible: true } pad ? pad.Bounds.Height : 0;
        var between = new Rect(0, top, whole.Width, whole.Height - top - bottom);
        var drawn = RectOf(canvas, root);                   // (layout rounding: a unit of the canvas)
        if (Math.Abs(drawn.Width - window.Width) > 2 || Math.Abs(drawn.Height - window.Height) > 2)
            bad.Add($"the canvas {drawn} doesn't fill the window {window}");

        // the layer on top is judged alone (what it covers is dimmed), with the bars
        Control? layer = new[] { "NoticeLayer", "SignInLayer", "OfferLayer" }
            .Select(n => w.FindControl<Panel>(n)!).FirstOrDefault(l => l.IsVisible);
        var roots = layer is not null ? [layer, w.FindControl<Border>("PadBar")!] : new Control[] { canvas };
        var leaves = new List<(Visual V, Rect Rect, Rect Seen)>();
        foreach (var v in roots.SelectMany(x => x.GetVisualDescendants()).OfType<Control>()) {
            if (!v.IsEffectivelyVisible || v is not (TextBlock or Button or Ellipse or Image or Chamfer or Progress
                                                     or ScrollViewer))
                continue;
            if (v.FindAncestorOfType<Avalonia.Controls.Primitives.ScrollBar>() is not null)
                continue;
            var r = RectOf(v, canvas);
            if (v is TextBlock { Text: null or "" })
                continue;
            if (r.Width < 1 || r.Height < 1) {
                bad.Add($"{Say(v, r)} has no room");
                continue;
            }
            bool bar = v.GetVisualAncestors().Any(a => a is Border { Name: "TopBar" or "PadBar" });
            var scroll = v.FindAncestorOfType<ScrollViewer>();
            var area = bar ? whole : layer is not null ? new Rect(0, 0, whole.Width, whole.Height - bottom) : between;
            var seen = r;
            if (scroll is not null) {
                // in a page that scrolls: never wider than it, and inside its scrolled extent
                var view = RectOf(scroll, canvas);
                if (!Inside(view, area))
                    bad.Add($"the scrolled area of {Say(v, r)} {view} leaves {area}");
                if (v is not Chamfer { Name: "PART_Shape" } && (r.Left < view.Left - Eps || r.Right > view.Right + Eps))
                    bad.Add($"{Say(v, r)} is wider than its page {view}");
                var content = (Visual)scroll.Content!;
                double y = RectOf(content, canvas).Top;
                if (v is Chamfer { Name: "PART_Shape" })
                    continue;                               // (a button's, with room for its glow)
                if (r.Top < y - Eps || r.Bottom > y + Math.Max(scroll.Extent.Height, view.Height) + Eps)
                    bad.Add($"{Say(v, r)} is outside what its page scrolls");
                if (scroll.Extent.Width > scroll.Viewport.Width + Eps)
                    bad.Add($"{Say(scroll, view)} is wider than its viewport");
                seen = r.Intersect(view);
            } else if (v is not Chamfer && !Inside(r, area)) {
                bad.Add($"{Say(v, r)} leaves its area {area}");
            }
            if (v is ScrollViewer s) {
                if (!mayScroll && s.Extent.Height > s.Viewport.Height + Eps && s.Name is not "SettingsScroll")
                    bad.Add($"{Say(s, r)} has to scroll ({s.Extent.Height:F0} in {s.Viewport.Height:F0})");
                continue;
            }
            // inside its panel (the nearest cut shape behind it) and its button
            if (v is not Chamfer && PanelBehind(v) is { } panel
                && !Inside(panel.FindAncestorOfType<ScrollViewer>() == scroll ? r : seen, RectOf(panel, canvas)))
                bad.Add($"{Say(v, r)} leaves its panel {RectOf(panel, canvas)}");
            if (v is not Button && v.FindAncestorOfType<Button>() is { } button && v is not Chamfer
                && !Inside(r, RectOf(button, canvas).Deflate(v is TextBlock && button.Theme is not null
                                                             && button is not Avalonia.Controls.Primitives.ToggleButton
                                                             ? new Thickness(3, 1) : default)))
                bad.Add($"{Say(v, r)} leaves its button {Say(button, RectOf(button, canvas))}");
            if (v is TextBlock t)
                bad.AddRange(CutText(t, r));
            if (v is not Chamfer and not Progress && seen.Width > 0 && seen.Height > 0)
                leaves.Add((v, r, seen));
        }
        // no overlap but a button's own text or picture
        for (int i = 0; i < leaves.Count; i++)
            for (int j = i + 1; j < leaves.Count; j++) {
                var (a, _, ra) = leaves[i];
                var (b, _, rb) = leaves[j];
                var both = ra.Intersect(rb);
                if (both.Width <= 1.5 || both.Height <= 1.5 || a.IsVisualAncestorOf(b) || b.IsVisualAncestorOf(a))
                    continue;
                if (IsMark(a) && IsMark(b) || IsMark(b) && a is TextBlock { Name: "StateBang" })
                    continue;
                bad.Add($"{Say(a, ra)} and {Say(b, rb)} overlap by {both.Width:F0}x{both.Height:F0}");
            }
        return bad;
    }

    // the "!" of Home's state lies on its dot
    static bool IsMark(Visual v) => v is Ellipse { Name: "StateDot" } or TextBlock { Name: "StateBang" };

    static Visual? PanelBehind(Visual v)
    {
        for (var p = v.GetVisualParent(); p is not null; p = p.GetVisualParent())
            if (p is Panel q && q.TemplatedParent is null && q.Children.Count > 0 && q.Children[0] is Chamfer c)
                return c;
        return null;
    }

    static IEnumerable<string> CutText(TextBlock t, Rect r)
    {
        var l = t.TextLayout;
        bool dots = l.TextLines.Any(x => x.HasCollapsed);
        if (dots && ToolTip.GetTip(t) is not string)
            yield return $"{Say(t, r)} is shortened with no tooltip";
        if (l.Width > t.Bounds.Width + Eps)
            yield return $"{Say(t, r)} needs {l.Width:F0} across";
        if (l.Height > t.Bounds.Height + Eps)
            yield return $"{Say(t, r)} needs {l.Height:F0} down";
        if (!dots && l.TextLines.Any(x => x.HasOverflowed))
            yield return $"{Say(t, r)} has a word too long for its line";
        if (t.TextWrapping == TextWrapping.NoWrap && !dots && l.WidthIncludingTrailingWhitespace > t.Bounds.Width + 6)
            yield return $"{Say(t, r)} is cut";
    }

    static async Task Measure(Func<List<Shown>> screens, bool mayScroll)
    {
        var bad = await HeadlessApp.Session.Dispatch(() => {
            var all = new List<string>();
            foreach (var scale in Scales)
                foreach (var s in screens()) {
                    var w = Ui.Open(s, Sizes[0], scale);
                    foreach (var size in Sizes) {
                        (w.Width, w.Height) = (size.Width, size.Height);
                        Dispatcher.UIThread.RunJobs();          // (laid out, not drawn)
                        w.UpdateLayout();
                        if (w.ClientSize != size)
                            all.Add($"{s.Name}: the window is {w.ClientSize}, not {size}");
                        all.AddRange(Problems(w, mayScroll).Select(
                            p => $"{s.Name} at {size.Width}x{size.Height}, {scale:P0}: {p}"));
                    }
                    w.Close();
                }
            return all;
        }, TestContext.Current.CancellationToken);
        Assert.True(bad.Count == 0, $"{bad.Count} problems:\n" + string.Join("\n", bad.Take(40)));
    }

    [Fact]
    public Task NothingIsCutOff() => Measure(Screens.All, false);

    [Fact]
    public Task NothingIsCutOffWithTheLongestTexts() => Measure(Screens.Longest, true);

    /// <summary>The measuring finds what the user saw (the bottom bar over Home's Track Packs), and a cut text.</summary>
    [Fact]
    public async Task TheMeasuringFindsACutPanel()
    {
        await HeadlessApp.Session.Dispatch(() => {
            var w = Ui.Open(Screens.All().First(s => s.Name == "29_home_packs_adding"), new Size(1280, 720));
            Assert.Empty(Problems(w, false));
            var right = w.FindControl<ScrollViewer>("HomeRight")!;
            var content = (Control)right.Content!;
            right.Content = null;                           // as round L1b had it: no scrolling, too low
            content.Margin = new Thickness(0, 380, 0, -400);
            var home = w.FindControl<Grid>("HomeScreen")!;
            Grid.SetColumn(content, 2);
            home.Children.Add(content);
            Ui.Tick();
            Assert.Contains(Problems(w, false), p => p.Contains("leaves its area", StringComparison.Ordinal));
            w.Close();

            w = Ui.Open(Screens.All()[0], new Size(1280, 720));
            w.FindControl<TextBlock>("PlayText")!.Text = "PLAY THIS GAME RIGHT NOW";
            Ui.Tick();
            Assert.Contains(Problems(w, false), p => p.Contains("PLAY THIS", StringComparison.Ordinal));
            w.Close();
        }, TestContext.Current.CancellationToken);
    }

    /// <summary>The window's first and smallest size fit the screen's free area at every scale.</summary>
    [Fact]
    public async Task TheWindowFitsTheScreen()
    {
        await HeadlessApp.Session.Dispatch(() => {
            foreach (var (work, want, min) in new (Size, Size, Size)[] {
                         (new(1920, 1032), new(1280, 720), new(960, 540)),          // 1920 x 1080 at 100 %
                         (new(1536, 816), new(1280, 720), new(960, 540)),           // 125 %
                         (new(1280, 672), new(1216, 618.86), new(960, 540)),        // 150 %
                         (new(960, 492), new(912, 444.26), new(912, 444.26)) }) {   // 200 %
                var w = new MainWindow(Screens.Model(), new Recorder());
                w.FitTo(work);
                Assert.Equal((want.Width, want.Height), (w.Width, w.Height), new Near());
                Assert.Equal((min.Width, min.Height), (w.MinWidth, w.MinHeight), new Near());
                Assert.True(w.Height + 34 <= work.Height && w.Width <= work.Width);
                w.Close();
            }
        }, TestContext.Current.CancellationToken);
    }

    sealed class Near : IEqualityComparer<(double, double)>
    {
        public bool Equals((double, double) a, (double, double) b) =>
            Math.Abs(a.Item1 - b.Item1) < 0.01 && Math.Abs(a.Item2 - b.Item2) < 0.01;
        public int GetHashCode((double, double) x) => 0;
    }
}
