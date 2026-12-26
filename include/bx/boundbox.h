#ifndef BX_BOUNDBOX_H
#define BX_BOUNDBOX_H

#include "bx/math3d.h"
#include "layout.h"

// A box along the axes, by its two corners.
struct tBoundBox {
    t4Vector MinPoint;
    t4Vector MaxPoint;

    tBoundBox() {}
    tBoundBox(const t4Vector& min, const t4Vector& max) : MinPoint(min), MaxPoint(max) {}

    tBoundBox(const t3Vector& min, const t3Vector& max) : MinPoint(min, 1.0f), MaxPoint(max, 1.0f) {}

    t4Vector getCenter() const { return (MinPoint + MaxPoint) * 0.5f; }

    // Makes the box just large enough to hold the point too.
    void add(const t4Vector& point)
    {
        if (point.x < MinPoint.x)
            MinPoint.x = point.x;
        if (point.y < MinPoint.y)
            MinPoint.y = point.y;
        if (point.z < MinPoint.z)
            MinPoint.z = point.z;
        if (point.x > MaxPoint.x)
            MaxPoint.x = point.x;
        if (point.y > MaxPoint.y)
            MaxPoint.y = point.y;
        if (point.z > MaxPoint.z)
            MaxPoint.z = point.z;
    }

    // Grows it by size on every side.
    void expand(float size)
    {
        t4Vector border(size, size, size, 0.0f);
        MinPoint -= border;
        MaxPoint += border;
    }

    // Whether the two overlap or touch (EA's spelling).
    bool isOverlaping(const t3Vector& imin, const t3Vector& imax) const
    {
        return MinPoint.x <= imax.x && MaxPoint.x >= imin.x && MinPoint.y <= imax.y && MaxPoint.y >= imin.y
            && MinPoint.z <= imax.z && MaxPoint.z >= imin.z;
    }
    bool isOverlaping(const tBoundBox& b) const
    {
        return MinPoint.x <= b.MaxPoint.x && MaxPoint.x >= b.MinPoint.x && MinPoint.y <= b.MaxPoint.y
            && MaxPoint.y >= b.MinPoint.y && MinPoint.z <= b.MaxPoint.z && MaxPoint.z >= b.MinPoint.z;
    }
};

CHECK_OFFSET(tBoundBox, MinPoint, 0x00);
CHECK_OFFSET(tBoundBox, MaxPoint, 0x10);
CHECK_SIZE(tBoundBox, 0x20);

#endif /* BX_BOUNDBOX_H */
