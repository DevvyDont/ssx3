<!-- Published copy of the working note port/STALLS.md (privacy-scrubbed and regenerated): do not edit it here. -->

# Stalls: device changes, display modes, window drags, our own UI loads (round ST, 2026-12-10)

Fork issue #47: hitches and audio scratching when a USB device is plugged in or out, when the window is resized, and
when our own UIs load (the online hub, the Graphics Options menu, the Track Packs selection). The transition zones'
hitches (#40) are in online/RESIDENCY.md section 7. Host only (host/plat, host/gfx); the PS2 build is untouched.

## 1. Why main's stalls are the sound's too

The sound is built by SNDDRV_thread, an EE thread (AUDIO.md): it runs only when main hands on the EE baton (a kernel
wait, a picture's GS wait: eekernel.c `HostGsWaitBegin`). Anything slow on main with the baton held stops the game and
the sound at once: the SDL device drains its queue (2-3 buffers of 10.7 ms) and then pulls silence (a short pull) until
main lets go: the hitch and the scratching come together.

## 2. How it was measured

Windows, the D3D11 client in a hidden 1920x1080 window, uncapped, render thread on, SDL audio at volume 0, the -O0
build; one game process. A scratch probe (never committed): a sampler thread that takes main's instruction pointer and
stack every 0.2 ms while main's frame beat is late, symbolized against the exe's and SDL's symbols; the sound thread's
alarm gaps; the audio device's pulls (short ones counted); SSX3_PERF_TIMES for the game frames. Cases scripted:
SSX3_PAD_SCRIPT through the menus, SDL's device notification called from a test hook (a USB arrival / removal as
Windows reports it), SSX3_WINDOW_RESIZE, SSX3_WINDOW_MOVELOOP (below), the hub through hub_check.sh.

## 3. The cases

| Case | Before | After |
|---|---|---|
| A USB device plugged in / out | main stalls 174 ms in SDL's event pump; the sound thread's gap 183 ms; 57 short pulls in a run with 3 changes | no stall over 40 ms; 1 short pull (at the start) |
| The Graphics Options menu's first opening | main stalls 794 ms; 79 short pulls | no stall; 0 short pulls |
| A window drag (a 2 s move loop) | game and sound stop for 2 s: the sound thread's gap 2,027 ms, 201 short pulls | the game waits, the sound goes on: longest gap 36 ms, 1 short pull |
| A resize (SDL_SetWindowSize to 1280x720) | no stall: the swap chain's resize is on the render thread (longest game frame 7.3 ms) | (unchanged) |
| The hub: sign-in, lobby, the track browser (18 course pictures) | no main stall over 35 ms on this PC; longest picture 17.6 ms | (unchanged) |
| Track Packs (Select Peak, one pack mounted) | no stall over 35 ms; 1 short pull (at the start) | (unchanged) |

**USB devices.** SDL updated the joysticks inside main's event pump with its joystick lock held. After any device
change Windows notifies SDL, and its next update re-enumerates DirectInput and HID devices there: 173-175 ms with
dinput8 and hid on main's stack, every time, whatever the device (a headset, a mouse). Now (host/plat/input.c) SDL's
automatic joystick update is off (`SDL_HINT_AUTO_UPDATE_JOYSTICKS`) and a pads thread updates the joysticks, opens and
closes the gamepads and reads them about a thousand times a second; main reads its copy (the links, under a spin lock)
and sends rumble and the player lights back through them. A long update on the pads thread is logged
("SDL's joystick update took N ms"). A virtual gamepad attached and removed mid-run is still found and loses its
player as before.

**Display modes.** SDL reads a monitor's fullscreen modes (Windows' display settings and DXGI, about 440 modes on the
user's main monitor) the first time they are asked for, then keeps them. The Graphics Options menu's resolution rows
asked for them on main. Now the window's monitor's modes are read when the window opens (0.86-0.88 s on the test
PC, before the game's loading; logged). Another monitor's are read when the Monitor row picks it (a stall then).

**Window drags.** While the window's edge or title bar is dragged Windows runs its own message loop inside main's event
pump until the button is released. Main held the baton through it. Now, when SDL's live-resize event comes from that
loop (`SDL_EVENT_WINDOW_EXPOSED`, data1 1, from a timer SDL sets in it) during the frame's pump, main hands the baton on
(`HostGsWaitBegin`) and takes it back after the loop (window.c `ModalWatch`): the game waits, the sound and the
loaders run on; the loop's length is logged. `SSX3_WINDOW_MOVELOOP=PUMP:MS` (a test switch) runs Windows' keyboard
move loop from that pump and ends it after MS; it works with a hidden window. `SSX3_GS_WAIT=0` turns the hand-over off
(the "before" row).

## 4. Open

- A drag that starts in the kernel's vblank pump (`PumpBeforeVblank`: main pumps the window in a kernel entry, or is
  woken for it) is not covered: main cannot hand the baton on from inside a kernel entry, so the game and the sound
  stop as before. With the render thread about half the pumps are those. Next step, not built: the kernel's pumps
  leave a message that starts a modal loop (a non-client button down on the caption or an edge, WM_SYSCOMMAND
  SC_MOVE / SC_SIZE) in the queue for the frame's pump (SDL's own message loop off,
  `SDL_HINT_WINDOWS_ENABLE_MESSAGELOOP`, and our loop that peeks before it removes). It needs a test with a real
  mouse on a visible window.
- A real USB change and a real mouse drag were not tried here (a hidden window, no device plugging): the playtest
  checks both (online/PLAYTEST.md (private notes)).
- Track Packs read their pictures from the pack mounts: with many packs on a slow drive the opening could stall;
  not seen with one pack.
- The steady state's cushion: a rare single short pull (128-384 bytes) also shows in quiet runs; the low-water mark
  (2 buffers) could go to 3 at 10.7 ms more latency. Not changed (the AU round owns the audio).
