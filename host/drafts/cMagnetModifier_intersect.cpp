extern const t4Vector t4vect_Zero;

// NOTE: a t3Vector built from a t4Vector's xyz (On Tour's t3Vector(const t4vect&) constructor; math3d.h's t3Vector has none).
struct t3VectorFrom4 : t3Vector {
    t3VectorFrom4(float ix, float iy, float iz)
    {
        x = ix;
        y = iy;
        z = iz;
    }
};

/**
 * Tests the query shape against the magnet's bound box (cWorldIntersectType::IsBoxInt) when flags bit 0 is set, and
 * fills every hit as an instance hit on the magnet's instance with no velocity.
 *
 * @param w  the intersection query shape
 * @param intInfo  receives the hits
 * @param num  the most hits to write
 * @param flags  the query flags (bit 0: test against objects)
 * @return the number of hits written to intInfo
 */
// NOTE: cMagnetModifier::intersect (cTransformModifier slot 21) is not declared in object/magnetmodifier.h yet.
extern "C" int cMagnetModifier_intersect(cMagnetModifier* self, cWorldIntersectType& w, tIntersectInfo* intInfo,
                                         int num, int flags)
{
    int n = 0;
    if (flags & 1) {
        n = w.IsBoxInt(t3VectorFrom4(self->BoundBox.MinPoint.x, self->BoundBox.MinPoint.y, self->BoundBox.MinPoint.z), t3VectorFrom4(self->BoundBox.MaxPoint.x, self->BoundBox.MaxPoint.y, self->BoundBox.MaxPoint.z), intInfo, num);
        for (int i = 0; i < n; i++) {
            tIntersectInfo* hit = &intInfo[i];
            hit->Inst = 0;
            hit->Mesh = -1;
            hit->HitType = 2;
            hit->Patch = 0;
            hit->Spline = 0;
            hit->Face = -1;
            hit->Seg = -1;
            hit->Stype = -1;
            hit->Ivel = t4vect_Zero;
            hit->Iangvel = t4vect_Zero;
            hit->T = 0.0f;
            hit->u = 0.0f;
            hit->v = 0.0f;
            hit->HitType = 1;
            hit->Inst = self->Instance;
            hit->Mesh = 0;
            hit->SphTree = 0;
            hit->Ivel = t4vect_Zero;
            hit->Iangvel = t4vect_Zero;
        }
    }
    return n;
}
