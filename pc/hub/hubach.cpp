// pc/hub/hubach.cpp: the achievements' list, its words and numbers, and what each rider wears (round ACGAME; HUB.md
// section 97; pc/hub/hubach.h). Host build only.
//
// The list is generated (achievements.inc, tools/online/gen_achievements.py): ids, names, goals, signs, rewards and the
// sentence of each step. The hub sends ids and numbers only. What a rider wears comes with every list of riders (their
// `look`) and is kept here by name, as the trails are (pc/trails.cpp): a race's results, a loading card and the name over
// a rider know names only.
#include <pthread.h>
#include <stdio.h>
#include <string.h>

#include "hubach.h"
#include "hubui.h"

namespace {

#include "achievements.inc"

const int kNumAchs = (int)(sizeof kAchs / sizeof kAchs[0]);
const int kNumSpecials = (int)(sizeof kSpecials / sizeof kSpecials[0]);
const int kNumRewards = (int)(sizeof kRewards / sizeof kRewards[0]);
typedef char ListFits[kNumAchs <= kPcHubAchMax && kNumSpecials <= kPcHubAchSpecialMax ? 1 : -1];

const char* const kKeys[kPcHubRewardKinds] = {"title", "trail", "nameplate", "mark", "banner", "frame", "card"};
const char* const kKindNames[kPcHubRewardKinds] = {"Title", "Trail", "Nameplate", "Name mark", "Banner", "Level frame",
                                                   "Loading card"};
const char* const kPageNames[kPcHubRewardKinds] = {"Titles", "Trails", "Nameplates", "Name marks", "Banners",
                                                   "Level frames", "Loading cards"};
const char* const kGroupNames[kPcHubAchGroups] = {"The mountain", "Races", "Tricks", "Free Ride", "With others",
                                                  "The long haul", "Track Packs"};

enum { kWornMax = 160 };            ///< riders heard of (friends 100, a lobby, a party, a profile's)
struct Heard {
    char name[kPcHubNameMax];
    unsigned int at;                ///< the order of hearing (the oldest goes)
    PcHubWorn w;
};
pthread_mutex_t gMu = PTHREAD_MUTEX_INITIALIZER;
Heard gHeard[kWornMax];
unsigned int gHeardAt;

} // namespace

int PcHubAchCount(void) { return kNumAchs; }
const PcHubAch& PcHubAchAt(int i) { return kAchs[i >= 0 && i < kNumAchs ? i : 0]; }
int PcHubAchSpecialCount(void) { return kNumSpecials; }
const PcHubAchSpecial& PcHubAchSpecialAt(int i) { return kSpecials[i >= 0 && i < kNumSpecials ? i : 0]; }

const PcHubAchStep& PcHubAchStepAt(int i, int step)
{
    const PcHubAch& a = PcHubAchAt(i);
    step = step < 1 ? 1 : step > a.steps ? a.steps : step;
    return kSteps[a.first + step - 1];
}

int PcHubAchOf(const char* id)
{
    for (int i = 0; id && i < kNumAchs; i++)
        if (!strcmp(kAchs[i].id, id))
            return i;
    for (int i = 0; id && i < kNumSpecials; i++)
        if (!strcmp(kSpecials[i].id, id))
            return kPcHubAchMax + i;
    return -1;
}

const char* PcHubAchId(int ach)
{
    return ach >= 0 && ach < kNumAchs ? kAchs[ach].id
           : ach >= kPcHubAchMax && ach < kPcHubAchMax + kNumSpecials ? kSpecials[ach - kPcHubAchMax].id : "";
}

const char* PcHubAchName(int ach)
{
    return ach >= 0 && ach < kNumAchs ? kAchs[ach].name
           : ach >= kPcHubAchMax && ach < kPcHubAchMax + kNumSpecials ? kSpecials[ach - kPcHubAchMax].name : "";
}

const char* PcHubAchGroupName(int group)
{
    return group >= 0 && group < kPcHubAchGroups ? kGroupNames[group] : "";
}

const char* PcHubSignKey(int sign)
{
    static const char* const kSigns[4] = {"green", "blue", "black", "double"};
    return kSigns[sign & 3];
}

int PcHubSignXp(int sign) { return kSignXp[sign & 3]; }

int PcHubRewardCount(void) { return kNumRewards; }
const PcHubReward& PcHubRewardAt(int i) { return kRewards[i >= 0 && i < kNumRewards ? i : 0]; }

const PcHubReward* PcHubRewardOf(int kind, const char* id)
{
    for (int i = 0; id && i < kNumRewards; i++)
        if (kRewards[i].kind == kind && !strcmp(kRewards[i].id, id))
            return &kRewards[i];
    return 0;
}

const char* PcHubRewardKey(int kind) { return kind >= 0 && kind < kPcHubRewardKinds ? kKeys[kind] : ""; }
const char* PcHubRewardKindName(int kind) { return kind >= 0 && kind < kPcHubRewardKinds ? kKindNames[kind] : ""; }
const char* PcHubRewardPageName(int kind) { return kind >= 0 && kind < kPcHubRewardKinds ? kPageNames[kind] : ""; }

int PcHubRewardKindOf(const char* key)
{
    for (int k = 0; key && k < kPcHubRewardKinds; k++)
        if (!strcmp(kKeys[k], key))
            return k;
    return -1;
}

