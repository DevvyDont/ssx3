// The few SDL3 calls the launcher needs for gamepads, bound by hand to the pinned SDL3.dll (3.4.18, x86-64): no
// binding package (round LD2's spike). Source-generated (LibraryImport), so trimming and NativeAOT keep them.
using System.Runtime.InteropServices;

namespace SSX3Plus.Launcher.Pad;

internal static unsafe partial class Sdl
{
    const string Lib = "SDL3";
    public const uint InitGamepad = 0x00002000;
    public const uint EventGamepadAxisMotion = 0x650, EventGamepadButtonDown = 0x651, EventGamepadButtonUp = 0x652,
                      EventGamepadAdded = 0x653, EventGamepadRemoved = 0x654;
    public const int ButtonSouth = 0, ButtonEast = 1, ButtonWest = 2, ButtonNorth = 3, ButtonLeftShoulder = 9,
                     ButtonRightShoulder = 10, ButtonDpadUp = 11, ButtonDpadDown = 12, ButtonDpadLeft = 13,
                     ButtonDpadRight = 14;
    public const int AxisLeftX = 0, AxisLeftY = 1;
    // SDL_GamepadType (SDL_gamepad.h, 3.4.18)
    public const int TypePs3 = 4, TypePs4 = 5, TypePs5 = 6, TypeSwitchPro = 7, TypeJoyconLeft = 8, TypeJoyconRight = 9,
                     TypeJoyconPair = 10, TypeGameCube = 11;

    [StructLayout(LayoutKind.Sequential)]
    public struct VirtualJoystickDesc   // SDL_VirtualJoystickDesc: 136 bytes on 64-bit (SDL_joystick.h's assert)
    {
        public uint Version; public ushort Type, Padding, VendorId, ProductId, NAxes, NButtons, NBalls, NHats,
                                              NTouchpads, NSensors, Padding2a, Padding2b;
        public uint ButtonMask, AxisMask;
        public byte* Name; public void* Touchpads, Sensors, Userdata, Update, SetPlayerIndex, Rumble, RumbleTriggers,
                                        SetLed, SendEffect, SetSensorsEnabled, Cleanup;
    }

    [LibraryImport(Lib, EntryPoint = "SDL_Init")]
    [return: MarshalAs(UnmanagedType.U1)]
    public static partial bool Init(uint flags);
    [LibraryImport(Lib, EntryPoint = "SDL_SetHint", StringMarshalling = StringMarshalling.Utf8)]
    [return: MarshalAs(UnmanagedType.U1)] public static partial bool SetHint(string name, string value);
    [LibraryImport(Lib, EntryPoint = "SDL_PollEvent")]
    [return: MarshalAs(UnmanagedType.U1)]
    public static partial bool PollEvent(byte* ev);
    [LibraryImport(Lib, EntryPoint = "SDL_OpenGamepad")] public static partial nint OpenGamepad(uint id);
    [LibraryImport(Lib, EntryPoint = "SDL_CloseGamepad")] public static partial void CloseGamepad(nint pad);
    [LibraryImport(Lib, EntryPoint = "SDL_GetGamepadType")] public static partial int GetGamepadType(nint pad);
    [LibraryImport(Lib, EntryPoint = "SDL_GetGamepadName")] public static partial byte* GetGamepadName(nint pad);
    [LibraryImport(Lib, EntryPoint = "SDL_GetError")] public static partial byte* GetError();
    [LibraryImport(Lib, EntryPoint = "SDL_AttachVirtualJoystick")]
    public static partial uint AttachVirtualJoystick(VirtualJoystickDesc* desc);
    [LibraryImport(Lib, EntryPoint = "SDL_OpenJoystick")] public static partial nint OpenJoystick(uint id);
    [LibraryImport(Lib, EntryPoint = "SDL_CloseJoystick")] public static partial void CloseJoystick(nint joystick);
    [LibraryImport(Lib, EntryPoint = "SDL_DetachVirtualJoystick")]
    [return: MarshalAs(UnmanagedType.U1)]
    public static partial bool DetachVirtualJoystick(uint id);
    [LibraryImport(Lib, EntryPoint = "SDL_SetJoystickVirtualButton")]
    [return: MarshalAs(UnmanagedType.U1)]
    public static partial bool SetJoystickVirtualButton(nint joystick, int button,
                                                        [MarshalAs(UnmanagedType.U1)] bool down);

    [LibraryImport(Lib, EntryPoint = "SDL_Quit")]
    public static partial void Quit();

    public static string Str(byte* s) => s == null ? "" : Marshal.PtrToStringUTF8((nint)s) ?? "";
}
