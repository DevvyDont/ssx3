// The Hub look's page background (the mockups' body): a vertical gradient, faint diagonal stripes at 118 degrees,
// and a soft cyan glow up right. Drawn in code: no image, no game art.
using Avalonia;
using Avalonia.Controls;
using Avalonia.Media;

namespace SSX3Plus.Launcher.Controls;

public class Backdrop : Control
{
    static readonly IBrush Base = new LinearGradientBrush {
        StartPoint = new RelativePoint(0, 0, RelativeUnit.Relative),
        EndPoint = new RelativePoint(0, 1, RelativeUnit.Relative),
        GradientStops = { new GradientStop(Color.Parse("#0C2E5A"), 0), new GradientStop(Color.Parse("#04141E"), 1) } };
    static readonly IPen Stripe = new Pen(new SolidColorBrush(Color.FromArgb(6, 200, 240, 255)), 2);

    public override void Render(DrawingContext ctx)
    {
        var r = new Rect(Bounds.Size);
        ctx.FillRectangle(Base, r);
        // CSS repeating-linear-gradient(118deg, transparent 0 46px, stripe 46px 48px): lines across the gradient axis.
        double a = 118 * Math.PI / 180, dx = Math.Sin(a), dy = -Math.Cos(a), len = r.Width + r.Height;
        var centre = r.Center;
        for (double t = -len; t <= len; t += 48) {
            var p = new Point(centre.X + dx * (t + 47), centre.Y + dy * (t + 47));
            ctx.DrawLine(Stripe, new Point(p.X - dy * len, p.Y + dx * len), new Point(p.X + dy * len, p.Y - dx * len));
        }
        // radial-gradient(900px 420px at 78% 8%, rgb(120 214 245 / .19), transparent 70%)
        var glow = new RadialGradientBrush {
            Center = new RelativePoint(0.78 * r.Width, 0.08 * r.Height, RelativeUnit.Absolute),
            GradientOrigin = new RelativePoint(0.78 * r.Width, 0.08 * r.Height, RelativeUnit.Absolute),
            RadiusX = new RelativeScalar(900, RelativeUnit.Absolute),
            RadiusY = new RelativeScalar(420, RelativeUnit.Absolute),
            GradientStops = { new GradientStop(Color.FromArgb(48, 120, 214, 245), 0),
                              new GradientStop(Colors.Transparent, 0.7) } };
        ctx.FillRectangle(glow, r);
    }
}
