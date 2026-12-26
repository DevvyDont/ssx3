#include "common.h"
#include "ealib/ealib.h"
#include "ealib/pathi.h"
#include "ealib/pathlib.h"

// Pathfinder's events: a player's list of up to 16 that wait or are under way. Matched in part in candidtheartist's
// fork (github.com/candidtheartist/ssx3).

void func_003D16E8(void) {
}

//100%
INCLUDE_ASM("ealib/path/pathevent", PATH_postEvent);
#ifdef SKIP_ASM
static inline unsigned int has(unsigned int a, unsigned int b) {
    return a & b;
}

// Posts an event of the path file to every player of its group. prog: the group in bits 8..11, the event's number
// below.
// EA's slip: it does not look whether PATHI_copyevent found room, and stamps the time through a null pointer then.
int PATH_postEvent(int mask, short prog) {
    int result = 0;
    unsigned int group;
    unsigned int i;

    if (PATHI_initializedFlag == 0 || PATHI_selectedId != 0 || PATHI_selectPlayer(-1) == 0) {
        return kPATHERR_NOTREADY;
    }
    group = 0x1000000 << ((prog & 0xF00) >> 8);
    prog &= 0xFF;
    for (i = 0; i < kPATH_MAXPLAYERS; i++) {
        unsigned int playerId;
        PATHFILE *file;
        PATHEVENT *event;
        PATHEVENT *pending;
        unsigned int id;
        int k, err;

        if (PATHI_players[i].file == 0) continue;
        playerId = PATHI_players[i].id;
        if (has(playerId, group) == 0) continue;
        if (has(PATHID_GROUP(playerId), mask) == 0) continue;
        if (has(PATHID_CLASS(playerId), mask) == 0) continue;
        if (PATHI_selectPlayer(i & 0xFF) == 0) continue;
        file = PATHI_selectedPlayer->file;
        if (prog >= file->nevents) {
            result = kPATHERR_BAD;
            break;
        }
        event = (PATHEVENT *)((int *)file + PATHI_selectedPlayer->eventoffsets[prog]);
        if (event->c.word & kPATHEVENT_DISABLED) continue;
        err = kPATHERR_NOVOICE;
        event = PATHI_copyevent(event);
        id = PATHI_players[i].id;
        id &= 0xFF000000;
        for (k = 0; k < kPATH_MAXPLAYERS; k++) {
            int n;
            if (PATHI_players[k].file == 0) continue;
            if ((PATHI_players[k].id & id) != id) continue;
            n = PATHI_players[k].nevents;
            if (n >= kPATH_MAXEVENTS) {
                result = kPATHERR_BAD;
                goto next;
            }
            err = 0;
            pending = event;
            pending->start = pending->lastrun = pathxSND_getTimeMs();
            PATHI_players[k].events[n] = pending;
            n++;
            PATHI_players[k].nevents = n;
        }
        result = err;
    next:;
    }
    PATHI_selectedId = 0;
    PATHI_selectedPlayer = 0;
    return result;
}
#endif

//100%
INCLUDE_ASM("ealib/path/pathevent", PATH_cancelEvents);
#ifdef SKIP_ASM
// Drops the waiting events of the players of a mask. EA's slip: PATHI_removeEvent moves the list down over the one it
// takes out, and the loop goes on to the next place, so every other event stays.
void PATH_cancelEvents(unsigned int mask) {
    int i, j;
    unsigned int id, classBits, groupBits;

    if (PATHI_initializedFlag != 0 && PATHI_selectedId == 0 && PATHI_selectPlayer(-1) != 0) {
        for (i = 0; i < kPATH_MAXPLAYERS; i++) {
            if (PATHI_players[i].file != 0) {
                id = PATHI_players[i].id;
                classBits = PATHID_CLASS(id);
                if ((classBits & mask) != 0 && (groupBits = PATHID_GROUP(id), (groupBits & mask) != 0)
                    && PATHI_selectPlayer(i & 0xFF) != 0) {
                    for (j = 0; j < kPATH_MAXEVENTS; j++) {
                        if (PATHI_selectedPlayer->events[j] != 0) {
                            PATHI_removeEvent(j, 2);
                        }
                    }
                }
            }
        }
        PATHI_selectedPlayer = 0;
        PATHI_selectedId = 0;
    }
}
#endif

