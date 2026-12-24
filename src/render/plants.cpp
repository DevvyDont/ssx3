#include "common.h"
#include "eefpu.h"
#include "vu0.h"
#include "bx/math3d.h"
#include "render/ps2lightman.h"
#include "render/font.h"
#include "render/ps2graphicsman.h"
#include "visualfx/visualeffectsman.h"
#include "units.h"
#include "bx/mathconst.h"
#include "bx/ps2main.h"

//100%
INCLUDE_ASM("render/plants", cPlants_update);
#ifdef SKIP_ASM
extern float t4vect_ZAxis_view[3] __asm__("t4vect_ZAxis");


/**
 * Rebuilds the eight plant sway matrices cPlants::m_meshDeformationMatrixList[0..7] from the cPlants tweak values and
 * the frame count.
 *
 * With t = vtable slot 114 (getCurrentFrameCount) and f = i / 8 for matrix i: sway = cPlants::m_SwayAmplitude ("Sway
 * Amplitude") * sin(f + t * cPlants::m_SwayFrequency / 600) + cPlants::m_SwayOffset; branch =
 * cPlants::m_BranchAmplitude * sin(f * cPlants::m_BranchFrequency2 / 600 + sin(f + t * cPlants::m_BranchFrequency /
 * 600)); angle = cPlants::m_RotationAmplitude * sin(f + t * cPlants::m_RotationFrequency / 600).
 *
 * Each matrix is S * R (row vectors): S is an identity whose z row adds sway * (sin, cos) of cPlants::m_SwayDirection
 * ("Sway Direction", degrees) to x and y, so a point moves in proportion to its height; R is a rotation by angle about
 * t4vect_ZAxis whose z column adds branch * (x sin + y cos) of cPlants::m_BranchDirection ("Branch Direction"). Note:
 * cPlants::m_BranchFrequency2 multiplies f rather than the time, so the outer branch sine moves only through its inner
 * sine. Slot 2 of vtable cPlants_vtbl (the object allocated as "Plants").
 */
void cPlants::update()
{
    t4Matrix branchMat;
    t4Matrix rotMat;
    t4Matrix product;
    float sinAngle;
    float cosAngle;
    cPS2GraphicsMan* ps2GraphicsMan = cGraphicsMan_TheGraphicsMan;
    float frameClock = (float)ps2GraphicsMan->getCurrentFrameCount();
    int i;
    for (i = 0; i < 8; i++) {
        t4Matrix* pm = &branchMat;
        float fi = (float)i * 0.125f;
        float amp = cPlants::m_SwayAmplitude * fSin(
                fi + frameClock * (float)cPlants::m_SwayFrequency * (1.0f / 600.0f)) + cPlants::m_SwayOffset;
        float branchPhase = fSin(fi + frameClock * cPlants::m_BranchFrequency * (1.0f / 600.0f));
        float amp2 = cPlants::m_BranchAmplitude * fSin(
                fi * cPlants::m_BranchFrequency2 * (1.0f / 600.0f) + branchPhase);
        float angle = cPlants::m_RotationAmplitude * fSin(
                fi + frameClock * cPlants::m_RotationFrequency * 0.0016666667f);
        Mat4CopySetReorderVolatile(&branchMat, &t4mat_Identity);
        fSinCos(&sinAngle, &cosAngle, angle);
        float tc = 1.0f - cosAngle;
        float x = t4vect_ZAxis_view[0];
        float y = t4vect_ZAxis_view[1];
        float z = t4vect_ZAxis_view[2];
        float tx = tc * x;
        float ty = tc * y;
        float tz = tc * z;
        float sx = sinAngle * x;
        float sy = sinAngle * y;
        float sz = sinAngle * z;
        rotMat.row[0].x = tx * x + cosAngle;
        rotMat.row[1].x = tx * y + sz;
        rotMat.row[2].x = tx * z - sy;
        rotMat.row[0].y = ty * x - sz;
        rotMat.row[1].y = ty * y + cosAngle;
        rotMat.row[2].y = ty * z + sx;
        rotMat.row[0].z = tz * x + sy;
        rotMat.row[1].z = tz * y - sx;
        rotMat.row[2].z = tz * z + cosAngle;
        rotMat.row[3].x = 0.0f;
        rotMat.row[3].y = 0.0f;
        rotMat.row[3].z = 0.0f;
        rotMat.row[0].w = 0.0f;
        rotMat.row[1].w = 0.0f;
        rotMat.row[2].w = 0.0f;
        rotMat.row[3].w = 1.0f;
        Mat4MulInPlaceSetReorderVolatile(pm, &rotMat);
        t4Matrix* cell = &cPlants::m_meshDeformationMatrixList[i];
        Mat4CopySetReorderVolatile(cell, &t4mat_Identity);
        cell->row[2].x += fSin(deg2rad(cPlants::m_SwayDirection)) * amp;
        cell->row[2].y += fCos(deg2rad(cPlants::m_SwayDirection)) * amp;
        branchMat.row[0].z += amp2 * fSin(deg2rad(cPlants::m_BranchDirection));
        branchMat.row[1].z += amp2 * fCos(deg2rad(cPlants::m_BranchDirection));
        Mat4MulSetReorderVolatile(&product, cell, &branchMat);
        Mat4CopySetReorderVolatile(&rotMat, &product);
        Mat4CopySetReorderVolatile(cell, &rotMat);
    }
}
#endif

//100%
INCLUDE_ASM("render/plants", cPlants_getDeformationMatrix);
#ifdef SKIP_ASM
/**
 * Picks the plant sway matrix for a position: cPlants::m_meshDeformationMatrixList[(int)(cPlants::m_PositionScale *
 * sqrt(x * x + y * y)) % 8].
 *
 * cPlants::m_PositionScale is the "Position Scale" tweak. Caller: cGraphicsMan_DeformMeshMatrix.
 *
 * @param pos  the position (x and y are used)
 * @return the address of one of the eight matrices cPlants_update builds
 */
extern "C" t4Matrix* cPlants_getDeformationMatrix(float* pos)
{
    float distSq = pos[0] * pos[0] + pos[1] * pos[1];
    float dist;
    dist = SqrtF(distSq);
    int i = (int)(cPlants::m_PositionScale * dist);
    return &cPlants::m_meshDeformationMatrixList[i % 8];
}
#endif
