#include "common.h"
#include "replay/frame.h"
#include "ai/rider.h"
#include "inseq/scriptplayerchannel.h"
#include "inseq/scriptplayerentity.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "ai/ai.h"
#include "ai/player.h"
#include "camera/camera.h"
#include "camera/race/racecontroller.h"
#include "scripter/scanimmgr.h"

//100%
INCLUDE_ASM("inseq/scriptplayerchannelspline", GetCubicSplineValue);
#ifdef SKIP_ASM
/**
 * Evaluates a cubic spline segment at a parameter value.
 *
 * Returns p[0] * t^3 + p[1] * t^2 + p[2] * t + p[3] by Horner's rule (just p[3] when @p paramValue is 0). The script spline
 * channel (cScriptPlayerChannelSpline::Play, cScriptPlayerChannelSpline::Update) uses it with the frames elapsed since
 * the current key.
 *
 * @param pCoefficientArray  the four coefficients, highest power first
 * @param paramValue  the parameter value
 * @return the spline value
 */
// From peak3project's fork (github.com/peak3project/ssx3).
extern "C" float GetCubicSplineValue(float* pCoefficientArray, float paramValue)
{
    float result;
    if (paramValue != 0.0f) {
        result = pCoefficientArray[0];
        result = result * paramValue + pCoefficientArray[1];
        result = result * paramValue + pCoefficientArray[2];
        result = result * paramValue + pCoefficientArray[3];
    } else {
        result = pCoefficientArray[3];
    }
    return result;
}
#endif

//100%
INCLUDE_ASM("inseq/scriptplayerchannelspline", __26cScriptPlayerChannelSpline);
#ifdef SKIP_ASM
/**
 * Constructs a spline channel: clears the data, owner, header, current-key and next-key fields.
 */
cScriptPlayerChannelSpline::cScriptPlayerChannelSpline()
{
    mpData = 0;
    mpOwner = 0;
    mpHeader = 0;
    mpCurrKey = 0;
    mCurrKeyIndex = 0;
    mCurrKeyValue = 0.0f;
    mpCurrKeyCustom = 0;
    mpNextKey = 0;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("inseq/scriptplayerchannelspline", Play__26cScriptPlayerChannelSplinePCcP19cScriptPlayerEntityRi);
#ifdef SKIP_ASM
/**
 * Starts a spline channel of an in-game script sequence at its first key and evaluates its value at frame 0.
 *
 * Stores the data and owner, the header (numKeys) and the first key (keyStart), resets mCurrKeyIndex and points
 * the next key at the first key plus its keySize when there are at least two keys. The value is
 * GetCubicSplineValue of the key's coefficients at 0; keys larger than 0x14 bytes carry custom data
 * (customDataStart).
 *
 * @param pScriptData  the channel's script data
 * @param pOwner  the script player entity that owns the channel
 * @param events  the sequence's event bits (unused: a spline key raises none)
 * @return true when there is a next key to reach, otherwise false
 */
bool cScriptPlayerChannelSpline::Play(const char* pScriptData, cScriptPlayerEntity* pOwner, int& events)
{
    tInSeqSplineChannelHeader* header = (tInSeqSplineChannelHeader*)pScriptData;
    char* body = &header->keyStart;
    tInSeqSplineChannelKey* first = (tInSeqSplineChannelKey*)body;
    mpData = pScriptData;
    mpOwner = pOwner;
    mpHeader = header;
    mpCurrKey = first;
    mCurrKeyIndex = 0;
    if (header->numKeys >= 2) {
        // ORIGINAL-PTR: keys are variable-length records; the next one starts keySize bytes on
        mpNextKey = (tInSeqSplineChannelKey*)(body + first->keySize);
    } else {
        mpNextKey = 0;
    }
    mCurrKeyValue = GetCubicSplineValue(&mpCurrKey->splineCoef[0], 0.0f);
    tInSeqSplineChannelKey* keyLoc = mpCurrKey;
    if (keyLoc->keySize >= 21) {
        mpCurrKeyCustom = &keyLoc->customDataStart;
    } else {
        mpCurrKeyCustom = 0;
    }
    return mpNextKey != 0;
}
#endif

//100%
INCLUDE_ASM("inseq/scriptplayerchannelspline", Stop__26cScriptPlayerChannelSpline);
#ifdef SKIP_ASM
/**
 * Stops a spline channel: clears its data, owner, header, keys, key index, value and custom data (+0x8 .. +0x24).
 */
void cScriptPlayerChannelSpline::Stop()
{
    mpData = 0;
    mpOwner = 0;
    mpHeader = 0;
    mpCurrKey = 0;
    mCurrKeyIndex = 0;
    mCurrKeyValue = 0.0f;
    mpCurrKeyCustom = 0;
    mpNextKey = 0;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("inseq/scriptplayerchannelspline", Update__26cScriptPlayerChannelSplineffRi);
#ifdef SKIP_ASM
/**
 * Advances a spline channel to a frame and evaluates the current key's spline there.
 *
 * When the next key's start frame (frameNum) has been reached it becomes the current key (with its custom data)
 * and the index grows; at the last key the value is evaluated at the key's start and 0 is returned. Otherwise the
 * value is GetCubicSplineValue (GetCubicSplineValue) at @p currFrameNum minus the current key's start frame.
 *
 * @param currFrameNum  the sequence's current frame (On Tour currFrameNum)
 * @param frameDelta  the frames since the last update (unused)
 * @param events  the sequence's event bits (unused)
 * @return true while the channel runs, false once it reached its last key (or has none to reach)
 */
bool cScriptPlayerChannelSpline::Update(float currFrameNum, float frameDelta, int& events)
{
    tInSeqSplineChannelKey* n = mpNextKey;
    if (n == 0) return false;
    if ((float)n->frameNum <= currFrameNum) {
        mpCurrKey = n;
        mpCurrKeyCustom = 0;
        (*(int*)&mCurrKeyIndex)++;
        if (n->keySize >= 21) mpCurrKeyCustom = &n->customDataStart;
        if (((int)mCurrKeyIndex) == mpHeader->numKeys - 1) {
            mpNextKey = 0;
            mCurrKeyValue = GetCubicSplineValue(&mpCurrKey->splineCoef[0], 0.0f);
            return false;
        }
        // ORIGINAL-PTR: keys are variable-length records; the next one starts keySize bytes on
        char* curr = (char*)mpCurrKey;
        mpNextKey = (tInSeqSplineChannelKey*)(curr + mpCurrKey->keySize);
    }
    tInSeqSplineChannelKey* keyLoc = mpCurrKey;
    mCurrKeyValue = GetCubicSplineValue(&keyLoc->splineCoef[0], currFrameNum - (float)keyLoc->frameNum);
    return true;
}
#endif
