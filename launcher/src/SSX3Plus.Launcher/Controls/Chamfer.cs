// The Hub look's chamfered shape (WEB.md 6.3; the mockups' .cut): the top-right and bottom-left corners cut at 45
// degrees. Draws the fill, the 1 px panel line, the top light and the focus ring; the glow is an Effect in Theme.axaml.
using Avalonia;
using Avalonia.Controls;
using Avalonia.Media;

namespace SSX3Plus.Launcher.Controls;

public class Chamfer : Control
{
    public static readonly StyledProperty<double> CutProperty =
        AvaloniaProperty.Register<Chamfer, double>(nameof(Cut), 16);
    public static readonly StyledProperty<IBrush?> FillProperty =
        AvaloniaProperty.Register<Chamfer, IBrush?>(nameof(Fill));
    public static readonly StyledProperty<IBrush?> LineProperty =
        AvaloniaProperty.Register<Chamfer, IBrush?>(nameof(Line));
    public static readonly StyledProperty<IBrush?> TopLightProperty =
        AvaloniaProperty.Register<Chamfer, IBrush?>(nameof(TopLight));
    public static readonly StyledProperty<IBrush?> RingProperty =
        AvaloniaProperty.Register<Chamfer, IBrush?>(nameof(Ring));
    public static readonly StyledProperty<double> RingThicknessProperty =
        AvaloniaProperty.Register<Chamfer, double>(nameof(RingThickness), 2);
    // > 0: the ring sits outside the shape (the PLAY plate's 3 px white edge); < 0: inside (a focused row's 2 px).
    public static readonly StyledProperty<double> RingOffsetProperty =
        AvaloniaProperty.Register<Chamfer, double>(nameof(RingOffset), -1);

    // Room around the shape for the ring and the glow: the template gives the control a negative margin of Inset, so
    // the shape still lines up with the button, and every stroke stays inside the control's own bounds.
    public static readonly StyledProperty<double> InsetProperty =
        AvaloniaProperty.Register<Chamfer, double>(nameof(Inset));
    public static readonly StyledProperty<Color> GlowProperty = AvaloniaProperty.Register<Chamfer, Color>(nameof(Glow));
    public static readonly StyledProperty<double> GlowRadiusProperty =
        AvaloniaProperty.Register<Chamfer, double>(nameof(GlowRadius));

    // The button behind the shape is what the mouse hits (its template's own rectangle), never the ring or the glow.
    public Chamfer() => IsHitTestVisible = false;

    static Chamfer() => AffectsRender<Chamfer>(CutProperty, FillProperty, LineProperty, TopLightProperty, RingProperty,
                                               RingThicknessProperty, RingOffsetProperty, InsetProperty, GlowProperty,
                                               GlowRadiusProperty);

    public double Inset { get => GetValue(InsetProperty); set => SetValue(InsetProperty, value); }
    public Color Glow { get => GetValue(GlowProperty); set => SetValue(GlowProperty, value); }
    public double GlowRadius { get => GetValue(GlowRadiusProperty); set => SetValue(GlowRadiusProperty, value); }

    public double Cut { get => GetValue(CutProperty); set => SetValue(CutProperty, value); }
    public IBrush? Fill { get => GetValue(FillProperty); set => SetValue(FillProperty, value); }
    public IBrush? Line { get => GetValue(LineProperty); set => SetValue(LineProperty, value); }
    public IBrush? TopLight { get => GetValue(TopLightProperty); set => SetValue(TopLightProperty, value); }
    public IBrush? Ring { get => GetValue(RingProperty); set => SetValue(RingProperty, value); }
    public double RingThickness
    {
        get => GetValue(RingThicknessProperty);
        set => SetValue(RingThicknessProperty, value);
    }
    public double RingOffset { get => GetValue(RingOffsetProperty); set => SetValue(RingOffsetProperty, value); }

    // The polygon grown by d on every side (d < 0 shrinks it); the cuts stay at 45 degrees.
    public static StreamGeometry Shape(Size s, double cut, double d)
    {
        // tan(22.5 deg): a 45 degree edge moves by d * (sqrt2 - 1)
        double w = s.Width, h = s.Height, k = d * 0.41421356;
        var g = new StreamGeometry();
        using (var c = g.Open()) {
            c.BeginFigure(new Point(-d, -d), true);
            c.LineTo(new Point(w - cut + k, -d));
            c.LineTo(new Point(w + d, cut - k));
            c.LineTo(new Point(w + d, h + d));
            c.LineTo(new Point(cut - k, h + d));
            c.LineTo(new Point(-d, h - cut + k));
            c.EndFigure(true);
        }
        return g;
    }

    public override void Render(DrawingContext ctx)
    {
        double i = Inset;
        var size = new Size(Bounds.Width - 2 * i, Bounds.Height - 2 * i);
        if (size.Width <= 0 || size.Height <= 0)
            return;
        using var _ = ctx.PushTransform(Matrix.CreateTranslation(i, i));
        // The glow (CSS box-shadow / drop-shadow blur): rings of falling alpha outside the shape, under the fill.
        if (GlowRadius > 0 && Glow.A > 0) {
            const int steps = 12;
            for (int s = steps; s >= 1; s--) {
                double d = GlowRadius * s / steps, f = 1 - (double)s / (steps + 1);
                byte a = (byte)(Glow.A * f * f * 0.35);
                ctx.DrawGeometry(null, new Pen(new SolidColorBrush(Color.FromArgb(a, Glow.R, Glow.G, Glow.B)),
                                               GlowRadius / steps * 2.2), Shape(size, Cut, d));
            }
        }
        if (Fill != null)
            ctx.DrawGeometry(Fill, null, Shape(size, Cut, 0));
        if (TopLight != null)
            ctx.DrawLine(new Pen(TopLight, 1), new Point(1, 1.5), new Point(size.Width - Cut, 1.5));
        if (Line != null)
            ctx.DrawGeometry(null, new Pen(Line, 1), Shape(size, Cut, -0.5));
        if (Ring != null && RingThickness > 0)
            ctx.DrawGeometry(null, new Pen(Ring, RingThickness), Shape(size, Cut, RingOffset));
    }
}
