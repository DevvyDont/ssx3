// The place of a HUD element along one axis: @p pos is where its pivot is (0 the middle, above 0 the right or the
// bottom edge, below 0 the left or the top one). fe/all_in_one_fe.cpp emits the two functions.

/** The left edge. @p reflect: bit 0 mirrors it to the screen's other side, its pivot too unless bit 1 is set. */
inline float cOVStateHUD1P::calcElemPosX(float pos, float size, float scale, int pivotX, int reflect) const
{
    if (reflect & 1) {
        pos = 640.0f - pos;
        if (!(reflect & 2))
            pivotX = -pivotX;
    }
    if (pivotX == 0)
        pos -= scale * size * 0.5f;
    else if (pivotX > 0)
        pos -= scale * size;
    return pos;
}

/** The top edge. */
inline float cOVStateHUD1P::calcElemPosY(float pos, float size, float scale, int pivotY) const
{
    if (pivotY == 0)
        pos -= scale * size * 0.5f;
    else if (pivotY > 0)
        pos -= scale * size;
    return pos;
}
