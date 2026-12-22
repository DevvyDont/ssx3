// Round LC1: the window's scale. The screens are laid out on a canvas of at least 1280 x 720 (the mockups' size) that
// always has the window's own shape, then drawn scaled to fill it: at 1280 x 720 nothing is scaled, a 960 x 540 window
// shows everything at 3/4, a wide or tall one gives the canvas the extra room (a Viewbox left bars there instead). So a
// screen that fits its panels at 1280 x 720 fits at every size and Windows scale.
using Avalonia;
using Avalonia.Controls;
using Avalonia.Media;

namespace SSX3Plus.Launcher.Controls;

public class ScaleHost : Decorator
{
    public const double CanvasWidth = 1280, CanvasHeight = 720;

    static double Scale(Size s) => Math.Max(0.05, Math.Min(s.Width / CanvasWidth, s.Height / CanvasHeight));

    protected override Size MeasureOverride(Size available)
    {
        if (double.IsInfinity(available.Width) || double.IsInfinity(available.Height))
            available = new Size(CanvasWidth, CanvasHeight);
        double k = Scale(available);
        Child?.Measure(available / k);
        return available;
    }

    protected override Size ArrangeOverride(Size final)
    {
        double k = Scale(final);
        if (Child is { } c) {
            c.RenderTransformOrigin = RelativePoint.TopLeft;
            c.RenderTransform = k == 1 ? null : new ScaleTransform(k, k);
            c.Arrange(new Rect(final / k));
        }
        return final;
    }
}
