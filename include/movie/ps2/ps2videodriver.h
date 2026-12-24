#ifndef MOVIE_PS2_PS2VIDEODRIVER_H
#define MOVIE_PS2_PS2VIDEODRIVER_H

// movie/ps2/ps2videodriver.cpp: its functions and data outside a class.

#include "ealib/rcmpbase.h"
#include "movie/movieplayer.h"

class cPS2GraphicsMan;
struct RCMP_FRAME;

extern "C" int SSX_VD_floorLog2(int x);
extern "C" RCMP_VIDEO_DRIVER* SSX_VD_create(RCMP_DECODER* framesDecoder, RCMP_FRAME* firstFrame,
                                            cPS2GraphicsMan* graphicsMan, int drawLayer);

#endif // MOVIE_PS2_PS2VIDEODRIVER_H
