// The HUD's textured quads: a triangle strip of four vertices, top left, top right, bottom left, bottom right.

static inline void setCorners(tBxVertex* verts, float x0, float y0, float x1, float y1)
{
    verts[0].p = t4Vector(x0, y0, 0.0f, 1.0f);
    verts[1].p = t4Vector(x1, y0, 0.0f, 1.0f);
    verts[2].p = t4Vector(x0, y1, 0.0f, 1.0f);
    verts[3].p = t4Vector(x1, y1, 0.0f, 1.0f);
}

static inline void setCorners(tBxVertex* verts, const t2Vector& pos, const float& width, const float& height)
{
    verts[0].p = t4Vector(pos.x, pos.y, 0.0f, 1.0f);
    verts[1].p = t4Vector(pos.x + width, pos.y, 0.0f, 1.0f);
    verts[2].p = t4Vector(pos.x, pos.y + height, 0.0f, 1.0f);
    verts[3].p = t4Vector(pos.x + width, pos.y + height, 0.0f, 1.0f);
}

static inline void setUVs(tBxVertex* verts, const cTextureElement* pElem)
{
    verts[0].u = pElem->mLeft;
    verts[0].v = pElem->mTop;
    verts[1].u = pElem->mRight;
    verts[1].v = pElem->mTop;
    verts[2].u = pElem->mLeft;
    verts[2].v = pElem->mBottom;
    verts[3].u = pElem->mRight;
    verts[3].v = pElem->mBottom;
}

static inline void setUVsMirrored(tBxVertex* verts, const cTextureElement* pElem)
{
    verts[0].u = pElem->mRight;
    verts[0].v = pElem->mTop;
    verts[1].u = pElem->mLeft;
    verts[1].v = pElem->mTop;
    verts[2].u = pElem->mRight;
    verts[2].v = pElem->mBottom;
    verts[3].u = pElem->mLeft;
    verts[3].v = pElem->mBottom;
}

// Only the part of the element from @p top down.
static inline void setUVsFrom(tBxVertex* verts, const cTextureElement* pElem, float top)
{
    verts[0].u = pElem->mLeft;
    verts[0].v = top;
    verts[1].u = pElem->mRight;
    verts[1].v = top;
    verts[2].u = pElem->mLeft;
    verts[2].v = pElem->mBottom;
    verts[3].u = pElem->mRight;
    verts[3].v = pElem->mBottom;
}
