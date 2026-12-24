#ifndef WSCRIPT_WSCRIPTNULL_H
#define WSCRIPT_WSCRIPTNULL_H

#include "world/resourceid.h"

// WScriptNullType: the empty end marker of every world-script parameter block (On Tour struct WScriptNullType, 1 byte,
// no members; the last member `null` of tMakeAnimDeltaData, tMakeCounterData, tAddFadeData ... and the trailing
// `const WScriptNullType& _null` of each block's constructor). The script functions (wscript/wscriptfunc) keep
// each block's defaults in a static, and retail copies the one byte of this empty struct there.

struct WScriptNullType {};

#endif /* WSCRIPT_WSCRIPTNULL_H */
