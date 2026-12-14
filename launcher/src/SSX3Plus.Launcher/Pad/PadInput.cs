// Gamepads through SDL3 on the UI thread: SDL's events are polled at 60 Hz and turned into the launcher's actions
// (move the focus, select, back). SDL does not run the Win32 message loop here (Avalonia does), and input counts only
// while the launcher's window is active: a pad press in the game must never press Play behind it.
using Avalonia.Input;
using Avalonia.Threading;

namespace SSX3Plus.Launcher.Pad;

/// <summary>The launcher's actions, from a pad or the keyboard (DESIGN.md 4.5's navigation).</summary>
public enum PadAction { Up, Down, Left, Right, Select, Back, Settings, Notes, TabLeft, TabRight }

public sealed unsafe class PadInput : IDisposable
{
    readonly Func<bool> _active;
    readonly Action<PadAction> _act;
    readonly Action<string> _log;
    readonly DispatcherTimer? _timer;
    nint _virtualJoystick;
    int _stickDir = -1;           // the left stick's held direction (PadAction), -1 none
    long _stickNext;              // when it repeats (ms)

    public bool Available { get; }

    public PadInput(Func<bool> active, Action<PadAction> act, Action<string> log, bool virtualOnly = false)
    {
        _active = active; _act = act; _log = log;
        try {
            if (virtualOnly) {      // the self-test: SDL opens no real controller (none of the PC's pads is touched)
                foreach (var h in new[] { "SDL_JOYSTICK_HIDAPI", "SDL_JOYSTICK_RAWINPUT", "SDL_JOYSTICK_WGI",
                                          "SDL_JOYSTICK_DIRECTINPUT", "SDL_JOYSTICK_GAMEINPUT", "SDL_XINPUT_ENABLED" })
                    Sdl.SetHint(h, "0");
            }
            Sdl.SetHint("SDL_WINDOWS_ENABLE_MESSAGELOOP", "0");
            Sdl.SetHint("SDL_JOYSTICK_ALLOW_BACKGROUND_EVENTS", "1");
            Available = Sdl.Init(Sdl.InitGamepad);
            _log(Available ? "pad: SDL3 gamepads on" : "pad: SDL_Init failed: " + Sdl.Str(Sdl.GetError()));
        } catch (Exception e) when (e is DllNotFoundException or EntryPointNotFoundException) {
            _log("pad: no SDL3 (" + e.GetType().Name + "); keyboard and mouse only");
        }
        if (Available) {
            _timer = new DispatcherTimer(TimeSpan.FromMilliseconds(16), DispatcherPriority.Input, (_, _) => Poll());
            _timer.Start();
        }
    }

    public bool IgnoreFocusRule { get; set; }    // the self-test: the window may not be in front

    void Poll()
    {
        byte* ev = stackalloc byte[128];          // SDL_Event is a 128-byte union
        while (Sdl.PollEvent(ev)) {
            uint type = *(uint*)ev;
            uint which = *(uint*)(ev + 16);
            if (type == Sdl.EventGamepadAdded) {
                nint pad = Sdl.OpenGamepad(which);
                _log($"pad: added {which}: "
                     + (pad != 0 ? Sdl.Str(Sdl.GetGamepadName(pad)) : "open failed: " + Sdl.Str(Sdl.GetError())));
            } else if (type == Sdl.EventGamepadButtonDown) {
                int button = ev[20];
                PadAction? a = button switch {
                    Sdl.ButtonDpadUp => PadAction.Up, Sdl.ButtonDpadDown => PadAction.Down,
                    Sdl.ButtonDpadLeft => PadAction.Left, Sdl.ButtonDpadRight => PadAction.Right,
                    Sdl.ButtonSouth => PadAction.Select, Sdl.ButtonEast => PadAction.Back,
                    Sdl.ButtonNorth => PadAction.Settings, Sdl.ButtonWest => PadAction.Notes,
                    Sdl.ButtonLeftShoulder => PadAction.TabLeft, Sdl.ButtonRightShoulder => PadAction.TabRight,
                    _ => null };
                if (a is { } act)
                    Fire(act, $"button {button}");
            } else if (type == Sdl.EventGamepadAxisMotion) {
                int axis = ev[20];
                short v = *(short*)(ev + 24);
                if (axis is Sdl.AxisLeftX or Sdl.AxisLeftY)
                    Stick(axis, v);
            }
        }
        if (_stickDir >= 0 && Environment.TickCount64 >= _stickNext) {
            _stickNext = Environment.TickCount64 + 120;
            Fire((PadAction)_stickDir, "stick repeat");
        }
    }

    void Stick(int axis, short v)
    {
        const int on = 16000, off = 9000;         // a dead zone with hysteresis
        int dir = axis == Sdl.AxisLeftX ? (v > on ? (int)PadAction.Right : v < -on ? (int)PadAction.Left : -1)
                                        : (v > on ? (int)PadAction.Down : v < -on ? (int)PadAction.Up : -1);
        bool released = Math.Abs((int)v) < off;
        if (dir >= 0 && dir != _stickDir) {
            _stickDir = dir;
            _stickNext = Environment.TickCount64 + 400;
            Fire((PadAction)dir, "stick");
        } else if (released && _stickDir >= 0
                   && (axis == Sdl.AxisLeftX) == (_stickDir is (int)PadAction.Left or (int)PadAction.Right)) {
            _stickDir = -1;
        }
    }

    void Fire(PadAction a, string why)
    {
        if (!_active() && !IgnoreFocusRule) {
            _log($"pad: {a} ({why}) ignored: the window is not active");
            return;
        }
        _log($"pad: {a} ({why})");
        _act(a);
    }

    // The self-test's virtual gamepad (SDL_AttachVirtualJoystick, typed as a gamepad: SDL maps its buttons).
    public bool AttachVirtual()
    {
        var name = System.Text.Encoding.UTF8.GetBytes("SSX3+ launcher test pad\0");
        fixed (byte* n = name) {
            var d = new Sdl.VirtualJoystickDesc {
                Version = (uint)sizeof(Sdl.VirtualJoystickDesc), Type = 1 /* SDL_JOYSTICK_TYPE_GAMEPAD */,
                NAxes = 6, NButtons = 15, ButtonMask = 0x7FFF, AxisMask = 0x3F, Name = n };
            uint id = Sdl.AttachVirtualJoystick(&d);
            _log($"pad: virtual pad attached: id {id}, desc {sizeof(Sdl.VirtualJoystickDesc)} bytes"
                 + (id == 0 ? ", " + Sdl.Str(Sdl.GetError()) : ""));
            _virtualJoystick = id != 0 ? Sdl.OpenJoystick(id) : 0;
        }
        return _virtualJoystick != 0;
    }

    public void Press(int button, bool down) => Sdl.SetJoystickVirtualButton(_virtualJoystick, button, down);

    public void Dispose()
    {
        _timer?.Stop();
        if (Available)
            Sdl.Quit();
    }
}