//100%
INCLUDE_ASM("ealib/path/pathevent", PATH_countPendingEvents);
#ifdef SKIP_ASM
// The waiting events of the first player of a group.
int PATH_countPendingEvents(unsigned int mask) {
    int cnt = 0;
    int i, j;

    if (PATHI_initializedFlag == 0 || PATHI_selectedId != 0 || PATHI_selectPlayer(-1) == 0) {
        return kPATHERR_NOTREADY;
    }
    mask &= 0x0F000000;
    for (i = 0; i < kPATH_MAXPLAYERS; i++) {
        if (PATHI_players[i].file == 0) continue;
        if ((PATHI_players[i].id & mask) == 0) continue;
        if (PATHI_selectPlayer(i & 0xFF)) {
            for (j = 0; j < kPATH_MAXEVENTS; j++) {
                if (PATHI_selectedPlayer->events[j]) cnt++;
            }
            break;
        }
    }
    PATHI_selectedId = 0;
    PATHI_selectedPlayer = 0;
    return cnt;
}
#endif

//100%
INCLUDE_ASM("ealib/path/pathevent", PATHI_removeEvent);
#ifdef SKIP_ASM
// Takes an event off the selected player's list. One in the player's own buffer is closed up over, and the others'
// pointers follow; any other goes to the game's release callback. reason: 1 timed out, 2 cancelled, 3 done.
void PATHI_removeEvent(int idx, int reason) {
    PATHEVENT *event = PATHI_selectedPlayer->events[idx];
    int size = PATHEVENT_SIZE(event);
    struct {
        short words[8];
    } save;
    char *end;
    PATHPLAYER *pathPlayer;
    unsigned int i;

    save = *(__typeof__(save) *)event;      // unused
    end = PATHI_selectedPlayer->eventbuf + sizeof(PATHI_selectedPlayer->eventbuf);
    if ((char *)event >= PATHI_selectedPlayer->eventbuf && (char *)event < end) {
        func_0041605C(event, (char *)event + size, end - (char *)event);
        // 17: one more than there are, the first word of the buffer
        for (i = 0; i < 17; i++) {
            PATHEVENT *other = PATHI_selectedPlayer->events[i];
            if (other > event && (char *)other < end) {
                PATHI_selectedPlayer->events[i] = (PATHEVENT *)((char *)other - size);
            }
        }
    } else if (PATHI_releaseCallback) {
        PATHI_releaseCallback(event, reason);
    }
    pathPlayer = PATHI_selectedPlayer;
    pathPlayer->events[idx] = 0;
    for (idx++; idx < kPATH_MAXEVENTS; idx++) pathPlayer->events[idx - 1] = pathPlayer->events[idx];
    PATHI_selectedPlayer->nevents--;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/path/pathevent", PATHI_runEventItems);
#ifdef SKIP_ASM
// Runs an event of the selected player from where it was, up to the first item that must wait, and returns how many it
// got through. An item whose time is past is skipped.
int PATHI_runEventItems(int n) {
    PATHEVENT *event = PATHI_selectedPlayer->events[n];
    unsigned int i = event->c.f.curitem;
    int ret = 0;
    PATHITEM *item;

    if (i < event->c.f.nitems) {
        do {
            item = &event->items[i];
            if (item->time != 0) {
                if (item->time < event->start) item->time += PATHI_tick;
                if (item->time < PATHI_tick) item->what.flags |= kPATHITEM_SKIP;
            }
            if (!(item->what.flags & kPATHITEM_SKIP)) {
                if (!PATHI_executeEvent(event, item)) break;
            }
            ret++;
            i++;
            event->lastrun = PATHI_tick;
            event->c.f.curitem++;
        } while (i < event->c.f.nitems);
    }
    return ret;
}
#endif

//100%
INCLUDE_ASM("ealib/path/pathevent", PATHI_serviceEvents);
#ifdef SKIP_ASM
// Runs the selected player's events, drops those that are done or timed out, and returns how many items ran.
int PATHI_serviceEvents(void) {
    int i;
    int sum = 0;
    PATHEVENT *event;
    int reason;
    unsigned int counts;

    for (i = 0; i < kPATH_MAXEVENTS; i++) {
        if (i >= PATHI_selectedPlayer->nevents) {
            PATHI_selectedPlayer->events[i] = 0;
            continue;
        }
        event = PATHI_selectedPlayer->events[i];
        if (event == 0) break;
        counts = event->c.word;
        reason = ((counts >> 22) & 0x3F) < ((counts >> 16) & 0x3F) ? 0 : 3;     // curitem, nitems
        if (event->timeout != 0) {
            if (event->start + event->timeout < PATHI_tick) reason = 1;
        }
        if (reason != 0) {
            PATHI_removeEvent(i, reason);
            i--;
        } else {
            sum += PATHI_runEventItems(i);
        }
    }
    return sum;
}
#endif

//100%
INCLUDE_ASM("ealib/path/pathevent", PATHI_queueEvent);
#ifdef SKIP_ASM
// Puts an event of the players' buffer on the list of every player with all of the mask's class and group bits.
int PATHI_queueEvent(unsigned int mask, PATHEVENT *event) {
    unsigned int id = mask & 0xFF000000;
    int i, ret = kPATHERR_NOVOICE;

    for (i = 0; i < kPATH_MAXPLAYERS; i++) {
        if (PATHI_players[i].file != 0 && (PATHI_players[i].id & id) == id) {
            int slot = PATHI_players[i].nevents;
            if (slot >= kPATH_MAXEVENTS) return kPATHERR_BAD;
            ret = 0;
            event->start = event->lastrun = pathxSND_getTimeMs();
            PATHI_players[i].events[slot] = event;
            slot++;
            PATHI_players[i].nevents = slot;
        }
    }
    return ret;
}
#endif

//100%
INCLUDE_ASM("ealib/path/pathevent", PATHI_copyevent);
#ifdef SKIP_ASM
// Copies an event into the selected player's buffer, behind those that are there; 0 when it does not fit.
PATHEVENT *PATHI_copyevent(PATHEVENT *event) {
    int size;
    PATHEVENT **slot;
    PATHEVENT *other;
    char *end;
    char *cur;
    unsigned int i;

    end = PATHI_selectedPlayer->eventbuf + sizeof(PATHI_selectedPlayer->eventbuf);
    cur = PATHI_selectedPlayer->eventbuf;
    slot = PATHI_selectedPlayer->events;
    size = PATHEVENT_SIZE(event);
    for (i = 0; i < kPATH_MAXEVENTS; i++, slot++) {
        other = *slot;
        if ((char *)other >= cur) {
            if ((char *)other < end) {
                cur += PATHEVENT_SIZE(other);
            }
        }
    }
    if (cur + size < end) {
        func_0041605C(cur, event, size);
        return (PATHEVENT *)cur;
    }
    if (PATHI_debugFlags & 0x120) {
        PATHI_debugPrintf(str_PATHI_copyevent_can_t_add_new_event_size, size, end - cur);
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/path/pathevent", PATHI_isPendingItemSkipped);
#ifdef SKIP_ASM
// Whether the first item of this type is over with in a waiting event of the same number as this one.
int PATHI_isPendingItemSkipped(PATHEVENT *event, int itemType) {
    int i;
    unsigned int j;
    PATHEVENT *pending;
    PATHITEM *item;

    for (i = 0; i < kPATH_MAXEVENTS; i++) {
        pending = PATHI_selectedPlayer->events[i];
        if (pending != 0 && pending->c.b.number == event->c.b.number) {
            for (j = 0; j < PATHEVENT_NITEMS(pending); j++) {
                item = &pending->items[j];
                if (PATHITEM_TYPE(item) == itemType) {
                    return (item->what.flags >> 26) & 1;    // kPATHITEM_SKIP
                }
            }
        }
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/path/pathevent", PATHI_setEventDisabled);
#ifdef SKIP_ASM
// Turns the file's event of this one's number off or on, for PATH_postEvent.
void PATHI_setEventDisabled(PATHEVENT *event, int disable) {
    PATHPLAYER *pathPlayer = PATHI_selectedPlayer;
    PATHEVENT *eventDef = PATHI_EVENT(pathPlayer, event->c.b.number);

    if (eventDef != 0) {
        eventDef->c.word = (eventDef->c.word & ~kPATHEVENT_DISABLED) | ((disable & 1) << 29);
    }
}
#endif

//100%
INCLUDE_ASM("ealib/path/pathevent", PATHI_enableAllEvents);
#ifdef SKIP_ASM
void PATHI_enableAllEvents(void) {
    int i;

    for (i = 0; i < PATHI_selectedPlayer->file->nevents; i++) {
        PATHEVENT *eventDef = PATHI_EVENT(PATHI_selectedPlayer, i);
        if (eventDef != 0) {
            eventDef->c.word &= ~kPATHEVENT_DISABLED;
        }
    }
}
#endif
