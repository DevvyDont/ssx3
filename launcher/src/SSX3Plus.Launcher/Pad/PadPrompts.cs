// Round LC1: a controller's own button pictures. The launcher follows the game's rules (docs/port/INPUT.md "Button
// prompts"): the family by SDL's gamepad type (a pad SDL can't name reads as Xbox), overridden by the game's Button
// prompts setting when it names a controller; the face buttons by position, each with the label printed there, so on a
// Switch controller B (the bottom button) selects and A (the right one) goes back, as in the game's menus. The pictures
// are cut from the game's prompt atlases (Assets/Prompts/pads.png: tools/prompts.py).
using Avalonia;
using Avalonia.Media.Imaging;
using Avalonia.Platform;

namespace SSX3Plus.Launcher.Pad;

/// <summary>The controller families: the first four have pictures of their own (pads.png's rows, in this order); a
/// GameCube controller draws the Xbox letters where its own are.</summary>
public enum PadFamily { Xbox, Ps4, Ps5, Switch, GameCube }

/// <summary>What a prompt names: a button by its position, or both shoulders (the tabs).</summary>
public enum PadButton { South, East, North, Shoulders }

public static class PadPrompts
{
    const int Cell = 128;
    // pads.png's columns
    const int A = 0, B = 1, X = 2, Y = 3, L1 = 4, R1 = 5;

    static readonly Dictionary<(PadFamily, int), CroppedBitmap> Cut = [];
    static Bitmap? _sheet;

    /// <summary>SDL_GamepadType to its family (host/plat/input.c DeviceOfType; PS3 and the game's PS2 pictures draw as
    /// PS4's, the same symbols).</summary>
    public static PadFamily OfType(int sdlType) => sdlType switch {
        Sdl.TypePs3 or Sdl.TypePs4 => PadFamily.Ps4,
        Sdl.TypePs5 => PadFamily.Ps5,
        Sdl.TypeSwitchPro or Sdl.TypeJoyconLeft or Sdl.TypeJoyconRight or Sdl.TypeJoyconPair => PadFamily.Switch,
        Sdl.TypeGameCube => PadFamily.GameCube,
        _ => PadFamily.Xbox,
    };

    /// <summary>The game's button_prompts (settings.ini) as a family; null: auto, the keyboard, or no such
    /// line.</summary>
    public static PadFamily? OfSetting(string? value) => value switch {
        "xbox" => PadFamily.Xbox, "ps4" or "ps2" => PadFamily.Ps4, "ps5" => PadFamily.Ps5,
        "switch" => PadFamily.Switch, _ => null };

    // The columns of a button's pictures: Switch has B at the bottom, A right and X at the top; GameCube A, X and Y
    static int[] Columns(PadFamily f, PadButton b) => b switch {
        PadButton.South => [f == PadFamily.Switch ? B : A],
        PadButton.East => [f == PadFamily.Switch ? A : f == PadFamily.GameCube ? X : B],
        PadButton.North => [f == PadFamily.Switch ? X : Y],
        _ => [L1, R1],
    };

    /// <summary>The name printed on the button (the log, the tests, screen readers).</summary>
    public static string Name(PadFamily f, PadButton b)
    {
        string[] face = f is PadFamily.Ps4 or PadFamily.Ps5 ? ["Cross", "Circle", "Square", "Triangle"]
                                                            : ["A", "B", "X", "Y"];
        return b == PadButton.Shoulders
            ? f switch { PadFamily.Xbox => "LB RB", PadFamily.GameCube => "L R", PadFamily.Switch => "L R", _ => "L1 R1" }
            : face[Columns(f, b)[0]];
    }

    /// <summary>The button's pictures in family <paramref name="f"/>.</summary>
    public static IReadOnlyList<CroppedBitmap> Pictures(PadFamily f, PadButton b) =>
        [.. Columns(f, b).Select(c => Picture(f, c))];

    static CroppedBitmap Picture(PadFamily f, int column)
    {
        if (Cut.TryGetValue((f, column), out var p))
            return p;
        int row = f == PadFamily.GameCube ? 0 : (int)f;
        _sheet ??= new Bitmap(AssetLoader.Open(new Uri("avares://SSX3Plus/Assets/Prompts/pads.png")));
        return Cut[(f, column)] = new CroppedBitmap(_sheet, new PixelRect(column * Cell, row * Cell, Cell, Cell));
    }
}

/// <summary>One prompt of the bottom bar: the button's pictures, what it does.</summary>
public sealed record Prompt(IReadOnlyList<CroppedBitmap> Pictures, string Button, string Text)
{
    public static Prompt Of(PadFamily f, PadButton b, string text) =>
        new(PadPrompts.Pictures(f, b), PadPrompts.Name(f, b), text);
}
