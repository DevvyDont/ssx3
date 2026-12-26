#ifndef INTERSECT_INTERSECT_H
#define INTERSECT_INTERSECT_H

struct cWorldIntersectType;
struct t4Vector;
struct tBoundBox;
struct tInstanceRecord;
struct tIntersectInfo;
struct tSplineSegmentRecord;

// intersect::instanceIntersect's flags (names ours): the meshes of an object that have a surface to ride on, the
// others, or both.
enum { kIntersect_Solid = 1, kIntersect_Ridable = 2, kIntersect_All = 3 };

namespace intersect {

// Tests a shape against one object, up to num hits; how many there are.
int instanceIntersect(cWorldIntersectType& intersectType, tInstanceRecord* pInst, tIntersectInfo* intInfo, int num,
                      int flags);

// Finds the point of a spline's segment nearest to intersectpos and records it when it is nearer than the last hit.
void staticSplineSegmentIntersect(tSplineSegmentRecord* pSplineSeg, const tBoundBox& box, const t4Vector& intersectpos,
                                  bool& hit, float& intersectdist, tIntersectInfo* intersectinfo);

} // namespace intersect

#endif /* INTERSECT_INTERSECT_H */
