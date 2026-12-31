// pc/net/edgemark.cpp: a marker's place on the screen (round COSCREEN; pc/net/edgemark.h).
//
//  - The way round is a rounded frame inside the picture's edge that leaves the HUD its places: the meter at the right,
//    the clock and the combo at the top, the trick's name at the bottom, the corners by its roundness.
//  - The place on it is an angle. Ahead of the camera it is where the point would be past the edge; behind it turns
//    down to the bottom's middle, which both sides reach: something that crosses behind moves along the bottom and
//    never jumps from one side to the other.
//  - The angle follows as a damped spring in fixed small steps of time, its target moved evenly over the frame, so 60
//    and 240 frames a second give the same way. Its speed along the frame has a limit.
//  - Between the edge and the point itself the difference of the two places at the change shrinks to nothing: no jump,
//    and over its point the marker is exactly there.
#include <math.h>

#include "edgemark.h"

namespace {

const float kPi = 3.14159265f;
const float kStep = 1.0f / 480.0f;      ///< the spring's steps (s)
const float kGap = 0.4f;                ///< not drawn for so long: it starts at its place again
const float kFollow = 9.0f;             ///< the angle's spring (1/s): settled in about half a second
const float kSettle = 11.0f;            ///< the change of side's
const float kStay = 0.2f;               ///< back in the picture so long before it leaves the edge
const float kBlendTime = 0.25f, kFadeTime = 0.3f;
const float kArrow = 13.0f;             ///< from the text to the arrow's middle
const float kArrowHalf = 8.0f;
const float kMidX = 320.0f, kMidY = 240.0f;
/// kept free, from the picture's edges: the meter's column at the right; 640 x 480's rows at the top (the clock, the
/// combo) and the bottom (the trick's name; with the card or the sign there, clear of it)
const float kLeft = 22.0f, kRight = 92.0f, kTop = 84.0f, kBottom = 404.0f, kCardTop = 378.0f, kSignEnd = 142.0f;
const float kInside = 14.0f, kInBottom = 428.0f, kBack = 22.0f; ///< in the picture: so far from its edge (at the
                                                    ///< right and the bottom clear of the HUD); back in it: so much more

float Clamp(float v, float lo, float hi)
{
    return v < lo ? lo : v > hi ? hi : v;
}

float Smooth(float t)
{
    t = Clamp(t, 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}

float Wrap(float a)
{
    while (a > kPi)
        a -= 2.0f * kPi;
    while (a < -kPi)
        a += 2.0f * kPi;
    return a;
}

/** From the middle to a rounded frame with these four half sides, along (@p dx, @p dy). */
float Reach(float dx, float dy, float left, float right, float top, float bottom)
{
    const float u = fabsf(dx) / (dx < 0.0f ? left : right), v = fabsf(dy) / (dy < 0.0f ? top : bottom);
    return 1.0f / sqrtf(sqrtf(u * u * u * u + v * v * v * v));
}

void PathAt(const PcEdgeMarkIn& in, const PcEdgeMark& m, float angle, float* x, float* y)
{
    const float out = kArrow + kArrowHalf, dx = cosf(angle), dy = sinf(angle);
    const float bottom = kBottom + (kCardTop - kBottom) * Smooth(m.low);
    const float top = kTop + (kSignEnd - kTop) * Smooth(m.high);
    const float r = Reach(dx, dy, in.halfW - kLeft - out - in.textW, in.halfW - kRight - out - in.textW,
                          kMidY - top - out - in.textH, bottom - kMidY - out - in.textH);
    *x = kMidX + r * dx;
    *y = kMidY + r * dy;
}

/** The angle for the point (see the file's head). */
float AngleOf(const PcEdgeMarkIn& in, float last)
{
    const float len = sqrtf(in.cam[0] * in.cam[0] + in.cam[1] * in.cam[1] + in.cam[2] * in.cam[2]);
    if (!(len > 0.0f))
        return last;
    const float x = in.cam[0] / len, down = -in.cam[1] / len, back = Smooth(-in.cam[2] / len / 0.6f);
    const float y = down * (1.0f - back) + back;
    return fabsf(x) + fabsf(y) < 1e-3f ? last : atan2f(y, x);
}

bool InPicture(const PcEdgeMarkIn& in, bool was)
{
    const float m = was ? 0.0f : kBack;
    return in.cam[2] >= in.near && in.x >= kMidX - in.halfW + kInside + m && in.x <= kMidX + in.halfW - kRight - m
           && in.y >= kInside + m && in.y <= kInBottom - m;
}

} // namespace

void PcEdgeMarkStep(PcEdgeMark* m, const PcEdgeMarkIn& in, float dt, PcEdgeMarkOut* out)
{
    const bool fresh = !m->on || !(dt < kGap);
    const float want = AngleOf(in, m->want), wasX = m->x, wasY = m->y;
    const bool inside = InPicture(in, !fresh && !m->edge);
    dt = dt > 0.0f ? dt : 0.0f;
    const float inFor = inside ? m->inFor + dt : 0.0f;
    const bool edge = !inside || (!fresh && m->edge && inFor < kStay);     // (a glimpse does not take it off the edge)
    float x, y;
    if (fresh) {
        *m = PcEdgeMark();
        m->on = 1;
        m->edge = edge;
        m->angle = m->want = want;
        m->blend = edge ? 1.0f : 0.0f;
        m->low = in.card ? 1.0f : 0.0f;
        m->high = in.sign ? 1.0f : 0.0f;
        dt = 0.0f;
    }
    const bool turned = !fresh && edge != (m->edge != 0);
    if (turned && edge)
        m->angle = m->want = want, m->turn = 0.0f;      // (it left the picture there)
    m->edge = edge;
    PathAt(in, *m, m->angle, &x, &y);
    if (turned) {
        m->offX = wasX - (edge ? x : in.x);
        m->offY = wasY - (edge ? y : in.y);
        m->offVx = m->offVy = 0.0f;
    }
    // the steps: the angle after its target, the rest of a change of side to nothing
    const int steps = dt > 0.0f ? (int)ceilf(dt / kStep) : 0;
    const float h = steps ? dt / (float)steps : 0.0f, from = m->want, way = Wrap(want - from);
    for (int i = 1; i <= steps; i++) {
        const float px = x, py = y, pa = m->angle, ox = m->offX, oy = m->offY;
        m->low = Clamp(m->low + (in.card ? h : -h) / kBlendTime, 0.0f, 1.0f);
        m->high = Clamp(m->high + (in.sign ? h : -h) / kBlendTime, 0.0f, 1.0f);
        float err = Wrap(from + way * (float)i / (float)steps - m->angle);
        if (fabsf(err) > 2.6f && err * m->turn < 0.0f)
            err += err < 0.0f ? 2.0f * kPi : -2.0f * kPi;       // (almost opposite: on the way it already goes)
        m->turn += (kFollow * kFollow * err - 2.0f * kFollow * m->turn) * h;
        m->angle = Wrap(pa + m->turn * h);
        m->offVx += (-kSettle * kSettle * m->offX - 2.0f * kSettle * m->offVx) * h;
        m->offVy += (-kSettle * kSettle * m->offY - 2.0f * kSettle * m->offVy) * h;
        m->offX += m->offVx * h;
        m->offY += m->offVy * h;
        PathAt(in, *m, m->angle, &x, &y);
        // the limit: the whole step (the way along the frame and what is left of a change) cut to it
        const float sx = (edge ? x - px : 0.0f) + m->offX - ox, sy = (edge ? y - py : 0.0f) + m->offY - oy;
        const float len = sqrtf(sx * sx + sy * sy), most = kPcEdgeMarkSpeed * h;
        if (len > most) {
            const float k = most / len;
            if (edge) {
                m->angle = Wrap(pa + Wrap(m->angle - pa) * k);
                m->turn *= k;
                PathAt(in, *m, m->angle, &x, &y);
            }
            m->offX = ox + (m->offX - ox) * k, m->offY = oy + (m->offY - oy) * k;
            m->offVx *= k, m->offVy *= k;
        }
    }
    m->want = want;
    m->inFor = inFor;
    m->blend = Clamp(m->blend + (edge ? dt : -dt) / kBlendTime, 0.0f, 1.0f);
    m->shown = Clamp(m->shown + dt / kFadeTime, 0.0f, 1.0f);
    m->x = (edge ? x : in.x) + m->offX;
    m->y = (edge ? y : in.y) + m->offY;
    out->x = m->x, out->y = m->y;
    out->edge = Smooth(m->blend);
    out->shown = Smooth(m->shown);
    out->dirX = cosf(m->angle), out->dirY = sinf(m->angle);
    const float r = Reach(out->dirX, out->dirY, in.textW + kArrow, in.textW + kArrow, in.textH + kArrow,
                          in.textH + kArrow) * (1.0f + 0.25f * fabsf(out->dirX * out->dirY));  // (past the corners)
    out->arrowX = r * out->dirX, out->arrowY = r * out->dirY;
    const float dx = m->x - wasX, dy = m->y - wasY;
    out->step = fresh || !edge ? 0.0f : sqrtf(dx * dx + dy * dy);
}
