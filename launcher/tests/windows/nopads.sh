# Sourced by the Windows suites after they set WSLENV (round LC1): nothing they start (this launcher, an earlier one, a
# game) opens a controller of this PC. SDL reads its hints from the environment first; the pad self-test's virtual pads
# still work. (The launcher does the same by itself in a --background run since 1.4.0.)
for _h in SDL_JOYSTICK_HIDAPI SDL_JOYSTICK_RAWINPUT SDL_JOYSTICK_WGI SDL_JOYSTICK_DIRECTINPUT SDL_JOYSTICK_GAMEINPUT \
          SDL_XINPUT_ENABLED; do
    export "$_h=0" WSLENV="${WSLENV:-}:$_h/w"
done
