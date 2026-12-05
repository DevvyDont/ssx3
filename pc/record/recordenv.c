// pc/record/recordenv.c: the C library calls of the input recorder (round N0d; recordenv.h says why they are apart).
// Host build only.
#include <stdlib.h>

#include "recordenv.h"

int PcRecordScriptedInput(void)
{
    const char* s = getenv("SSX3_PAD_SCRIPT");
    return s && *s ? 1 : 0;
}

void PcRecordAtExit(void (*fn)(void))
{
    atexit(fn);
}