const char* PcHubRewardName(int kind, const char* id, char* buf, int size)
{
    const PcHubReward* r = PcHubRewardOf(kind, id);
    snprintf(buf, size, "%s", r ? r->name : id ? id : "");
    for (int i = 0; !r && buf[i]; i++) {        // (a season's rank title: its id's words)
        if (buf[i] == '-')
            buf[i] = ' ';
        if ((i == 0 || buf[i - 1] == ' ') && buf[i] >= 'a' && buf[i] <= 'z')
            buf[i] = (char)(buf[i] - 'a' + 'A');
    }
    return buf;
}

const char* PcHubAchNumber(int n, int unit, char* buf, int size)
{
    n = n < 0 ? 0 : n;
    if (unit == kPcHubAchUnitCm) {
        const int tenths = n / 10000;           // (0.1 km, never rounded up to a goal)
        snprintf(buf, size, tenths % 10 ? "%d.%d km" : "%d km", tenths / 10, tenths % 10);
    } else if (unit == kPcHubAchUnitMs) {
        const int min = n / 60000;
        if (min < 60)
            snprintf(buf, size, "%d min", min);
        else
            snprintf(buf, size, min % 60 ? "%d h %d min" : "%d h", min / 60, min % 60);
    } else if (unit == kPcHubAchUnitSpeed) {
        snprintf(buf, size, "%d km/h", (int)(n * 0.036));
    } else {
        const char* tail = unit == kPcHubAchUnitM ? " m" : unit == kPcHubAchUnitPercent ? " %" : "";
        if (n >= 1000000)
            snprintf(buf, size, "%d,%03d,%03d%s", n / 1000000, n / 1000 % 1000, n % 1000, tail);
        else if (n >= 1000)
            snprintf(buf, size, "%d,%03d%s", n / 1000, n % 1000, tail);
        else
            snprintf(buf, size, "%d%s", n, tail);
    }
    return buf;
}

// ---- what riders wear ----

void PcHubWornHeard(const char* name, const PcHubWorn& w)
{
    if (!name || !name[0])
        return;
    pthread_mutex_lock(&gMu);
    Heard* h = 0;
    for (int i = 0; i < kWornMax && !h; i++)
        if (gHeard[i].at && !strncmp(gHeard[i].name, name, kPcHubNameMax - 1))
            h = &gHeard[i];
    if (!h) {
        h = &gHeard[0];
        for (int i = 1; i < kWornMax; i++)
            if (gHeard[i].at < h->at)
                h = &gHeard[i];
        snprintf(h->name, sizeof h->name, "%s", name);
    }
    h->w = w;
    h->at = ++gHeardAt;
    pthread_mutex_unlock(&gMu);
}

int PcHubWornOf(const char* name, PcHubWorn* out)
{
    int found = 0;
    memset(out, 0, sizeof *out);
    if (!name || !name[0])
        return 0;
    pthread_mutex_lock(&gMu);
    for (int i = 0; i < kWornMax && !found; i++)
        if (gHeard[i].at && !strncmp(gHeard[i].name, name, kPcHubNameMax - 1)) {
            *out = gHeard[i].w;
            found = 1;
        }
    pthread_mutex_unlock(&gMu);
    return found;
}

int PcHubUiNameplate(const char* name, const PcUiRect& r, float a)
{
    PcHubWorn w;
    return PcHubWornOf(name, &w) && w.id[kPcHubRewardNameplate][0]
           && PcUiArtNameplate(w.id[kPcHubRewardNameplate], r, a);
}

float PcHubUiMarkWidth(const char* name, float size)
{
    PcHubWorn w;
    return PcHubWornOf(name, &w) && w.id[kPcHubRewardMark][0] ? size + 0.3f * size : 0.0f;
}

float PcHubUiMark(const char* name, float x, float cy, float size, float a)
{
    PcHubWorn w;
    if (!PcHubWornOf(name, &w) || !w.id[kPcHubRewardMark][0]
        || !PcUiArtMark(w.id[kPcHubRewardMark], x + 0.3f * size, cy - 0.5f * size, size, a))
        return 0.0f;
    return size + 0.3f * size;
}

void PcHubUiRiderLevel(float cx, float cy, float radius, int level, const char* name, float a)
{
    PcHubWorn w;
    if (PcHubWornOf(name, &w) && w.id[kPcHubRewardFrame][0])
        PcHubUiLevelFrame(cx, cy, radius, level, w.id[kPcHubRewardFrame], a);
    else
        PcHubUiLevel(cx, cy, radius, level, a);
}

extern "C" const char* PcHubMarkOver(const char* name)
{
    static char id[kPcHubRewardIdMax];
    PcHubWorn w;
    PcHubWornOf(name, &w);
    memcpy(id, w.id[kPcHubRewardMark], sizeof id);
    return id;
}

PcUiRect PcHubUiCardInner(const PcUiRect& r)
{
    PcHubWorn w;
    PcHubWornOf(PcHubGetMe().name, &w);
    return PcUiArtCardInner(w.id[kPcHubRewardCard], r);
}

void PcHubUiCard(const PcUiRect& r, float a)
{
    PcHubWorn w;
    PcHubWornOf(PcHubGetMe().name, &w);
    if (w.id[kPcHubRewardCard][0])
        PcUiArtCard(w.id[kPcHubRewardCard], r, a);
}
