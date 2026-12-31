// pc/net/edgemark.h: where a marker for something in the world stands on the screen (round COSCREEN; docs/online/
// CTM3_TECH.md 11): over it while it is in the picture, else near the picture's edge on its side, gliding round as the
// direction turns. Host build only. Pure: numbers in, numbers out, one step a frame in seconds (the same at any frame
// rate). Presentation only.
#ifndef PC_NET_EDGEMARK_H
#define PC_NET_EDGEMARK_H

/** One marker's motion between frames (zeroed: it starts at its place). */
struct PcEdgeMark {
    int on;                         ///< it was drawn in the frame before
    int edge;                       ///< at the edge (else over its point)
    float angle, turn;              ///< round the picture's middle, in radians (0 right, a quarter down), and a second
    float want;                     ///< the angle asked for in the frame before
    float offX, offY, offVx, offVy; ///< what is left of the way from its last place after a change of side
    float blend;                    ///< 0 over its point .. 1 at the edge (the size, the arrow)
    float low;                      ///< 0 .. 1: kept above the card at the bottom left
    float high;                     ///< the sign's bottom at the top left it keeps under (0 none), eased
    float x, y;                     ///< where it was drawn
    float shown;                    ///< its fade in, 0 .. 1
    float inFor;                    ///< back in the picture for so long (s)
};

struct PcEdgeMarkIn {
    float cam[3];                   ///< the point from the camera: right, up, ahead (any length)
    float x, y;                     ///< and in the 640 x 480 layout (with cam[2] at least near)
    float near;                     ///< nearer than this ahead of the camera it is not in the picture
    float halfW;                    ///< half the picture's width in the layout (320 at 4:3, 427 at 16:9)
    float textW, textH;             ///< half the text's size
    float under;                    ///< what stands under the text (the arrow)
    int card;                       ///< the card at the bottom left stands
    float sign;                     ///< the sign's bottom at the top left (0 none)
};

struct PcEdgeMarkOut {
    float x, y;                     ///< the text's middle at the edge, the point itself over it
    float edge;                     ///< 0 over its point .. 1 at the edge, eased
    float shown;                    ///< its fade in
    float dirX, dirY;               ///< where the arrow points (length 1; down over its point)
    float step;                     ///< this frame's way at the edge, in layout units
};

/// the most it moves at the edge, in layout units a second (the picture is 640 or 853 wide)
const float kPcEdgeMarkSpeed = 900.0f;

/** A frame @p dt seconds after the one before. */
void PcEdgeMarkStep(PcEdgeMark* m, const PcEdgeMarkIn& in, float dt, PcEdgeMarkOut* out);

#endif // PC_NET_EDGEMARK_H
