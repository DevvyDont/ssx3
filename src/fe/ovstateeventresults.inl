// The finish overlays' constructors, inline. Not in their header: every unit that includes it would write their string
// into the image built from retail's assembly.

inline cOVState_RACE_FINISHOV::cOVState_RACE_FINISHOV(cUIEngine* engine, tOVStateEnum overlayId)
    : cOVState(engine, overlayId)
{
    mCanContinue = 1;
    mHashName = GetHashValue32("finishov");
}

inline cOVState_BASSSP_QUAL_FINISHOV::cOVState_BASSSP_QUAL_FINISHOV(cUIEngine* engine, tOVStateEnum overlayId)
    : cOVState(engine, overlayId)
{
    mCanContinue = 1;
    mHashName = GetHashValue32("finishov");
}
