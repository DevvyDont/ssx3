// Gamepads through SDL3 on the UI thread: SDL's events are polled at 60 Hz and turned into the launcher's actions
// (move the focus, select, back). SDL does not run the Win32 message loop here (Avalonia does), and input counts only
// while the launcher's window is active: a pad press in the game must never press Play behind it.
// Round LC1: the pad behind each press is known (the last one used), with its family for the prompts; a pad that goes
// away (unplugged, asleep) is closed and reported, so its prompts go too.
using Avalonia.Threading;

namespace SSX3Plus.Launcher.Pad;

/// <summary>The launcher's actions, from a pad or the keyboard (DESIGN.md 4.5's navigation).</summary>
public enum PadAction { Up, Down, Left, Right, Select, Back, Settings, TabLeft, TabRight }

public sealed unsafe class PadInput : IDisposable
{
    readonly Func<bool> _active;
    readonly Action<PadAction, PadFamily> _act;
    readonly Action? _gone;
    readonly Action<string> _log;
    readonly DispatcherTimer? _timer;
    readonly bool _virtualOnly;
    readonly Dictionary<uint, (nint Pad, PadFamily Family)> _pads = [];     // the open pads by instance id
    readonly Dictionary<uint, nint> _virtual = [];                          // the self-test's
    uint _used;                   // the last pad used (0: none, or it went away)
    int _stickDir = -1;           // the left stick's held direction (PadAction), -1 none
    uint _stickPad;               // whose stick
    long _stickNext;              // when it repeats (ms)

    public bool Available { get; }

    /// <param name="active">whether the window is active: a press counts only then</param>
    /// <param name="act">one action and the family of the pad it came from</param>
    /// <param name="log">the launcher's log</param>
    /// <param name="gone">the last pad used went away (unplugged, asleep)</param>
    /// <param name="virtualOnly">a hidden test run (--background): SDL opens no real controller of the PC</param>
    public PadInput(Func<bool> active, Action<PadAction, PadFamily> act, Action<string> log, Action? gone = null,
                    bool virtualOnly = false)
    {
        _active = active; _act = act; _log = log; _gone = gone; _virtualOnly = virtualOnly;
        try {
            if (virtualOnly) {      // none of the PC's pads is opened: only the self-test's virtual ones exist
                _log("pad: a test run: no controller of this PC is opened");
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
                Added(which);
            } else if (type == Sdl.EventGamepadRemoved) {
                Removed(which);
            } else if (type == Sdl.EventGamepadButtonDown) {
                int button = ev[20];
                PadAction? a = button switch {
                    Sdl.ButtonDpadUp => PadAction.Up, Sdl.ButtonDpadDown => PadAction.Down,
                    Sdl.ButtonDpadLeft => PadAction.Left, Sdl.ButtonDpadRight => PadAction.Right,
                    Sdl.ButtonSouth => PadAction.Select, Sdl.ButtonEast => PadAction.Back,
                    Sdl.ButtonNorth => PadAction.Settings,
                    Sdl.ButtonLeftShoulder => PadAction.TabLeft, Sdl.ButtonRightShoulder => PadAction.TabRight,
                    _ => null };
                if (a is { } act)
                    Fire(which, act, $"button {button}");
            } else if (type == Sdl.EventGamepadAxisMotion) {
                int axis = ev[20];
                short v = *(short*)(ev + 24);
                if (axis is Sdl.AxisLeftX or Sdl.AxisLeftY)
                    Stick(which, axis, v);
            }
        }
        if (_stickDir >= 0 && Environment.TickCount64 >= _stickNext) {
            _stickNext = Environment.TickCount64 + 120;
            Fire(_stickPad, (PadAction)_stickDir, "stick repeat");
        }
    }

    void Added(uint which)
    {
        if (_virtualOnly && !_virtual.ContainsKey(which)) {     // (a driver without a hint of its own)
            _log($"pad: added {which}: not one of the test's: left alone");
            return;
        }
        nint pad = _pads.TryGetValue(which, out var had) ? had.Pad : Sdl.OpenGamepad(which);
        if (pad == 0) {
            _log($"pad: added {which}: open failed: {Sdl.Str(Sdl.GetError())}");
            return;
        }
        int type = Sdl.GetGamepadType(pad);
        var family = PadPrompts.OfType(type);
        _pads[which] = (pad, family);
        _log($"pad: added {which}: {Sdl.Str(Sdl.GetGamepadName(pad))} (SDL type {type}: {family})");
    }

