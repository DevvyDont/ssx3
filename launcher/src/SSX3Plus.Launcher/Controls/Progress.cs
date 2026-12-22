// A progress bar's filled part: Value (0 to 1) of the width it is given (round LC1: no fixed widths in the code).
using Avalonia;
using Avalonia.Controls;
using Avalonia.Media;

namespace SSX3Plus.Launcher.Controls;

public class Progress : Control
{
    static readonly IBrush Orange = new SolidColorBrush(Color.Parse("#FF6A22"));

    public static readonly StyledProperty<double> ValueProperty =
        AvaloniaProperty.Register<Progress, double>(nameof(Value));

    static Progress() => AffectsRender<Progress>(ValueProperty);

    public double Value { get => GetValue(ValueProperty); set => SetValue(ValueProperty, value); }

    public override void Render(DrawingContext ctx) =>
        ctx.FillRectangle(Orange, new Rect(0, 0, Bounds.Width * Math.Clamp(Value, 0, 1), Bounds.Height));
}
