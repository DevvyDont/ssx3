using Avalonia;
using Avalonia.Controls.ApplicationLifetimes;
using Avalonia.Markup.Xaml;

namespace SSX3Plus.Launcher;

public partial class App : Application
{
    public override void Initialize() => AvaloniaXamlLoader.Load(this);

    public override void OnFrameworkInitializationCompleted()
    {
        // The real launcher: its session (Program.Main made it) builds the window; the UI tests build their own.
        if (ApplicationLifetime is IClassicDesktopStyleApplicationLifetime desktop && Program.Session is { } s)
            desktop.MainWindow = s.CreateWindow(desktop);
        base.OnFrameworkInitializationCompleted();
    }
}