    void Removed(uint which)
    {
        if (!_pads.Remove(which, out var p))
            return;
        Sdl.CloseGamepad(p.Pad);
        _log($"pad: removed {which}" + (_used == which ? " (the last one used)" : ""));
        if (_stickPad == which)
            _stickDir = -1;
        if (_used == which) {
            _used = 0;
            _gone?.Invoke();
        }
    }

    void Stick(uint which, int axis, short v)
    {
        const int on = 16000, off = 9000;         // a dead zone with hysteresis
        int dir = axis == Sdl.AxisLeftX ? (v > on ? (int)PadAction.Right : v < -on ? (int)PadAction.Left : -1)
                                        : (v > on ? (int)PadAction.Down : v < -on ? (int)PadAction.Up : -1);
        bool released = Math.Abs((int)v) < off;
        if (dir >= 0 && (dir != _stickDir || which != _stickPad)) {
            _stickDir = dir;
            _stickPad = which;
            _stickNext = Environment.TickCount64 + 400;
            Fire(which, (PadAction)dir, "stick");
        } else if (released && _stickDir >= 0 && which == _stickPad
                   && (axis == Sdl.AxisLeftX) == (_stickDir is (int)PadAction.Left or (int)PadAction.Right)) {
            _stickDir = -1;
        }
    }

    void Fire(uint which, PadAction a, string why)
    {
        if (!_active() && !IgnoreFocusRule) {
            _log($"pad: {a} ({why}) ignored: the window is not active");
            return;
        }
        var family = _pads.TryGetValue(which, out var p) ? p.Family : PadFamily.Xbox;
        if (_used != which)
            _log($"pad: {which} is used now ({family})");
        _used = which;
        _log($"pad: {a} ({why})");
        _act(a, family);
    }

    /// <summary>The self-test's virtual gamepad (SDL_AttachVirtualJoystick, typed as a gamepad: SDL maps its buttons);
    /// <paramref name="vendor"/> and <paramref name="product"/> make SDL name its type. -> its instance id, 0 on a
    /// failure.</summary>
    public uint AttachVirtual(ushort vendor = 0, ushort product = 0)
    {
        var name = System.Text.Encoding.UTF8.GetBytes("SSX3+ launcher test pad\0");
        uint id;
        fixed (byte* n = name) {
            var d = new Sdl.VirtualJoystickDesc {
                Version = (uint)sizeof(Sdl.VirtualJoystickDesc), Type = 1 /* SDL_JOYSTICK_TYPE_GAMEPAD */,
                VendorId = vendor, ProductId = product,
                NAxes = 6, NButtons = 15, ButtonMask = 0x7FFF, AxisMask = 0x3F, Name = n };
            id = Sdl.AttachVirtualJoystick(&d);
        }
        _log($"pad: virtual pad attached: id {id}, {vendor:X4}:{product:X4}, desc {sizeof(Sdl.VirtualJoystickDesc)} "
             + "bytes" + (id == 0 ? ", " + Sdl.Str(Sdl.GetError()) : ""));
        nint stick = id != 0 ? Sdl.OpenJoystick(id) : 0;
        if (stick != 0)
            _virtual[id] = stick;
        return stick != 0 ? id : 0;
    }

    /// <summary>The self-test: the virtual pad goes away, as a pad unplugged or asleep does.</summary>
    public bool DetachVirtual(uint id)
    {
        if (!_virtual.Remove(id, out var stick))
            return false;
        Sdl.CloseJoystick(stick);
        return Sdl.DetachVirtualJoystick(id);
    }

    public void Press(uint id, int button, bool down) => Sdl.SetJoystickVirtualButton(_virtual[id], button, down);

    public void Dispose()
    {
        _timer?.Stop();
        if (Available)
            Sdl.Quit();
    }
}
