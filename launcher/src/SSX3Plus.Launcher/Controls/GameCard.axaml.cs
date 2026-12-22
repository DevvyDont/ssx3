// Round LC1: a game's card (Settings > Games): see the .axaml. What each state shows is MainWindow.Games.cs's.
using Avalonia.Controls;
using Avalonia.Media;

namespace SSX3Plus.Launcher.Controls;

/// <summary>What a card's main button does.</summary>
public enum CardAction { None, ChooseDisc, Add }

/// <summary>A card's texts and buttons: <paramref name="Main"/> "" hides the main button, <paramref name="Progress"/>
/// null the bar; <paramref name="DiscPath"/> is the file line's tooltip.</summary>
public sealed record CardView(string Name, string DotBrush, string Status, string Disc, string DiscPath, string Main,
                              CardAction Action, bool Change, bool Remove, bool Finish, double? Progress, bool Enabled);

public partial class GameCard : UserControl
{
    public GameCard()
    {
        InitializeComponent();
        Main.Click += (_, _) => MainClick?.Invoke(_action);
        Finish.Click += (_, _) => FinishClick?.Invoke();
        Change.Click += (_, _) => ChangeClick?.Invoke();
        Remove.Click += (_, _) => RemoveClick?.Invoke();
    }

    CardAction _action;

    public event Action<CardAction>? MainClick;
    public event Action? FinishClick, ChangeClick, RemoveClick;

    public void Show(CardView v, Func<string, IBrush> brush)
    {
        _action = v.Action;
        GameName.Text = v.Name;
        Dot.Fill = brush(v.DotBrush);
        Status.Text = v.Status;
        Disc.Text = v.Disc;
        Disc.IsVisible = v.Disc.Length > 0;
        ToolTip.SetTip(Disc, v.DiscPath.Length > 0 ? v.DiscPath : null);
        Main.Content = v.Main;
        Main.IsVisible = v.Main.Length > 0;
        Change.IsVisible = v.Change;
        Remove.IsVisible = v.Remove;
        Finish.IsVisible = v.Finish;
        Main.IsEnabled = Change.IsEnabled = Remove.IsEnabled = v.Enabled;
        Bar.IsVisible = v.Progress is not null;
        Fill.Value = v.Progress ?? 0;
    }
}
