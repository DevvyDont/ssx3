#ifndef UNITS_H
#define UNITS_H

/* EA's two conversions (On Tour names them). Their rounding shows in the game's numbers: deg2rad(90.0f) is 1.5707965,
 * not pi / 2. Macros, so that they are constants in every build. */
#define deg2rad(degrees) ((degrees) * (3.1415927f * (1.0f / 180.0f)))
#define rad2deg(radians) ((radians) * (180.0f / 3.1415927f))
#define kph2cps(kph) ((kph) * (1000.0f / 36.0f)) /* a world unit is a centimetre */
#define cps2kph(cps) ((cps) * 0.036f)

#endif
