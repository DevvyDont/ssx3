#ifndef AI_ALL_IN_ONE_AI_H
#define AI_ALL_IN_ONE_AI_H

// The constants of ai/ that are computed when the program starts (__sti__all_in_one_ai_cpp,
// ai/all_in_one_ai_begin.cpp).

#include "util/cfm_sav.h"
#include "worldpainter/regiontypes.h"

// tAnimID (animation/animid.h) as its constructor makes it.
struct tAnimIDWord {
    unsigned int id : 8;
    int value : 24;
    tAnimIDWord(int n) { id = n; value = n; }
};

// Four points of a curve; nothing reads the nine that are made here.
struct tUnreadCurve {
    float x0, y0, x1, y1, x2, y2, x3, y3;

    void set(float ax, float ay, float bx, float by, float cx, float cy, float dx, float dy)
    {
        x0 = ax; y0 = ay; x1 = bx; y1 = by; x2 = cx; y2 = cy; x3 = dx; y3 = dy;
    }
};

extern tUnreadCurve kUnreadCurve1, kUnreadCurve2, kUnreadCurve3, kUnreadCurve4, kUnreadCurve5, kUnreadCurve6,
                    kUnreadCurve7, kUnreadCurve8, kUnreadCurve9;
CFM_SAV_DECLARE(ai)
WPR_DECLARE(ai)

#endif // AI_ALL_IN_ONE_AI_H
