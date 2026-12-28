#include "common.h"
#include "libc.h"
#include "sharedlogin/crciface.h"
#include "sharedlogin/mcreq.h"
#include "sharedlogin/savedescription.h"
#include "sharedlogin/tibextmem.h"

// The shared login's requests to the memory card (sharedlogin/mcreq.h). Most of these functions were matched in
// peak3project's fork (github.com/peak3project/ssx3).

#define MODE_OPEN 3                 // libmc's SCE_RDWR
#define MODE_CREATE (0x200 | 3)     // SCE_CREAT | SCE_RDWR

#define PRODUCT_CODE "PSCD10088"    // the shared login's, before the names of its saves

// Full-width characters in Shift-JIS: this and an ASCII letter or digit.
#define SJIS_DIGIT (0x824F - '0')
#define SJIS_UPPER (0x8260 - 'A')
#define SJIS_LOWER (0x8281 - 'a')
#define SJIS_SYMBOL 0x8100          // and a byte of mcReq_sjisSymbolTable

//100%
INCLUDE_ASM("sharedlogin/mcreq", mcReq_findLowestSlot);
#ifdef SKIP_ASM
// 8: none.
int mcReq_findLowestSlot(unsigned int units) {
    int i = 0;

    units &= 0xFFFF;
    if (!(units & 1)) {
        do {
            i++;
        } while (i < MC_MAXUNITS && !(units & (1 << i)));
    }
    return i;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/mcreq", mcReq_findHighestSlot);
#ifdef SKIP_ASM
// -1: none.
int mcReq_findHighestSlot(unsigned int units) {
    int i = MC_MAXUNITS - 1;

    units &= 0xFFFF;
    if (!(units & (1 << (MC_MAXUNITS - 1)))) {
        do {
            i--;
        } while (i >= 0 && !(units & (1 << i)));
    }
    return i;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/mcreq", mcReq_findNextSlot);
#ifdef SKIP_ASM
// The unit to try after the request's; -1: none.
int mcReq_findNextSlot(unsigned short units, int dir) {
    short i = mcReq_current->body.unit;
    int next;

    if (dir == 0) {
        i++;
        while (i < MC_MAXUNITS && !((units >> i) & 1)) i++;
        if (i >= MC_MAXUNITS) {
            next = -1;
        } else {
            next = i;
        }
    } else if (dir == 1) {
        i--;
        while (i >= 0 && !((units >> i) & 1)) i--;
        if (i < 0) {
            next = -1;
        } else {
            next = i;
        }
    } else {
        return kMCERR_BADSTATE;
    }
    return next;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/mcreq", mcReq_countUnits);
#ifdef SKIP_ASM
int mcReq_countUnits(unsigned short units) {
    int count = 0;
    int i = 0;

    for (i = 0; i < MC_MAXUNITS; i++) {
        int bit = 1 << i;
        if (units & bit) count++;
    }
    return count;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/mcreq", mcReq_setError);
#ifdef SKIP_ASM
// A cleanup keeps the error it cleans up after.
void mcReq_setError(int error) {
    sMcReq* request = mcReq_current;

    if ((unsigned)(request->operation - kMCOP_FLUSHCLEANUP) >= 3) request->error = error;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/mcreq", mcReq_getError);
#ifdef SKIP_ASM
int mcReq_getError(void) {
    return mcReq_current->error;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/mcreq", mcReq_startFlushCleanup);
#ifdef SKIP_ASM
int mcReq_startFlushCleanup(sMcReqBody* body, int* status) {
    sMcReq* request;
    sMcDrv* driver;

    *status = kMCPOLL_RUNNING;
    request = mcReq_current;
    driver = mcReq_driver;
    request->operation = kMCOP_FLUSHCLEANUP;
    request->state = kMCSTATE_FLUSH;
    driver->card.flush(request->body.fd);
    return 0;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/mcreq", mcReq_startCloseCleanup);
#ifdef SKIP_ASM
int mcReq_startCloseCleanup(sMcReqBody* body, int* status) {
    sMcReq* request;
    sMcDrv* driver;

    *status = kMCPOLL_RUNNING;
    request = mcReq_current;
    driver = mcReq_driver;
    request->operation = kMCOP_CLOSECLEANUP;
    request->state = kMCSTATE_CLOSE;
    driver->card.close(request->body.fd);
    return 0;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/mcreq", mcReq_startReleaseCleanup);
#ifdef SKIP_ASM
int mcReq_startReleaseCleanup(int unit, int* status) {
    sMcReq* request;
    sMcDrv* driver;

    *status = kMCPOLL_RUNNING;
    request = mcReq_current;
    driver = mcReq_driver;
    request->operation = kMCOP_RELEASECLEANUP;
    request->state = kMCSTATE_RELEASE;
    driver->card.releaseUnit(unit);
    return 0;
}
#endif

// The checks (mcReq_stateHandlerTable): whether the card call of this state can have this result.
//100%
INCLUDE_ASM("sharedlogin/mcreq", mcReq_acceptAnyResult);
#ifdef SKIP_ASM
int mcReq_acceptAnyResult(int result, int status, int value) {
    return result;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/mcreq", mcReq_checkUnitResult);
#ifdef SKIP_ASM
int mcReq_checkUnitResult(int result, int status, int value) {
    if (mcReq_current->state != kMCSTATE_CHECKUNIT) return kMCERR_BADSTATE;
    if (result != 0 && result != kMCERR_NOCARD && result != kMCERR_CARD) return kMCERR_UNEXPECTED;
    return result;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/mcreq", mcReq_checkSearchResult);
#ifdef SKIP_ASM
int mcReq_checkSearchResult(int result, int status, int value) {
    if (mcReq_current->state != kMCSTATE_SEARCH) return kMCERR_BADSTATE;
    if (result != 0 && result != kMCERR_NOTFOUND && result != kMCERR_NOCARD && result != kMCERR_UNFORMATTED &&
        result != kMCERR_CARD) return kMCERR_UNEXPECTED;
    return result;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/mcreq", mcReq_checkTransferResult);
#ifdef SKIP_ASM
// The table has it for state 15 as well, which it refuses; it takes the flush, which has its own check.
int mcReq_checkTransferResult(int result, int status, int value) {
    int state = mcReq_current->state;

    if (state != kMCSTATE_SEEK && state != kMCSTATE_READ && state != kMCSTATE_WRITE && state != kMCSTATE_ICONWRITE &&
        state != kMCSTATE_ICONSYSWRITE && state != kMCSTATE_FLUSH) return kMCERR_BADSTATE;
    if (result != 0 && result != kMCERR_NOCARD && result != kMCERR_NOTFOUND && result != kMCERR_UNFORMATTED &&
        result != kMCERR_NOSPACE && result != kMCERR_DENIED && result != kMCERR_CARD && result != kMCERR_SHORT)
        return kMCERR_UNEXPECTED;
    return result;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/mcreq", mcReq_checkFlushResult);
#ifdef SKIP_ASM
int mcReq_checkFlushResult(int result, int status, int value) {
    int state = mcReq_current->state;

    if (state != kMCSTATE_FLUSH && state != kMCSTATE_ICONFLUSH && state != kMCSTATE_ICONSYSFLUSH &&
        state != kMCSTATE_DATAFLUSH) return kMCERR_BADSTATE;
    if (result != 0 && result != kMCERR_NOCARD && result != kMCERR_NOTFOUND && result != kMCERR_UNFORMATTED &&
        result != kMCERR_CARD) return kMCERR_UNEXPECTED;
    return result;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/mcreq", mcReq_checkCloseResult);
#ifdef SKIP_ASM
int mcReq_checkCloseResult(int result, int status, int value) {
    int state = mcReq_current->state;

    if (state != kMCSTATE_CLOSE && state != kMCSTATE_ICONCLOSE && state != kMCSTATE_ICONSYSCLOSE &&
        state != kMCSTATE_DATACLOSE) return kMCERR_BADSTATE;
    if (result != 0 && result != kMCERR_NOCARD && result != kMCERR_NOTFOUND && result != kMCERR_UNFORMATTED &&
        result != kMCERR_CARD) return kMCERR_UNEXPECTED;
    return result;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/mcreq", mcReq_checkReleaseResult);
#ifdef SKIP_ASM
int mcReq_checkReleaseResult(int result, int status, int value) {
    if (mcReq_current->state != kMCSTATE_RELEASE) return kMCERR_BADSTATE;
    if (result != 0 && result != kMCERR_NOCARD && result != kMCERR_UNFORMATTED && result != kMCERR_CARD)
        return kMCERR_UNEXPECTED;
    return result;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/mcreq", mcReq_checkMkdirResult);
#ifdef SKIP_ASM
int mcReq_checkMkdirResult(int result, int status, int value) {
    if (mcReq_current->state != kMCSTATE_MKDIR) return kMCERR_BADSTATE;
    if (result != 0 && result != kMCERR_NOCARD && result != kMCERR_UNFORMATTED && result != kMCERR_NOSPACE &&
        result != kMCERR_EXISTS && result != kMCERR_CARD) return kMCERR_UNEXPECTED;
    return result;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/mcreq", mcReq_checkOpenResult);
#ifdef SKIP_ASM
int mcReq_checkOpenResult(int result, int status, int value) {
    int state = mcReq_current->state;

    if (state != kMCSTATE_OPEN && state != kMCSTATE_ICONOPEN && state != kMCSTATE_DATAOPEN &&
        state != kMCSTATE_ICONSYSOPEN) return kMCERR_BADSTATE;
    if (result != 0 && result != kMCERR_NOCARD && result != kMCERR_NOTFOUND && result != kMCERR_UNFORMATTED &&
        result != kMCERR_DENIED && result != kMCERR_CARD) return kMCERR_UNEXPECTED;
    return result;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/mcreq", mcReq_checkDeleteResult);
#ifdef SKIP_ASM
int mcReq_checkDeleteResult(int result, int status, int value) {
    if ((unsigned)(mcReq_current->state - kMCSTATE_ICONSYSDELETE) >= 3) return kMCERR_BADSTATE;
    if (result != 0 && result != kMCERR_NOCARD && result != kMCERR_NOTFOUND && result != kMCERR_UNFORMATTED &&
        result != kMCERR_DENIED && result != kMCERR_NOTEMPTY && result != kMCERR_CANTDELETE && result != kMCERR_CARD)
        return kMCERR_UNEXPECTED;
    return result;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/mcreq", mcReq_checkRmdirResult);
#ifdef SKIP_ASM
int mcReq_checkRmdirResult(int result, int status, int value) {
    if (mcReq_current->state != kMCSTATE_RMDIR) return kMCERR_BADSTATE;
    if (result != 0 && result != kMCERR_NOCARD && result != kMCERR_NOTFOUND && result != kMCERR_UNFORMATTED &&
        result != kMCERR_DENIED && result != kMCERR_CARD) return kMCERR_UNEXPECTED;
    return result;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/mcreq", mcReq_checkFreeSpaceResult);
#ifdef SKIP_ASM
int mcReq_checkFreeSpaceResult(int result, int status, int value) {
    if (mcReq_current->state != kMCSTATE_FREESPACE) return kMCERR_BADSTATE;
    if (result != 0 && result != kMCERR_NOCARD && result != kMCERR_CARD) return kMCERR_UNEXPECTED;
    return result;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/mcreq", mcReq_checkSpaceQueryResult);
#ifdef SKIP_ASM
int mcReq_checkSpaceQueryResult(int result, int status, int value) {
    if (mcReq_current->state != kMCSTATE_FREEENTRIES) return kMCERR_BADSTATE;
    if (result != 0 && result != kMCERR_NOCARD && result != kMCERR_CARD) return kMCERR_UNEXPECTED;
    return result;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/mcreq", mcReq_checkState23Result);
#ifdef SKIP_ASM
int mcReq_checkState23Result(int result, int status, int value) {
    if (mcReq_current->state != kMCSTATE_23) return kMCERR_BADSTATE;
    if (result != 0 && result != kMCERR_NOCARD && result != kMCERR_NOTFOUND && result != kMCERR_UNFORMATTED &&
        result != kMCERR_CARD) return kMCERR_UNEXPECTED;
    return result;
}
#endif

// The steps (mcReq_opHandlerTable): what an operation does when a card call has finished. value is what it found.
//100%
INCLUDE_ASM("sharedlogin/mcreq", mcReq_stepNoOperation);
#ifdef SKIP_ASM
int mcReq_stepNoOperation(int result, int* status, int* value) {
    return result;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/mcreq", mcReq_stepOpen);
#ifdef SKIP_ASM
// Leaves the data file open, for saverec to read and write.
int mcReq_stepOpen(int result, int* status, int* value) {
    int operation;
    int unit;
    char pattern[80];

    if (status == 0) return kMCERR_BADSTATE;
    if (value == 0) return kMCERR_BADSTATE;
    operation = mcReq_current->operation;
    if (operation != kMCOP_OPENANY && operation != kMCOP_OPEN) return kMCERR_BADSTATE;
    *status = kMCPOLL_RUNNING;
    switch ((unsigned)mcReq_current->state) {
    case kMCSTATE_CHECKUNIT:
        if (result == 0) {
            mcReq_buildSearchPattern(pattern, &mcReq_driver->saveDesc, mcReq_current->body.name);
            mcReq_current->state = kMCSTATE_SEARCH;
            mcReq_driver->card.getDir(pattern, mcReq_current->body.unit);
            break;
        }
        if (result != kMCERR_NOCARD) {
            *status = kMCPOLL_DONE;
            return result;
        }
        if (mcReq_current->operation == kMCOP_OPENANY) {
            unit = mcReq_findNextSlot(mcReq_driver->units, mcReq_current->searchDir);
            mcReq_current->body.unit = unit;
            if (unit != -1) {
                mcReq_current->state = kMCSTATE_CHECKUNIT;
                mcReq_driver->card.checkUnit(unit);
                return 0;
            }
        }
        *status = kMCPOLL_DONE;
        return result;
    case kMCSTATE_SEARCH:
        if (result == 0) {
            if (*value == 1) {
                mcReq_buildSaveNames(mcReq_current->body.dir, mcReq_current->body.file, &mcReq_driver->saveDesc,
                                     mcReq_current->body.name);
                mcReq_current->state = kMCSTATE_OPEN;
                mcReq_driver->card.open(mcReq_current->body.dir, mcReq_current->body.file, mcReq_current->body.unit,
                                        MODE_OPEN);
                break;
            }
            if (*value == 0) {
                mcReq_setError(kMCERR_NOTFOUND);
                mcReq_current->state = kMCSTATE_RELEASE;
                mcReq_driver->card.releaseUnit(mcReq_current->body.unit);
                break;
            }
            *status = kMCPOLL_DONE;
            return kMCERR_SHORT;
        }
        mcReq_setError(result);
        return mcReq_startReleaseCleanup(mcReq_current->body.unit, status);
    case kMCSTATE_OPEN:
        if (result == 0) {
            if (*value >= 0) {
                mcReq_current->body.fd = *value;
                *status = kMCPOLL_DONE;
                return 0;
            }
            mcReq_current->body.fd = *value;
            *status = kMCPOLL_DONE;
            return kMCERR_SHORT;
        }
        mcReq_setError(result);
        return mcReq_startReleaseCleanup(mcReq_current->body.unit, status);
    case kMCSTATE_RELEASE:
        if (result == 0) {
            if (mcReq_current->operation == kMCOP_CREATE || mcReq_current->operation == kMCOP_OPEN) {
                *status = kMCPOLL_DONE;
                return mcReq_getError();
            }
            if (mcReq_getError() == 0) {
                *status = kMCPOLL_DONE;
                break;
            }
            unit = mcReq_findNextSlot(mcReq_driver->units, mcReq_current->searchDir);
            mcReq_current->body.unit = unit;
            if (unit != -1) {
                mcReq_current->state = kMCSTATE_CHECKUNIT;
                mcReq_driver->card.checkUnit(unit);
                return 0;
            }
            *status = kMCPOLL_DONE;
            return mcReq_getError();
        }
        *status = kMCPOLL_DONE;
        return result;
    default:
        *status = kMCPOLL_DONE;
        return kMCERR_BADSTATE;
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/mcreq", mcReq_stepTransfer);
#ifdef SKIP_ASM
int mcReq_stepTransfer(int result, int* status, int* value) {
    int operation;

    if (status == 0) return kMCERR_BADSTATE;
    if (value == 0) return kMCERR_BADSTATE;
    operation = mcReq_current->operation;
    if (operation != kMCOP_SEEK && operation != kMCOP_READ && operation != kMCOP_WRITE) return kMCERR_BADSTATE;
    *status = kMCPOLL_RUNNING;
    switch ((unsigned)mcReq_current->state) {
    case kMCSTATE_SEEK:
        if (result == 0) {
            *status = kMCPOLL_DONE;
            return 0;
        }
        mcReq_setError(result);
        return mcReq_startFlushCleanup(&mcReq_current->body, status);
    case kMCSTATE_WRITE:
    case kMCSTATE_READ:
        if (result == 0) {
            if (mcReq_current->expected == *value) {
                *status = kMCPOLL_DONE;
                return 0;
            }
            *status = kMCPOLL_DONE;
            return kMCERR_SHORT;
        }
        mcReq_setError(result);
        return mcReq_startFlushCleanup(&mcReq_current->body, status);
    }
    *status = kMCPOLL_DONE;
    return kMCERR_BADSTATE;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/mcreq", mcReq_stepClose);
#ifdef SKIP_ASM
int mcReq_stepClose(int result, int* status, int* value) {
    if (status == 0) return kMCERR_BADSTATE;
    if (value == 0) return kMCERR_BADSTATE;
    if (mcReq_current->operation != kMCOP_CLOSE) return kMCERR_BADSTATE;
    *status = kMCPOLL_RUNNING;
    switch ((unsigned)mcReq_current->state) {
    case kMCSTATE_FLUSH:
        if (result == 0) {
            mcReq_current->state = kMCSTATE_CLOSE;
            mcReq_driver->card.close(mcReq_current->body.fd);
            break;
        }
        mcReq_setError(result);
        return mcReq_startCloseCleanup(&mcReq_current->body, status);
    case kMCSTATE_CLOSE:
        if (result == 0) {
            mcReq_current->state = kMCSTATE_RELEASE;
            mcReq_driver->card.releaseUnit(mcReq_current->body.unit);
            break;
        }
        mcReq_setError(result);
        return mcReq_startReleaseCleanup(mcReq_current->body.unit, status);
    case kMCSTATE_RELEASE:
        if (result == 0) {
            *status = kMCPOLL_DONE;
            return 0;
        }
        *status = kMCPOLL_DONE;
        return result;
    default:
        *status = kMCPOLL_DONE;
        return kMCERR_BADSTATE;
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/mcreq", mcReq_stepCleanup);
#ifdef SKIP_ASM
// Goes on whatever the calls return, and ends with the error that started it.
int mcReq_stepCleanup(int result, int* status, int* value) {
    if (status == 0 || value == 0 || (unsigned)(mcReq_current->operation - kMCOP_FLUSHCLEANUP) > 2)
        return kMCERR_BADSTATE;
    *status = kMCPOLL_RUNNING;
    switch ((unsigned)mcReq_current->state) {
    case kMCSTATE_FLUSH:
        mcReq_current->state = kMCSTATE_CLOSE;
        mcReq_driver->card.close(mcReq_current->body.fd);
        break;
    case kMCSTATE_CLOSE:
        mcReq_current->state = kMCSTATE_RELEASE;
        mcReq_driver->card.releaseUnit(mcReq_current->body.unit);
        break;
    case kMCSTATE_RELEASE:
        *status = kMCPOLL_DONE;
        return mcReq_getError();
    default:
        *status = kMCPOLL_DONE;
        return kMCERR_BADSTATE;
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/mcreq", mcReq_isOpen);
#ifdef SKIP_ASM
int mcReq_isOpen(void) {
    return mcReq_driver != 0;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/mcreq", mcReq_open);
#ifdef SKIP_ASM
// Retail bug: when there is no memory for the request, the driver stays.
int mcReq_open(int* units, sMcCallbacks* callbacks, void* heap) {
    int* unit;
    unsigned char n = 0;
    char i;

    if (mcReq_isOpen() != 0) return kMCERR_OPEN;
    if (units == 0) return kMCERR_BADARGUMENT;
    if (*units == -1) return kMCERR_BADARGUMENT;
    if (callbacks == 0) return kMCERR_BADARGUMENT;
    if (callbacks->getDir == 0 || callbacks->queryFreeSpace == 0 || callbacks->queryFreeEntries == 0 ||
        callbacks->checkUnit == 0 || callbacks->releaseUnit == 0 || callbacks->open == 0 || callbacks->close == 0 ||
        callbacks->makeDir == 0 || callbacks->deleteFile == 0 || callbacks->deleteDir == 0 || callbacks->read == 0 ||
        callbacks->write == 0 || callbacks->seek == 0 || callbacks->flush == 0 || callbacks->unused == 0 ||
        callbacks->sync == 0 || callbacks->getFoundName == 0)
        return kMCERR_BADARGUMENT;
    if (mcReq_driver != 0 || mcReq_current != 0) return kMCERR_OPEN;
    mcReq_driver = TibExtMemAlloc(heap, sizeof(sMcDrv), TIBMEM_ALIGN4);
    if (mcReq_driver == 0) return kMCERR_NOMEMORY;
    mcReq_current = TibExtMemAlloc(heap, sizeof(sMcReq), TIBMEM_ALIGN4);
    if (mcReq_current == 0) return kMCERR_NOMEMORY;
    mcReq_driver->heap = heap;
    mcReq_driver->units = 0;
    for (unit = units; *unit != -1; unit++, n++) {
        if ((unsigned)*unit >= MC_MAXUNITS && *unit != MC_ALLUNITS) return kMCERR_BADUNIT;
        if (n == MC_MAXUNITS) return kMCERR_BADARGUMENT;
        if (*unit == MC_ALLUNITS) {
            for (i = 0; i < MC_MAXUNITS; i++) mcReq_driver->units |= 1 << i;
        } else {
            mcReq_driver->units |= 1 << (unsigned short)*unit;
        }
    }
    mcReq_driver->card.getDir = callbacks->getDir;
    mcReq_driver->card.queryFreeSpace = callbacks->queryFreeSpace;
    mcReq_driver->card.queryFreeEntries = callbacks->queryFreeEntries;
    mcReq_driver->card.checkUnit = callbacks->checkUnit;
    mcReq_driver->card.releaseUnit = callbacks->releaseUnit;
    mcReq_driver->card.open = callbacks->open;
    mcReq_driver->card.close = callbacks->close;
    mcReq_driver->card.makeDir = callbacks->makeDir;
    mcReq_driver->card.deleteFile = callbacks->deleteFile;
    mcReq_driver->card.deleteDir = callbacks->deleteDir;
    mcReq_driver->card.read = callbacks->read;
    mcReq_driver->card.write = callbacks->write;
    mcReq_driver->card.seek = callbacks->seek;
    mcReq_driver->card.flush = callbacks->flush;
    mcReq_driver->card.unused = callbacks->unused;
    mcReq_driver->card.sync = callbacks->sync;
    mcReq_driver->card.getFoundName = callbacks->getFoundName;
    mcReq_driver->steps = mcReq_opHandlerTable;
    mcReq_driver->checks = mcReq_stateHandlerTable;
    mcReq_current->operation = kMCOP_NONE;
    mcReq_current->state = kMCSTATE_NONE;
    return 0;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/mcreq", mcReq_close);
#ifdef SKIP_ASM
int mcReq_close(void) {
    sMcDrv* driver;
    sMcReq* request;

    if (mcReq_isOpen() == 0) return kMCERR_NOTOPEN;
    driver = mcReq_driver;
    request = mcReq_current;
    if (driver == 0 || request == 0) return kMCERR_NOTOPEN;
    driver->card.getDir = 0;
    driver->card.queryFreeSpace = 0;
    driver->card.queryFreeEntries = 0;
    driver->card.checkUnit = 0;
    driver->card.releaseUnit = 0;
    driver->card.open = 0;
    driver->card.close = 0;
    driver->card.makeDir = 0;
    driver->card.deleteFile = 0;
    driver->card.deleteDir = 0;
    driver->card.read = 0;
    driver->card.write = 0;
    driver->card.seek = 0;
    driver->card.flush = 0;
    driver->card.unused = 0;
    driver->card.sync = 0;
    driver->card.getFoundName = 0;
    request->operation = kMCOP_NONE;
    request->state = kMCSTATE_NONE;
    TibExtMemFree(driver->heap, request, sizeof(sMcReq), TIBMEM_ALIGN4);
    mcReq_current = 0;
    TibExtMemFree(mcReq_driver->heap, mcReq_driver, sizeof(sMcDrv), TIBMEM_ALIGN4);
    mcReq_driver = 0;
    return 0;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/mcreq", mcReq_copyRequestBody);
#ifdef SKIP_ASM
int mcReq_copyRequestBody(sMcReqBody* body) {
    if (body == 0) return kMCERR_BADARGUMENT;
    *body = mcReq_current->body;
    return 0;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/mcreq", mcReq_startDelete);
#ifdef SKIP_ASM
int mcReq_startDelete(char* name, int unit, int searchDir) {
    int first;
    sMcReq* request;
    sMcReq* given;
    unsigned int bit;

    if (mcReq_isOpen() == 0) return kMCERR_NOTOPEN;
    if (name == 0) return kMCERR_BADARGUMENT;
    if ((unsigned)(unit + 1) > MC_MAXUNITS) return kMCERR_BADUNIT;
    if (unit != MC_ANYUNIT) {
        bit = 1 << unit;
        if (!(mcReq_driver->units & bit)) return kMCERR_UNUSABLEUNIT;
    }
    if (mcReq_current->operation != kMCOP_NONE) return kMCERR_BUSY;
    memset(&mcReq_current->body, 0, sizeof(sMcReqBody));
    if (unit == MC_ANYUNIT) {
        if (mcReq_countUnits(mcReq_driver->units) == 1) {
            first = mcReq_findLowestSlot(mcReq_driver->units);
            request = mcReq_current;
            request->body.unit = first;
            request->operation = kMCOP_DELETE;
        } else if (searchDir == 0) {
            first = mcReq_findLowestSlot(mcReq_driver->units);
            request = mcReq_current;
            request->body.unit = first;
            request->operation = kMCOP_DELETEANY;
        } else if (searchDir == 1) {
            first = mcReq_findHighestSlot(mcReq_driver->units);
            request = mcReq_current;
            request->body.unit = first;
            request->operation = kMCOP_DELETEANY;
        } else {
            return kMCERR_BADARGUMENT;
        }
    } else {
        given = mcReq_current;
        given->body.unit = unit;
        given->operation = kMCOP_DELETE;
    }
    mcReq_setError(0);
    strcpy(mcReq_current->body.name, name);
    mcReq_current->searchDir = searchDir;
    mcHook_notifyBusy(1);
    mcReq_driver->card.checkUnit(mcReq_current->body.unit);
    mcReq_current->state = kMCSTATE_CHECKUNIT;
    return 0;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/mcreq", mcReq_startCreate);
#ifdef SKIP_ASM
int mcReq_startCreate(char* name, int unit, int searchDir) {
    int first;
    sMcReq* request;
    sMcReq* given;
    unsigned int bit;

    if (mcReq_isOpen() == 0) return kMCERR_NOTOPEN;
    if (name == 0) return kMCERR_BADARGUMENT;
    if (strlen(name) >= sizeof(mcReq_current->body.name)) return kMCERR_BADARGUMENT;
    if ((unsigned)(unit + 1) > MC_MAXUNITS) return kMCERR_BADUNIT;
    if (unit != MC_ANYUNIT) {
        bit = 1 << unit;
        if (!(mcReq_driver->units & bit)) return kMCERR_UNUSABLEUNIT;
    }
    if (mcReq_current->operation != kMCOP_NONE) return kMCERR_BUSY;
    memset(&mcReq_current->body, 0, sizeof(sMcReqBody));
    if (unit == MC_ANYUNIT) {
        if (mcReq_countUnits(mcReq_driver->units) == 1) {
            first = mcReq_findLowestSlot(mcReq_driver->units);
            request = mcReq_current;
            request->body.unit = first;
            request->operation = kMCOP_CREATE;
        } else if (searchDir == 0) {
            first = mcReq_findLowestSlot(mcReq_driver->units);
            given = mcReq_current;
            given->body.unit = first;
            given->operation = kMCOP_CREATEANY;
        } else if (searchDir == 1) {
            first = mcReq_findHighestSlot(mcReq_driver->units);
            given = mcReq_current;
            given->body.unit = first;
            given->operation = searchDir;                 // 1, kMCOP_CREATEANY
        } else {
            return kMCERR_BADARGUMENT;
        }
    } else {
        given = mcReq_current;
        given->body.unit = unit;
        given->operation = kMCOP_CREATE;
    }
    mcReq_setError(0);
    strcpy(mcReq_current->body.name, name);
    mcReq_current->searchDir = searchDir;
    mcHook_notifyBusy(1);
    mcReq_driver->card.checkUnit(mcReq_current->body.unit);
    mcReq_current->state = kMCSTATE_CHECKUNIT;
    return 0;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/mcreq", mcReq_startOpen);
#ifdef SKIP_ASM
int mcReq_startOpen(char* name, int unit, int searchDir) {
    int first;
    sMcReq* request;
    sMcReq* given;
    unsigned int bit;

    if (mcReq_isOpen() == 0) return kMCERR_NOTOPEN;
    if (name == 0) return kMCERR_BADARGUMENT;
    if ((unsigned)(unit + 1) > MC_MAXUNITS) return kMCERR_BADUNIT;
    if (unit != MC_ANYUNIT) {
        bit = 1 << unit;
        if (!(mcReq_driver->units & bit)) return kMCERR_UNUSABLEUNIT;
    }
    if (mcReq_current->operation != kMCOP_NONE) return kMCERR_BUSY;
    memset(&mcReq_current->body, 0, sizeof(sMcReqBody));
    if (unit == MC_ANYUNIT) {
        if (mcReq_countUnits(mcReq_driver->units) == 1) {
            first = mcReq_findLowestSlot(mcReq_driver->units);
            request = mcReq_current;
            request->body.unit = first;
            request->operation = kMCOP_OPEN;
        } else if (searchDir == 0) {
            first = mcReq_findLowestSlot(mcReq_driver->units);
            request = mcReq_current;
            request->body.unit = first;
            request->operation = kMCOP_OPENANY;
        } else if (searchDir == 1) {
            first = mcReq_findHighestSlot(mcReq_driver->units);
            request = mcReq_current;
            request->body.unit = first;
            request->operation = kMCOP_OPENANY;
        } else {
            return kMCERR_BADARGUMENT;
        }
    } else {
        given = mcReq_current;
        given->body.unit = unit;
        given->operation = kMCOP_OPEN;
    }
    mcReq_setError(0);
    strcpy(mcReq_current->body.name, name);
    mcReq_current->searchDir = searchDir;
    mcHook_notifyBusy(1);
    mcReq_driver->card.checkUnit(mcReq_current->body.unit);
    mcReq_current->state = kMCSTATE_CHECKUNIT;
    return 0;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/mcreq", mcReq_startClose);
#ifdef SKIP_ASM
int mcReq_startClose(sMcReqBody* body) {
    if (mcReq_isOpen() == 0) return kMCERR_NOTOPEN;
    if (body == 0) return kMCERR_BADARGUMENT;
    if (mcReq_current->operation != kMCOP_NONE) return kMCERR_BUSY;
    mcReq_current->body = *body;
    mcReq_current->operation = kMCOP_CLOSE;
    mcReq_current->state = kMCSTATE_FLUSH;
    mcReq_driver->card.flush(body->fd);
    return 0;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/mcreq", mcReq_startSeek);
#ifdef SKIP_ASM
int mcReq_startSeek(sMcReqBody* body, int offset, int origin) {
    sMcReq* request;
    sMcReq* current;
    int target;
    sMcDrv* driver;

    if (mcReq_isOpen() == 0) return kMCERR_NOTOPEN;
    if (body == 0) return kMCERR_BADARGUMENT;
    request = mcReq_current;
    if (request->operation != kMCOP_NONE) return kMCERR_BUSY;
    request->operation = kMCOP_SEEK;
    request->state = kMCSTATE_SEEK;
    mcReq_setError(0);
    mcReq_current->body = *body;
    if (origin == 0) {
        target = offset + mcReq_getSeekBase();
        current = mcReq_current;
        driver = mcReq_driver;
        current->expected = target;
        driver->card.seek(current->body.fd, offset + mcReq_getSeekBase(), 0);
    } else {
        sMcReq* current = mcReq_current;
        sMcDrv* driver = mcReq_driver;
        current->expected = offset;
        driver->card.seek(current->body.fd, offset, origin);
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/mcreq", mcReq_startRead);
#ifdef SKIP_ASM
int mcReq_startRead(sMcReqBody* body, void* buffer, int size) {
    sMcReq* request;
    sMcReq* current;
    sMcDrv* driver;

    if (mcReq_isOpen() == 0) return kMCERR_NOTOPEN;
    if (body == 0) return kMCERR_BADARGUMENT;
    request = mcReq_current;
    if (request->operation != kMCOP_NONE) return kMCERR_BUSY;
    request->operation = kMCOP_READ;
    request->state = kMCSTATE_READ;
    mcReq_setError(0);
    mcReq_current->body = *body;
    current = mcReq_current;
    driver = mcReq_driver;
    current->expected = size;
    driver->card.read(body->fd, buffer, size);
    return 0;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/mcreq", mcReq_startWrite);
#ifdef SKIP_ASM
int mcReq_startWrite(sMcReqBody* body, void* data, int size) {
    sMcReq* request;
    sMcReq* current;
    sMcDrv* driver;

    if (mcReq_isOpen() == 0) return kMCERR_NOTOPEN;
    if (body == 0) return kMCERR_BADARGUMENT;
    request = mcReq_current;
    if (request->operation != kMCOP_NONE) return kMCERR_BUSY;
    request->operation = kMCOP_WRITE;
    request->state = kMCSTATE_WRITE;
    mcReq_setError(0);
    mcReq_current->body = *body;
    current = mcReq_current;
    driver = mcReq_driver;
    current->expected = size;
    driver->card.write(body->fd, data, size);
    return 0;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/mcreq", mcReq_update);
#ifdef SKIP_ASM
// Looks at the card call that runs. When it is done, its result is checked and the operation takes its next step.
int mcReq_update(int* status, int* value) {
    int result;

    if (mcReq_isOpen() == 0) return kMCERR_NOTOPEN;
    if (mcReq_driver->card.sync == 0) return kMCERR_BUSY;
    if (status == 0) return kMCERR_BADARGUMENT;
    if (value == 0) return kMCERR_BADARGUMENT;
    result = mcReq_driver->card.sync(status, value);
    if (*status == kMCPOLL_IDLE) {
        if (mcReq_current->operation != kMCOP_NONE) return kMCERR_LOST;
    }
    if (*status != kMCPOLL_DONE) return result;
    result = mcReq_driver->checks[mcReq_current->state](result, kMCPOLL_DONE, *value);
    if (result == kMCERR_SHORT) {
        sMcReq* request = mcReq_current;
        request->operation = kMCOP_NONE;
        request->state = kMCSTATE_NONE;
        return kMCERR_SHORT;
    }
    if (result == kMCERR_UNEXPECTED) return kMCERR_UNEXPECTED;
    result = mcReq_driver->steps[mcReq_current->operation](result, status, value);
    if (*status == kMCPOLL_DONE) {
        int finished = mcReq_current->operation;
        sMcReq* request;
        if (finished == kMCOP_DELETE || finished == kMCOP_DELETEANY || finished == kMCOP_CLOSE ||
            finished == kMCOP_FLUSHCLEANUP || finished == kMCOP_CLOSECLEANUP || finished == kMCOP_RELEASECLEANUP) {
            mcHook_notifyBusy(0);
        }
        request = mcReq_current;
        request->operation = kMCOP_NONE;
        request->state = kMCSTATE_NONE;
    }
    return result;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sharedlogin/mcreq", mcReq_getPortSlot);
#ifdef SKIP_ASM
int mcReq_getPortSlot(unsigned int unit, unsigned char* portSlot) {
    if (portSlot == 0) return kMCERR_BADARGUMENT;
    if (mcReq_isOpen() == 0) return kMCERR_NOTOPEN;
    if (unit >= MC_MAXUNITS) return kMCERR_BADUNIT;
    mcReq_splitUnitCode(unit, portSlot);
    return 0;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/mcreq", mcReq_setSaveDescription);
#ifdef SKIP_ASM
int mcReq_setSaveDescription(sMcSaveParam* saveDesc) {
    if (saveDesc == 0) return kMCERR_BADARGUMENT;
    if (mcReq_isOpen() == 0) return kMCERR_NOTOPEN;
    mcReq_driver->saveDesc = *saveDesc;
    mcReq_computeNewSaveSize(saveDesc, &mcReq_driver->saveSize, &mcReq_driver->entriesNeeded);
    return mcHook_checkSaveDescription(saveDesc);
}
#endif

//100%
INCLUDE_ASM("sharedlogin/mcreq", mcReq_filterDirEntry);
#ifdef SKIP_ASM
int mcReq_filterDirEntry(char* name) {
    return mcHook_acceptDirEntry(name);
}
#endif

//100%
INCLUDE_ASM("sharedlogin/mcreq", mcReq_asciiToSjis);
#ifdef SKIP_ASM
// Shift-JIS stands with its high byte first in memory.
void mcReq_asciiToSjis(char* src, unsigned short* dst) {
    sSjisSymbols symbols = mcReq_sjisSymbolTable;
    unsigned char i = 0;
    unsigned short c = *src++;

    while (c != 0) {
        if ((unsigned short)(c - 0x81) < 0x18) {    // it is Shift-JIS already
            c = (c << 8) + *src++;
        } else if (c >= '{') {
            c = symbols.code[c - '{' + 29] + SJIS_SYMBOL;
        } else if (c >= 'a') {
            c = c + SJIS_LOWER;
        } else if (c >= '[') {
            c = symbols.code[c - '[' + 23] + SJIS_SYMBOL;
        } else if (c >= 'A') {
            c = c + SJIS_UPPER;
        } else if (c >= ':') {
            c = symbols.code[c - ':' + 16] + SJIS_SYMBOL;
        } else if (c >= '0') {
            c = c + SJIS_DIGIT;
        } else {
            c = symbols.code[c - ' '] + SJIS_SYMBOL;
        }
        c = (c >> 8) | ((c & 0xFF) << 8);
        dst[i++] = c;
        c = *src++;
    }
}
#endif

//100%
INCLUDE_ASM("sharedlogin/mcreq", mcReq_sjisToAscii);
#ifdef SKIP_ASM
void mcReq_sjisToAscii(unsigned short* src, char* dst) {
    sSjisSymbols symbols = mcReq_sjisSymbolTable;
    unsigned char i = 0;
    unsigned short c = *src++;

    while (c != 0) {
        c = (c >> 8) | ((c & 0xFF) << 8 & 0xFF00);
        if ((c & 0x8100) == SJIS_SYMBOL) {
            char j;
            c &= 0xFF;
            for (j = 0; j < 33; j++) {
                if (symbols.code[j] == c) {
                    c = j;
                    if (c >= 29) {                  // retail bug: these three forget to take the group's start away
                        dst[i++] = c + '{';
                    } else if (c >= 23) {
                        dst[i++] = c + '[';
                    } else if (c >= 16) {
                        dst[i++] = c + ':';
                    } else {
                        dst[i++] = c + ' ';
                    }
                    break;
                }
            }
        } else if ((c & 0x8200) == 0x8200) {
            if ((unsigned short)(c - 0x8281) < 26) {
                dst[i++] = c - SJIS_LOWER;
            } else if ((unsigned short)(c - 0x8260) < 26) {
                dst[i++] = c - SJIS_UPPER;
            } else if ((unsigned short)(c - 0x824F) < 10) {
                dst[i++] = c - SJIS_DIGIT;
            }
        } else {
            break;
        }
        c = *src++;
    }
    dst[i] = 0;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/mcreq", mcReq_computeNewSaveSize);
#ifdef SKIP_ASM
void mcReq_computeNewSaveSize(sMcSaveParam* saveDesc, int* size, int* entries) {
    mcHook_computeNewSaveSize(saveDesc, size, entries);
}
#endif

//100%
INCLUDE_ASM("sharedlogin/mcreq", mcReq_getCrcInterface);
#ifdef SKIP_ASM
void mcReq_getCrcInterface(sDigestIface** iface) {
    mcHook_getCrcInterface(iface);
}
#endif

//100%
INCLUDE_ASM("sharedlogin/mcreq", mcReq_getSeekBase);
#ifdef SKIP_ASM
int mcReq_getSeekBase(void) {
    return mcHook_getSeekBase();
}
#endif

//100%
INCLUDE_ASM("sharedlogin/mcreq", mcReq_splitUnitCode);
#ifdef SKIP_ASM
void mcReq_splitUnitCode(unsigned int unit, unsigned char* portSlot) {
    switch (unit) {
    case 0:
        portSlot[0] = 0;
        portSlot[1] = 0;
        break;
    case 1:
        portSlot[0] = 0;
        portSlot[1] = 1;
        break;
    case 2:
        portSlot[0] = 0;
        portSlot[1] = 2;
        break;
    case 3:
        portSlot[0] = 0;
        portSlot[1] = 3;
        break;
    case 4:
        portSlot[0] = 1;
        portSlot[1] = 0;
        break;
    case 5:
        portSlot[0] = 1;
        portSlot[1] = 1;
        break;
    case 6:
        portSlot[0] = 1;
        portSlot[1] = 2;
        break;
    case 7:
        portSlot[0] = 1;
        portSlot[1] = 3;
        break;
    }
}
#endif

//100%
INCLUDE_ASM("sharedlogin/mcreq", mcReq_buildSearchPattern);
#ifdef SKIP_ASM
// "*name". Returns its end.
char* mcReq_buildSearchPattern(char* pattern, sMcSaveParam* saveDesc, char* name) {
    char* end = pattern + 1;

    memset(pattern, 0, 32);
    memcpy(pattern, "*", 1);
    memcopy(end, name, strlen(name));
    return end + strlen(name);
}
#endif

//100%
INCLUDE_ASM("sharedlogin/mcreq", mcReq_buildSaveNames);
#ifdef SKIP_ASM
// The directory and the file in it have the same name.
void mcReq_buildSaveNames(char* dir, char* file, sMcSaveParam* saveDesc, char* name) {
    char* end;

    memset(dir, 0, 32);
    memcpy(dir, PRODUCT_CODE, 9);
    end = dir + 9;
    memcopy(end, name, strlen(name));
    end = file + 9;
    strlen(name);
    memset(file, 0, 32);
    memcpy(file, PRODUCT_CODE, 9);
    memcopy(end, name, strlen(name));
    strlen(name);
}
#endif

//100%
INCLUDE_ASM("sharedlogin/mcreq", mcReq_stepCreate);
#ifdef SKIP_ASM
// Makes the directory, the icon, icon.sys and an empty data file, when there is room for all of it.
int mcReq_stepCreate(int result, int* status, int* value) {
    char pattern[80];
    int found;

    if (status == 0) return kMCERR_BADSTATE;
    if (value == 0) return kMCERR_BADSTATE;
    if (mcReq_current->operation != kMCOP_CREATEANY && mcReq_current->operation != kMCOP_CREATE) return kMCERR_BADSTATE;
    *status = kMCPOLL_RUNNING;
    switch (mcReq_current->state) {
    case kMCSTATE_CHECKUNIT:
        if (result == 0) {
            mcReq_buildSearchPattern(pattern, &mcReq_driver->saveDesc, mcReq_current->body.name);
            mcReq_current->state = kMCSTATE_SEARCH;
            mcReq_driver->card.getDir(pattern, mcReq_current->body.unit);
            break;
        }
        if (result == kMCERR_NOCARD) {
            if (mcReq_current->operation == kMCOP_CREATEANY) {
                mcReq_current->body.unit = mcReq_findNextSlot(mcReq_driver->units, mcReq_current->searchDir);
                if (mcReq_current->body.unit != -1) {
                    mcReq_current->state = kMCSTATE_CHECKUNIT;
                    mcReq_driver->card.checkUnit(mcReq_current->body.unit);
                    return 0;
                }
                *status = kMCPOLL_DONE;
                return mcReq_getError();
            }
            *status = kMCPOLL_DONE;
            return kMCERR_NOCARD;
        }
        *status = kMCPOLL_DONE;
        return result;
    case kMCSTATE_SEARCH:
        if (result == 0) {
            found = *value;
            if (found == 0) {
                mcReq_current->state = kMCSTATE_FREESPACE;
                mcReq_driver->card.queryFreeSpace(mcReq_current->body.unit);
                break;
            }
            if (found == 1) {
                mcReq_setError(kMCERR_EXISTS);
                mcReq_current->state = kMCSTATE_RELEASE;
                mcReq_driver->card.releaseUnit(mcReq_current->body.unit);
                break;
            }
            *status = kMCPOLL_DONE;
            return kMCERR_SHORT;
        }
        mcReq_setError(result);
        return mcReq_startReleaseCleanup(mcReq_current->body.unit, status);
    case kMCSTATE_FREESPACE:
        if (result == 0) {
            found = *value;
            if (found < 0) {
                *status = kMCPOLL_DONE;
                return kMCERR_SHORT;
            }
            if ((unsigned)found >= (unsigned)mcReq_driver->saveSize) {
                mcReq_current->state = kMCSTATE_FREEENTRIES;
                mcReq_driver->card.queryFreeEntries(mcReq_current->body.unit);
                break;
            }
            mcReq_setError(0xE);
            mcReq_current->state = kMCSTATE_RELEASE;
            mcReq_driver->card.releaseUnit(mcReq_current->body.unit);
            break;
        }
        mcReq_setError(result);
        return mcReq_startReleaseCleanup(mcReq_current->body.unit, status);
    case kMCSTATE_FREEENTRIES:
        if (result == 0) {
            found = *value;
            if (found < 0) {
                *status = kMCPOLL_DONE;
                return kMCERR_SHORT;
            }
            if ((unsigned)found >= (unsigned)mcReq_driver->entriesNeeded) {
                mcReq_buildSaveNames(mcReq_current->body.dir, mcReq_current->body.file, &mcReq_driver->saveDesc,
                                     mcReq_current->body.name);
                mcReq_current->state = kMCSTATE_MKDIR;
                mcReq_driver->card.makeDir(mcReq_current->body.dir, mcReq_driver->saveSize, mcReq_current->body.unit);
                break;
            }
            mcReq_setError(0xE);
            mcReq_current->state = kMCSTATE_RELEASE;
            mcReq_driver->card.releaseUnit(mcReq_current->body.unit);
            break;
        }
        mcReq_setError(result);
        return mcReq_startReleaseCleanup(mcReq_current->body.unit, status);
    case kMCSTATE_MKDIR:
        if (result == 0) {
            mcReq_current->state = kMCSTATE_DATAOPEN;
            mcReq_driver->card.open(mcReq_current->body.dir, mcReq_current->body.dir, mcReq_current->body.unit,
                                    MODE_CREATE);
            break;
        }
        mcReq_setError(result);
        return mcReq_startReleaseCleanup(mcReq_current->body.unit, status);
    case kMCSTATE_DATAOPEN:
        if (result == 0) {
            int fd = *value;
            if (fd >= 0) {
                mcReq_current->state = kMCSTATE_DATAFLUSH;
                mcReq_current->body.fd = fd;
                mcReq_driver->card.flush(fd);
                break;
            }
            mcReq_setError(0);
            return mcReq_startFlushCleanup(&mcReq_current->body, status);
        }
        mcReq_setError(result);
        return mcReq_startFlushCleanup(&mcReq_current->body, status);
    case kMCSTATE_DATAFLUSH:
        if (result == 0) {
            mcReq_current->state = kMCSTATE_DATACLOSE;
            mcReq_driver->card.close(mcReq_current->body.fd);
            break;
        }
        mcReq_setError(result);
        return mcReq_startCloseCleanup(&mcReq_current->body, status);
    case kMCSTATE_DATACLOSE:
        if (result == 0) {
            mcReq_current->state = kMCSTATE_ICONOPEN;
            mcReq_driver->card.open(mcReq_current->body.dir, "view.ico", mcReq_current->body.unit, MODE_CREATE);
            break;
        }
        mcReq_setError(result);
        return mcReq_startReleaseCleanup(mcReq_current->body.unit, status);
    case kMCSTATE_ICONOPEN:
        if (result == 0) {
            int fd = *value;
            mcReq_current->state = kMCSTATE_ICONWRITE;
            mcReq_current->body.fd = fd;
            mcReq_driver->card.write(fd, mcReq_driver->saveDesc.iconData, mcReq_driver->saveDesc.iconSize);
            break;
        }
        mcReq_setError(result);
        return mcReq_startReleaseCleanup(mcReq_current->body.unit, status);
    case kMCSTATE_ICONWRITE:
        if (result == 0) {
            mcReq_current->state = kMCSTATE_ICONFLUSH;
            mcReq_driver->card.flush(mcReq_current->body.fd);
            break;
        }
        mcReq_setError(result);
        return mcReq_startFlushCleanup(&mcReq_current->body, status);
    case kMCSTATE_ICONFLUSH:
        if (result == 0) {
            mcReq_current->state = kMCSTATE_ICONCLOSE;
            mcReq_driver->card.close(mcReq_current->body.fd);
            break;
        }
        mcReq_setError(result);
        return mcReq_startCloseCleanup(&mcReq_current->body, status);
    case kMCSTATE_ICONCLOSE:
        if (result == 0) {
            mcReq_current->state = kMCSTATE_ICONSYSOPEN;
            mcReq_driver->card.open(mcReq_current->body.dir, "icon.sys", mcReq_current->body.unit, MODE_CREATE);
            break;
        }
        mcReq_setError(result);
        return mcReq_startReleaseCleanup(mcReq_current->body.unit, status);
    case kMCSTATE_ICONSYSOPEN:
        if (result == 0) {
            int fd = *value;
            mcReq_current->body.fd = fd;
            mcReq_current->state = kMCSTATE_ICONSYSWRITE;
            mcReq_driver->card.write(fd, &mcReq_driver->saveDesc.icon, sizeof(sceMcIconSys));
            break;
        }
        mcReq_setError(result);
        return mcReq_startReleaseCleanup(mcReq_current->body.unit, status);
    case kMCSTATE_ICONSYSWRITE:
        if (result == 0) {
            mcReq_current->state = kMCSTATE_ICONSYSFLUSH;
            mcReq_driver->card.flush(mcReq_current->body.fd);
            break;
        }
        mcReq_setError(result);
        return mcReq_startFlushCleanup(&mcReq_current->body, status);
    case kMCSTATE_ICONSYSFLUSH:
        if (result == 0) {
            mcReq_current->state = kMCSTATE_ICONSYSCLOSE;
            mcReq_driver->card.close(mcReq_current->body.fd);
            break;
        }
        mcReq_setError(result);
        return mcReq_startCloseCleanup(&mcReq_current->body, status);
    case kMCSTATE_ICONSYSCLOSE:
        if (result == 0) {
            mcReq_current->state = kMCSTATE_RELEASE;
            mcReq_driver->card.releaseUnit(mcReq_current->body.unit);
            break;
        }
        mcReq_setError(result);
        return mcReq_startReleaseCleanup(mcReq_current->body.unit, status);
    case kMCSTATE_RELEASE:
        if (result == 0) {
            if (mcReq_current->operation == kMCOP_CREATE) {
                *status = kMCPOLL_DONE;
                return mcReq_getError();
            }
            if (mcReq_getError() == 0) {
                *status = kMCPOLL_DONE;
                return 0;
            }
            mcReq_current->body.unit = mcReq_findNextSlot(mcReq_driver->units, mcReq_current->searchDir);
            if (mcReq_current->body.unit != -1) {
                mcReq_current->state = kMCSTATE_CHECKUNIT;
                mcReq_driver->card.checkUnit(mcReq_current->body.unit);
                return 0;
            }
            *status = kMCPOLL_DONE;
            return mcReq_getError();
        }
        *status = kMCPOLL_DONE;
        return result;
    default:
        *status = kMCPOLL_DONE;
        return kMCERR_BADSTATE;
    }
    return 0;
}
#endif
//100%
INCLUDE_ASM("sharedlogin/mcreq", mcReq_stepDelete);
#ifdef SKIP_ASM
// Goes on when a file is missing or can't be deleted, and ends with the first error.
int mcReq_stepDelete(int result, int* status, int* value) {
    char pattern[80];

    if (status == 0) return kMCERR_BADSTATE;
    if (value == 0) return kMCERR_BADSTATE;
    if (mcReq_current->operation != kMCOP_DELETEANY && mcReq_current->operation != kMCOP_DELETE) return kMCERR_BADSTATE;
    *status = kMCPOLL_RUNNING;
    switch (mcReq_current->state) {
    case kMCSTATE_CHECKUNIT:
        mcReq_setError(0);
        if (result == 0) {
            mcReq_buildSearchPattern(pattern, &mcReq_driver->saveDesc, mcReq_current->body.name);
            mcReq_current->state = kMCSTATE_SEARCH;
            mcReq_driver->card.getDir(pattern, mcReq_current->body.unit);
            break;
        }
        if (result == kMCERR_NOCARD) {
            if (mcReq_current->operation == kMCOP_DELETEANY) {
                mcReq_current->body.unit = mcReq_findNextSlot(mcReq_driver->units, mcReq_current->searchDir);
                if (mcReq_current->body.unit != -1) {
                    mcReq_current->state = kMCSTATE_CHECKUNIT;
                    mcReq_driver->card.checkUnit(mcReq_current->body.unit);
                    return 0;
                }
                *status = kMCPOLL_DONE;
                return mcReq_getError();
            }
            *status = kMCPOLL_DONE;
            return kMCERR_NOCARD;
        }
        *status = kMCPOLL_DONE;
        return result;
    case kMCSTATE_SEARCH:
        if (result == 0) {
            if (*value == 1) {
                mcReq_driver->card.getFoundName(mcReq_current->body.dir);
                mcReq_current->state = kMCSTATE_ICONSYSDELETE;
                mcReq_driver->card.deleteFile(mcReq_current->body.dir, "icon.sys", mcReq_current->body.unit);
                break;
            }
            if (*value == 0) {
                mcReq_setError(kMCERR_NOTFOUND);
                return mcReq_startReleaseCleanup(mcReq_current->body.unit, status);
            }
            *status = kMCPOLL_DONE;
            return kMCERR_SHORT;
        }
        mcReq_setError(result);
        return mcReq_startReleaseCleanup(mcReq_current->body.unit, status);
    case kMCSTATE_ICONSYSDELETE:
        if (result == kMCERR_NOCARD) {
            if (mcReq_getError() == 0) mcReq_setError(result);
            return mcReq_startReleaseCleanup(mcReq_current->body.unit, status);
        }
        if (result != kMCERR_NOTFOUND) {
            if (mcReq_getError() == 0) mcReq_setError(result);
        }
        mcReq_current->state = kMCSTATE_ICONDELETE;
        mcReq_driver->card.deleteFile(mcReq_current->body.dir, "view.ico", mcReq_current->body.unit);
        break;
    case kMCSTATE_ICONDELETE:
        if (result == kMCERR_NOCARD) {
            if (mcReq_getError() == 0) mcReq_setError(result);
            return mcReq_startReleaseCleanup(mcReq_current->body.unit, status);
        }
        if (result != kMCERR_NOTFOUND) {
            if (mcReq_getError() == 0) mcReq_setError(result);
        }
        mcReq_current->state = kMCSTATE_DATADELETE;
        mcReq_driver->card.deleteFile(mcReq_current->body.dir, mcReq_current->body.dir, mcReq_current->body.unit);
        break;
    case kMCSTATE_DATADELETE:
        if (result == kMCERR_NOCARD) {
            if (mcReq_getError() == 0) mcReq_setError(result);
            return mcReq_startReleaseCleanup(mcReq_current->body.unit, status);
        }
        if (result != kMCERR_NOTFOUND) {
            if (mcReq_getError() == 0) mcReq_setError(result);
        }
        mcReq_current->state = kMCSTATE_RMDIR;
        mcReq_driver->card.deleteDir(mcReq_current->body.dir, mcReq_current->body.unit);
        break;
    case kMCSTATE_RMDIR:
        if (result == 0) {
            if (mcReq_getError() == 0) mcReq_setError(0);
            mcReq_current->state = kMCSTATE_RELEASE;
            mcReq_driver->card.releaseUnit(mcReq_current->body.unit);
            break;
        }
        if (mcReq_getError() == 0) mcReq_setError(result);
        return mcReq_startReleaseCleanup(mcReq_current->body.unit, status);
    case kMCSTATE_RELEASE:
        if (result == 0) {
            if (mcReq_current->operation == kMCOP_DELETE) {
                *status = kMCPOLL_DONE;
                return mcReq_getError();
            }
            if (mcReq_getError() == 0) {
                *status = kMCPOLL_DONE;
                return 0;
            }
            mcReq_current->body.unit = mcReq_findNextSlot(mcReq_driver->units, mcReq_current->searchDir);
            if (mcReq_current->body.unit != -1) {
                mcReq_current->state = kMCSTATE_CHECKUNIT;
                mcReq_driver->card.checkUnit(mcReq_current->body.unit);
                return 0;
            }
            *status = kMCPOLL_DONE;
            return mcReq_getError();
        }
        *status = kMCPOLL_DONE;
        return result;
    default:
        *status = kMCPOLL_DONE;
        return kMCERR_BADSTATE;
    }
    return 0;
}
#endif
//100%
INCLUDE_ASM("sharedlogin/mcreq", mcHook_acceptDirEntry);
#ifdef SKIP_ASM
int mcHook_acceptDirEntry(char* name) {
    return 1;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/mcreq", mcHook_computeNewSaveSize);
#ifdef SKIP_ASM
static inline unsigned int roundUpToKB(unsigned int size) {
    if (size & 0x3FF) return ((size >> 10) + 1) << 10;
    return (size >> 10) << 10;
}

// The records, the icon, and 5 KB for icon.sys and the directory.
void mcHook_computeNewSaveSize(sMcSaveParam* saveDesc, int* size, int* entries) {
    unsigned int recordSize = roundUpToKB(saveDesc->recordSize);
    unsigned int iconSize = roundUpToKB(saveDesc->iconSize);

    *size = recordSize + iconSize + 5 * 1024;
    *entries = 3;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/mcreq", mcHook_getCrcInterface);
#ifdef SKIP_ASM
void mcHook_getCrcInterface(sDigestIface** iface) {
    sDigestIface* crc = crcIface_get();

    if (iface) *iface = crc;
}
#endif

// 1 when a request starts, 0 when the card can be taken out again.
void mcHook_notifyBusy(int busy) {
}

//100%
INCLUDE_ASM("sharedlogin/mcreq", mcHook_getSeekBase);
#ifdef SKIP_ASM
int mcHook_getSeekBase(void) {
    return 0;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/mcreq", mcHook_checkSaveDescription);
#ifdef SKIP_ASM
int mcHook_checkSaveDescription(sMcSaveParam* saveDesc) {
    return saveDesc ? 0 : kMCERR_BADARGUMENT;
}
#endif
