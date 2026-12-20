// pc/controls/devices.c: the controllers core (see devices.h; docs/port/CONTROLS.md section 6). Host build only.
#include "devices.h"

#include "../../host/plat/hostlog.h"
#include "../../host/plat/input.h"

#include <ctype.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// ---- settings -------------------------------------------------------------------------------------------------------

void PcDevDefaults(PcDevSettings* s)
{
    memset(s, 0, sizeof *s);
    s->player = kPcDevAuto;
    s->layout = 0;
    s->vibration = 100;
    s->prompts = kPcDevPromptsAuto;
    s->stick = kPcDevStickPS2;
    s->lsDeadzone = s->rsDeadzone = 25;
    s->stickOuter = 0;
    s->l2Press = s->r2Press = 30;
    s->triggerRelease = 0;
    s->triggerMode = kPcDevThreshold;
}

static const char* const kPlayerNames[] = {"auto", "1", "2", "unused", "ignored"};
static const char* const kPromptNames[] = {"auto", "xbox", "playstation", "switch", "ps2"};
static const char* const kStickNames[] = {"ps2", "radial"};
static const char* const kModeNames[] = {"threshold", "rapid"};
static const char* const kLayoutNames[] = {"default", "pro"};

/** @p v's index in @p names (@p n of them, case-blind), or -1. */
static int Pick(const char* v, const char* const* names, int n)
{
    int i;
    for (i = 0; i < n; i++) {
        const char* a = v;
        const char* b = names[i];
        while (*a && *b && tolower((unsigned char)*a) == *b)
            a++, b++;
        if (!*a && !*b)
            return i;
    }
    return -1;
}

/** @p v as an integer in [@p lo, @p hi]. @return 1, or 0 when it is no number or out of range */
static int Int(const char* v, int lo, int hi, int* out)
{
    char* end;
    long n = strtol(v, &end, 10);
    if (end == v || *end || n < lo || n > hi)
        return 0;
    *out = (int)n;
    return 1;
}

/** Sets @p s's @p key from @p value. @return 1, or 0 (unknown key, bad value) */
static int SetValue(PcDevSettings* s, const char* key, const char* value)
{
    int v;
    if (!strcmp(key, "player") && (v = Pick(value, kPlayerNames, 5)) >= 0)
        s->player = v;
    else if (!strcmp(key, "layout") && (v = Pick(value, kLayoutNames, 2)) >= 0)
        s->layout = v;
    else if (!strcmp(key, "vibration") && Int(value, 0, 100, &v) && v % 25 == 0)
        s->vibration = v;
    else if (!strcmp(key, "prompts") && (v = Pick(value, kPromptNames, 5)) >= 0)
        s->prompts = v;
    else if (!strcmp(key, "stick_response") && (v = Pick(value, kStickNames, 2)) >= 0)
        s->stick = v;
    else if (!strcmp(key, "ls_deadzone") && Int(value, 0, 50, &v))
        s->lsDeadzone = v;
    else if (!strcmp(key, "rs_deadzone") && Int(value, 0, 50, &v))
        s->rsDeadzone = v;
    else if (!strcmp(key, "stick_outer") && Int(value, 0, 30, &v))
        s->stickOuter = v;
    else if (!strcmp(key, "l2_press") && Int(value, 3, 153, &v))
        s->l2Press = v;
    else if (!strcmp(key, "r2_press") && Int(value, 3, 153, &v))
        s->r2Press = v;
    else if (!strcmp(key, "trigger_release") && Int(value, 0, 51, &v))
        s->triggerRelease = v;
    else if (!strcmp(key, "trigger_mode") && (v = Pick(value, kModeNames, 2)) >= 0)
        s->triggerMode = v;
    else
        return 0;
    return 1;
}

/** @p s's @p key as text into @p out. @return 1, or 0 (unknown key) */
static int GetValue(const PcDevSettings* s, const char* key, char* out, int size)
{
    if (!strcmp(key, "player"))
        snprintf(out, size, "%s", kPlayerNames[s->player]);
    else if (!strcmp(key, "layout"))
        snprintf(out, size, "%s", kLayoutNames[s->layout]);
    else if (!strcmp(key, "vibration"))
        snprintf(out, size, "%d", s->vibration);
    else if (!strcmp(key, "prompts"))
        snprintf(out, size, "%s", kPromptNames[s->prompts]);
    else if (!strcmp(key, "stick_response"))
        snprintf(out, size, "%s", kStickNames[s->stick]);
    else if (!strcmp(key, "ls_deadzone"))
        snprintf(out, size, "%d", s->lsDeadzone);
    else if (!strcmp(key, "rs_deadzone"))
        snprintf(out, size, "%d", s->rsDeadzone);
    else if (!strcmp(key, "stick_outer"))
        snprintf(out, size, "%d", s->stickOuter);
    else if (!strcmp(key, "l2_press"))
        snprintf(out, size, "%d", s->l2Press);
    else if (!strcmp(key, "r2_press"))
        snprintf(out, size, "%d", s->r2Press);
    else if (!strcmp(key, "trigger_release"))
        snprintf(out, size, "%d", s->triggerRelease);
    else if (!strcmp(key, "trigger_mode"))
        snprintf(out, size, "%s", kModeNames[s->triggerMode]);
    else
        return 0;
    return 1;
}

/** The keys written per controller, in order (after name; then twin and used). */
static const char* const kKeys[] = {"player", "layout", "vibration", "prompts", "stick_response", "ls_deadzone",
                                    "rs_deadzone", "stick_outer", "l2_press", "r2_press", "trigger_release",
                                    "trigger_mode"};
enum { kNumKeys = sizeof kKeys / sizeof kKeys[0] };

/** @p s copied into @p out (@p size), as a file's text may hold it: printable ASCII, no [ ] ; = (they read "_"). */
static void Clean(const char* s, char* out, int size)
{
    int n = 0;
    for (; s && *s && n < size - 1; s++) {
        unsigned char c = (unsigned char)*s;
        out[n++] = c < 0x20 || c >= 0x7F || c == '[' || c == ']' || c == ';' || c == '=' ? '_' : (char)c;
    }
    while (n && out[n - 1] == ' ')
        n--;
    out[n] = 0;
}

// ---- the registry ------------------------------------------------------------------------------------------------

void PcDevInit(PcDevModel* m, int classic, int takeoverMs)
{
    int i;
    memset(m, 0, sizeof *m);
    m->active[0] = m->active[1] = -1;
    m->keyboard = 0;
    m->keyboardLayout = -1;
    m->classic = classic != 0;
    m->takeoverMs = takeoverMs > 0 ? takeoverMs : 1000;
    for (i = 0; i < kPcDevMax; i++)
        m->dev[i].inherit = -1;
}

int PcDevById(const PcDevModel* m, const char* id)
{
    int i;
    for (i = 0; id && *id && i < kPcDevMax; i++)
        if (m->dev[i].id[0] && !strcmp(m->dev[i].id, id))
            return i;
    return -1;
}

int PcDevByHandle(const PcDevModel* m, unsigned int handle)
{
    int i;
    for (i = 0; i < kPcDevMax; i++)
        if (m->dev[i].id[0] && m->dev[i].open && m->dev[i].handle == handle)
            return i;
    return -1;
}

/** A new entry for identity @p id: a free one, else one neither present nor saved, else one not present. */
static int NewEntry(PcDevModel* m, const char* id)
{
    int i, pick = -1;
    for (i = 0; i < kPcDevMax && pick < 0; i++)
        if (!m->dev[i].id[0])
            pick = i;
    for (i = 0; i < kPcDevMax && pick < 0; i++)
        if (!m->dev[i].present && !m->dev[i].saved)
            pick = i;
    for (i = 0; i < kPcDevMax && pick < 0; i++)
        if (!m->dev[i].present)
            pick = i;
    if (pick < 0)
        return -1;
    if (m->dev[pick].id[0])
        HostLog("input", "controllers: %d known, \"%s\" forgotten for \"%s\"", kPcDevMax, m->dev[pick].id, id);
    memset(&m->dev[pick], 0, sizeof m->dev[pick]);
    snprintf(m->dev[pick].id, kPcDevIdMax, "%s", id);
    PcDevDefaults(&m->dev[pick].set);
    m->dev[pick].inherit = -1;
    m->dev[pick].lastActivity = m->dev[pick].lastPress = -1;
    for (i = 0; i < kPcDevPressRing; i++)
        m->dev[pick].pressTimes[i] = -1;
    for (i = 0; i < kPcDevMax; i++) {               // no stale counts against the old entry
        m->dev[i].corr[pick] = 0;
        if (m->active[0] == pick)
            m->active[0] = -1;
        if (m->active[1] == pick)
            m->active[1] = -1;
    }
    return pick;
}

const PcDevSettings* PcDevSettingsOf(const PcDevModel* m, int d)
{
    static PcDevSettings sDefaults;
    static int sMade;
    if (!sMade) {
        PcDevDefaults(&sDefaults);
        sMade = 1;
    }
    return m->classic || d < 0 || d >= kPcDevMax ? &sDefaults : &m->dev[d].set;
}

/** Entry @p d's Player setting in effect. */
static int Player(const PcDevModel* m, int d)
{
    return PcDevSettingsOf(m, d)->player;
}

/** The base of an identity from @p f: "VVVV:PPPP:" and the serial, else the name. */
static void IdBase(const PcDevFacts* f, char* out, int size)
{
    char tail[kPcDevNameMax];
    Clean(f->serial[0] ? f->serial : f->name, tail, sizeof tail);
    snprintf(out, size, "%04X:%04X:%s", f->vid, f->pid, tail[0] ? tail : "?");
}

/** Whether entry @p d is a controller with @p f's VID, PID and name. */
static int SameModel(const PcDev* d, const PcDevFacts* f)
{
    char a[kPcDevNameMax], b[kPcDevNameMax];
    Clean(d->facts.name, a, sizeof a);
    Clean(f->name, b, sizeof b);
    return d->facts.vid == f->vid && d->facts.pid == f->pid && !strcmp(a, b);
}

/** Whether entry @p d's identity is by name (VID:PID:name, #n), not by serial: known before it is opened. */
static int NameBased(const PcDev* d)
{
    char base[kPcDevIdMax];
    PcDevFacts f = d->facts;
    size_t n;
    f.serial[0] = 0;
    IdBase(&f, base, sizeof base);
    n = strlen(base);
    return !strncmp(d->id, base, n) && (d->id[n] == 0 || d->id[n] == '#');
}

/** Whether identity @p id is open now. */
static int IdOpen(const PcDevModel* m, const char* id)
{
    int k = PcDevById(m, id);
    return k >= 0 && m->dev[k].open && !m->dev[k].closeAsked;
}

int PcDevArrive(PcDevModel* m, unsigned int handle, const PcDevFacts* facts, long long now)
{
    int i, matches = 0, ignored = 0, twinUsed = -1, any = -1, bySerial = 0;
    m->now = now > m->now ? now : m->now;
    if (m->classic)
        return 1;
    for (i = 0; i < kPcDevMax; i++) {               // asked again (the model changed): known by its handle
        const PcDev* d = &m->dev[i];
        if (d->id[0] && d->present && !d->open && d->handle == handle)
            return d->set.player != kPcDevIgnored && !(d->twinUsed && d->twin[0] && IdOpen(m, d->twin));
    }
    for (i = 0; i < kPcDevMax; i++) {
        const PcDev* d = &m->dev[i];
        if (!d->id[0] || d->present || !SameModel(d, facts))
            continue;               // a free entry, another device's, another model
        matches++;
        any = any < 0 ? i : any;
        ignored += d->set.player == kPcDevIgnored;
        bySerial |= !NameBased(d);  // its identity needs the serial: opened, then checked (PcDevOpened)
        if (d->twinUsed && d->twin[0] && IdOpen(m, d->twin))
            twinUsed = i;
    }
    if (matches && ignored == matches && !bySerial) {
        m->dev[any].present = 1;
        m->dev[any].handle = handle;
        HostLog("input", "controller \"%s\" (%04X:%04X) not opened: set to Ignored", facts->name, facts->vid,
                facts->pid);
        return 0;
    }
    if (twinUsed >= 0) {
        m->dev[twinUsed].present = 1;
        m->dev[twinUsed].handle = handle;
        HostLog("input", "controller \"%s\" not opened: the same controller as \"%s\", which is used",
                facts->name, m->dev[twinUsed].twin);
        return 0;
    }
    return 1;
}

/** Hands player @p p from entry @p from to @p to (a pair's kept one): no gap, no other pad claims it meanwhile. */
static void HandOver(PcDevModel* m, int from, int to)
{
    int p;
    for (p = 0; p < kPcDevPlayers; p++)
        if (m->active[p] == from) {
            m->active[p] = to >= 0 && PcDevPlayerOf(m, to) < 0 ? to : -1;  // (never one gamepad for both players)
            if (m->active[p] >= 0)
                HostLog("input", "player %d: \"%s\" (the same controller as \"%s\")", p + 1, m->dev[to].id,
                        m->dev[from].id);
        }
}

/** Whether entry @p d looks like the virtual one of a pair with @p o (Steam Input, an emulator's Xbox pad). */
static int LooksVirtual(const PcDev* d, const PcDev* o)
{
    if (d->facts.isVirtual != o->facts.isVirtual)
        return d->facts.isVirtual;
    if (d->facts.xinput && d->facts.device == kPlatDeviceXbox && !o->facts.xinput
        && (o->facts.realDevice == kPlatDeviceSwitch || o->facts.realDevice == kPlatDevicePS3
            || o->facts.realDevice == kPlatDevicePS4 || o->facts.realDevice == kPlatDevicePS5))
        return 1;
    return 0;
}

/**
 * Entries @p a and @p b are one controller (@p why for the log): the virtual one is kept, else the earlier; the
 * other is closed, the pair remembered, the player handed to the kept one, and a notice is due for a new pair.
 */
static void Twins(PcDevModel* m, int a, int b, const char* why)
{
    int keep, close;
    PcDev* k;
    PcDev* c;
    int known;
    if (LooksVirtual(&m->dev[a], &m->dev[b]))
        keep = a, close = b;
    else if (LooksVirtual(&m->dev[b], &m->dev[a]))
        keep = b, close = a;
    else
        keep = m->dev[a].order <= m->dev[b].order ? a : b, close = keep == a ? b : a;
    k = &m->dev[keep];
    c = &m->dev[close];
    known = !strcmp(c->twin, k->id) && !strcmp(k->twin, c->id);
    if (known && k->twinUsed && !c->twinUsed) {     // the player chose the other one before (Swap): keep that
        int t = keep;
        keep = close, close = t;
        k = &m->dev[keep];
        c = &m->dev[close];
    }
    snprintf(c->twin, kPcDevIdMax, "%s", k->id);
    snprintf(k->twin, kPcDevIdMax, "%s", c->id);
    c->twinUsed = 1;
    k->twinUsed = 0;
    c->closeAsked = c->open;
    c->fresh = k->fresh = 0;
    c->saved = k->saved = 1;
    if (!known)
        c->noticeDue = 1;
    c->corr[keep] = k->corr[close] = 0;
    HandOver(m, close, keep);
    m->dirty = 1;
    m->generation++;
    HostLog("input", "controllers \"%s\" and \"%s\" are one controller (%s): \"%s\" used, the other closed%s",
            m->dev[a].id, m->dev[b].id, why, k->id, known ? " (a known pair)" : "");
}

int PcDevOpened(PcDevModel* m, unsigned int handle, const PcDevFacts* facts, long long now)
{
    char base[kPcDevIdMax], id[kPcDevIdMax];
    int i, d, n;
    PcDev* x;
    m->now = now > m->now ? now : m->now;
    IdBase(facts, base, sizeof base);
    for (n = 1;; n++) {                             // identical ones open already: #2, #3 by connection order
        if (n == 1)
            snprintf(id, sizeof id, "%s", base);
        else
            snprintf(id, sizeof id, "%s#%d", base, n);
        d = PcDevById(m, id);
        if (d < 0 || !m->dev[d].present || m->dev[d].handle == handle || n == kPcDevMax)
            break;
    }
    if (d < 0) {
        d = NewEntry(m, id);
        if (d < 0)
            return -1;
        m->dev[d].fresh = 1;
    }
    x = &m->dev[d];
    x->facts = *facts;
    x->present = x->open = 1;
    x->handle = handle;
    x->order = ++m->orderNext;
    x->lastActivity = x->lastPress = -1;
    x->numPresses = 0;
    x->closeAsked = 0;
    for (i = 0; i < kPcDevMax; i++)
        x->corr[i] = m->dev[i].corr[d] = 0;
    m->generation++;
    HostLog("input", "controller \"%s\": %s%s%s, %s%s", id, facts->name, facts->backend[0] ? ", " : "",
            facts->backend, facts->wireless > 0 ? "wireless" : facts->wireless == 0 ? "wired" : "connection unknown",
            facts->isVirtual ? ", virtual" : "");
    if (Player(m, d) == kPcDevIgnored) {
        x->closeAsked = 1;
        HostLog("input", "controller \"%s\" closed again: set to Ignored (opened to read its serial)", id);
        return d;
    }
    if (!m->classic && x->twinUsed && x->twin[0] && IdOpen(m, x->twin)) {
        x->closeAsked = 1;
        HostLog("input", "controller \"%s\" closed again: the same controller as \"%s\", which is used", id, x->twin);
        return d;
    }
    for (i = 0; i < kPcDevMax; i++) {
        PcDev* o = &m->dev[i];
        if (i == d || !o->id[0] || !o->open || o->closeAsked)
            continue;
        if (facts->serial[0] && !strcmp(o->facts.serial, facts->serial)) {
            Twins(m, d, i, "one serial");
            break;
        }
        if (!m->classic && o->twinUsed && !strcmp(o->twin, id)) {  // a known pair: this is the kept one
            o->closeAsked = 1;
            HandOver(m, i, d);
            m->generation++;
            HostLog("input", "controller \"%s\" closed: the same controller as \"%s\", which is used", o->id, id);
        }
    }
    if (x->inherit >= 0 && !x->closeAsked && m->active[x->inherit] < 0) {
        m->active[x->inherit] = d;
        HostLog("input", "player %d: \"%s\" (swapped)", x->inherit + 1, id);
    }
    x->inherit = -1;
    return d;
}

/** Drops entry @p d's decisions, presses and counts (it closed or left). */
static void Forget(PcDevModel* m, int d)
{
    int i, p;
    for (p = 0; p < kPcDevPlayers; p++)
        if (m->active[p] == d)
            m->active[p] = -1;
    for (i = 0; i < m->numPending;)
        if (m->pending[i].dev == d)
            m->pending[i] = m->pending[--m->numPending];
        else
            i++;
    for (i = 0; i < kPcDevMax; i++) {
        m->dev[i].corr[d] = m->dev[d].corr[i] = 0;
        for (p = 0; p < m->dev[i].numPresses; p++)
            m->dev[i].presses[p].matched &= ~(1u << d);
    }
    m->dev[d].numPresses = 0;
    m->generation++;
}

void PcDevClosed(PcDevModel* m, int d)
{
    if (d < 0 || d >= kPcDevMax || !m->dev[d].open)
        return;
    Forget(m, d);
    m->dev[d].open = 0;
    m->dev[d].closeAsked = 0;
}

void PcDevGone(PcDevModel* m, unsigned int handle)
{
    int i;
    for (i = 0; i < kPcDevMax; i++) {
        PcDev* d = &m->dev[i];
        if (!d->id[0] || !d->present || d->handle != handle)
            continue;
        if (d->open)
            Forget(m, i);
        d->present = d->open = d->closeAsked = 0;
        HostLog("input", "controller \"%s\" disconnected", d->id);
        m->generation++;
    }
}

// ---- assignment (CONTROLS.md 6.3) ---------------------------------------------------------------------------------

/** Whether entry @p d may drive a player at all: open, not to be closed, not Not used or Ignored. */
static int Usable(const PcDevModel* m, int d)
{
    int pl = Player(m, d);
    return d >= 0 && m->dev[d].open && !m->dev[d].closeAsked && pl != kPcDevNotUsed && pl != kPcDevIgnored;
}

/** Whether a usable gamepad fixed to player @p p is open. */
static int FixedOpen(const PcDevModel* m, int p)
{
    int i;
    for (i = 0; i < kPcDevMax; i++)
        if (Usable(m, i) && Player(m, i) == kPcDevPlayer1 + p)
            return 1;
    return 0;
}

/** Whether entry @p d may become player @p p's active gamepad by the rules (its input aside). */
static int Eligible(const PcDevModel* m, int d, int p)
{
    int pl;
    if (!Usable(m, d))
        return 0;
    pl = Player(m, d);
    if (pl == kPcDevPlayer1 || pl == kPcDevPlayer2)
        return pl == kPcDevPlayer1 + p;
    if (FixedOpen(m, p) || m->active[1 - p] == d)
        return 0;                   // rule 5: a fixed gamepad drives it; the other player's gamepad stays there
    return p == 0 || m->multiPlay;  // rule 4: Player 2 in Multi Play only
}

/** Whether entry @p d pressed a button in [@p from, @p to]. */
static int PressedIn(const PcDev* d, long long from, long long to)
{
    int i;
    for (i = 0; i < kPcDevPressRing; i++)
        if (d->pressTimes[i] >= 0 && d->pressTimes[i] >= from && d->pressTimes[i] <= to)
            return 1;
    return 0;
}

/** Queues a decision for entry @p d and player @p p at @p at (one per entry and player). */
static void Queue(PcDevModel* m, int d, int p, long long at)
{
    int i;
    for (i = 0; i < m->numPending; i++)
        if (m->pending[i].dev == d && m->pending[i].player == p)
            return;
    if (m->numPending == kPcDevPending)
        return;
    m->pending[m->numPending].dev = d;
    m->pending[m->numPending].player = p;
    m->pending[m->numPending].at = at;
    m->numPending++;
}

/** The twin test of a press of entry @p d at @p now: a press of another device within the window matches it. */
static void TwinPress(PcDevModel* m, int d, long long now)
{
    PcDev* x = &m->dev[d];
    PcDevPress add;
    int e, k;
    add.at = now;
    add.matched = 0;
    for (e = 0; e < kPcDevMax; e++) {
        PcDev* o = &m->dev[e];
        if (e == d || !o->id[0] || !o->open || o->closeAsked)
            continue;
        for (k = 0; k < o->numPresses; k++) {
            PcDevPress* p = &o->presses[k];
            if (p->at < now - kPcDevWindowMs || (p->matched & (1u << d)))
                continue;
            p->matched |= 1u << d;
            add.matched |= 1u << e;
            x->corr[e] = o->corr[d] = x->corr[e] + 1;
            if (x->corr[e] >= kPcDevTwinPresses) {
                char why[48];
                snprintf(why, sizeof why, "%d presses in step", x->corr[e]);
                Twins(m, d, e, why);
                return;
            }
            break;
        }
    }
    if (x->numPresses == kPcDevPressRing) {         // full: the oldest goes (and counts as matched)
        memmove(&x->presses[0], &x->presses[1], sizeof x->presses[0] * (kPcDevPressRing - 1));
        x->numPresses--;
    }
    x->presses[x->numPresses++] = add;
}

void PcDevInput(PcDevModel* m, int d, long long now, int press, int claim, int activity)
{
    PcDev* x;
    int p;
    if (d < 0 || d >= kPcDevMax || !m->dev[d].open)
        return;
    x = &m->dev[d];
    m->now = now > m->now ? now : m->now;
    if (activity || press || claim)
        x->lastActivity = now;
    if (press) {
        x->lastPress = now;
        x->pressTimes[x->pressNext] = now;
        x->pressNext = (x->pressNext + 1) % kPcDevPressRing;
        if (!x->closeAsked)
            TwinPress(m, d, now);
    }
    if (!Usable(m, d))
        return;
    if (claim && m->active[0] < 0 && Eligible(m, d, 0)) {      // rule 2: Player 1 = the first input
        m->active[0] = d;
        m->generation++;
        HostLog("input", "player 1: \"%s\" (the first input)", x->id);
        return;
    }
    for (p = 0; p < kPcDevPlayers && press; p++) {
        int a = m->active[p];
        if (a == d || !Eligible(m, d, p))
            continue;
        if (a >= 0 && (p == 0 || Player(m, d) == kPcDevPlayer2)
            && (m->dev[a].lastActivity < 0 || now - m->dev[a].lastActivity >= m->takeoverMs))
            Queue(m, d, p, now);    // rule 3 (and 5): the takeover, if the active one stays idle through the window
        else if (a < 0 && p == 1)
            Queue(m, d, p, now);    // rule 4: Player 2, if Player 1's gamepad did not press within the window
    }
}

/** Decides a queued decision whose window has passed. */
static void Decide(PcDevModel* m, const PcDevPendingDecision* q)
{
    int a = m->active[q->player];
    PcDev* x = &m->dev[q->dev];
    if (!Eligible(m, q->dev, q->player) || a == q->dev)
        return;
    if (a >= 0) {
        const PcDev* o = &m->dev[a];
        if (o->lastActivity >= 0 && o->lastActivity > q->at - m->takeoverMs)
            return;                 // the active one moved within the window: a duplicate or a second person
        m->active[q->player] = q->dev;
        m->generation++;
        HostLog("input", "player %d: \"%s\" (\"%s\" was idle for %d ms)", q->player + 1, x->id, o->id,
                m->takeoverMs);
        return;
    }
    if (q->player == 1) {
        int p1 = m->active[0];
        if (p1 >= 0 && PressedIn(&m->dev[p1], q->at - kPcDevWindowMs, q->at + kPcDevWindowMs)) {
            HostLog("input", "player 2: \"%s\" pressed with player 1's \"%s\": not taken (the same controller?)",
                    x->id, m->dev[p1].id);
            return;
        }
        m->active[1] = q->dev;
        m->generation++;
        HostLog("input", "player 2: \"%s\" (a press alone, in Multi Play)", x->id);
    }
}

void PcDevStep(PcDevModel* m, long long now)
{
    int i, k, e, p;
    m->now = now > m->now ? now : m->now;
    for (i = 0; i < m->numPending;) {               // decisions whose window has passed
        if (now - m->pending[i].at <= kPcDevWindowMs) {
            i++;
            continue;
        }
        PcDevPendingDecision q = m->pending[i];
        m->pending[i] = m->pending[--m->numPending];
        Decide(m, &q);
    }
    for (i = 0; i < kPcDevMax; i++) {               // presses past the window: unmatched ones were alone
        PcDev* x = &m->dev[i];
        while (x->numPresses && now - x->presses[0].at > kPcDevWindowMs) {
            for (e = 0; e < kPcDevMax; e++)
                if (e != i && m->dev[e].open && !(x->presses[0].matched & (1u << e)))
                    x->corr[e] = m->dev[e].corr[i] = 0;
            for (k = 1; k < x->numPresses; k++)
                x->presses[k - 1] = x->presses[k];
            x->numPresses--;
        }
    }
    for (p = 0; p < kPcDevPlayers; p++) {           // rule 5: a fixed gamepad drives its player
        int a = m->active[p], best = -1;
        if (a >= 0 && (!Usable(m, a) || !Eligible(m, a, p))) {
            HostLog("input", "player %d: \"%s\" no longer drives it (its setting)", p + 1, m->dev[a].id);
            m->active[p] = a = -1;
            m->generation++;
        }
        if (a >= 0 && Player(m, a) == kPcDevPlayer1 + p)
            continue;
        for (i = 0; i < kPcDevMax; i++)
            if (Usable(m, i) && Player(m, i) == kPcDevPlayer1 + p
                && (best < 0 || m->dev[i].lastActivity > m->dev[best].lastActivity
                    || (m->dev[i].lastActivity == m->dev[best].lastActivity && m->dev[i].order < m->dev[best].order)))
                best = i;
        if (best >= 0) {
            m->active[p] = best;
            m->generation++;
            HostLog("input", "player %d: \"%s\" (set to player %d)", p + 1, m->dev[best].id, p + 1);
        }
    }
}

void PcDevSetMultiPlay(PcDevModel* m, int on)
{
    on = on != 0;
    if (on == m->multiPlay)
        return;
    m->multiPlay = on;
    HostLog("input", "Multi Play %s", on ? "entered: player 2 is the next controller to press a button alone"
                                         : "left: player 2 has no controller");
    if (!on && m->active[1] >= 0 && Player(m, m->active[1]) != kPcDevPlayer2) {
        m->active[1] = -1;
        m->generation++;
    }
}

int PcDevActive(const PcDevModel* m, int p)
{
    return p >= 0 && p < kPcDevPlayers ? m->active[p] : -1;
}

int PcDevPlayerOf(const PcDevModel* m, int d)
{
    int p;
    for (p = 0; p < kPcDevPlayers; p++)
        if (d >= 0 && m->active[p] == d)
            return p;
    return -1;
}

int PcDevPlayerPresent(const PcDevModel* m, int p)
{
    int i;
    if (p == 0)
        return 1;
    if (p != 1)
        return 0;
    if (m->active[1] >= 0 || m->keyboard == 1)
        return 1;
    for (i = 0; i < kPcDevMax; i++) {
        int pl;
        if (!Usable(m, i) || i == m->active[0])
            continue;
        pl = Player(m, i);
        if (pl == kPcDevPlayer2 || (pl == kPcDevAuto && !FixedOpen(m, 1)))
            return 1;
    }
    return 0;
}

int PcDevPromptDevice(const PcDevModel* m, int d)
{
    const PcDevFacts* f;
    if (d < 0 || d >= kPcDevMax)
        return kPlatDeviceNone;
    f = &m->dev[d].facts;
    switch (PcDevSettingsOf(m, d)->prompts) {
    case kPcDevPromptsXbox:
        return kPlatDeviceXbox;
    case kPcDevPromptsPlayStation:
        return f->device == kPlatDevicePS4 ? kPlatDevicePS4 : kPlatDevicePS5;
    case kPcDevPromptsSwitch:
        return kPlatDeviceSwitch;
    case kPcDevPromptsPS2:
        return kPlatDevicePS3;      // the game's own pictures
    default:
        return f->device;
    }
}

// ---- settings ------------------------------------------------------------------------------------------------------

int PcDevGet(const PcDevModel* m, int d, const char* key, char* out, int size)
{
    if (d < 0 || d >= kPcDevMax || !m->dev[d].id[0])
        return 0;
    if (!strcmp(key, "name"))
        return snprintf(out, size, "%s", m->dev[d].facts.name), 1;
    if (!strcmp(key, "twin"))
        return snprintf(out, size, "%s", m->dev[d].twin), 1;
    if (!strcmp(key, "used"))
        return snprintf(out, size, "%s", m->dev[d].twinUsed ? "twin" : "this"), 1;
    return GetValue(PcDevSettingsOf(m, d), key, out, size);
}

int PcDevSet(PcDevModel* m, int d, const char* key, const char* value)
{
    PcDevSettings s;
    int wasIgnored;
    if (d < 0 || d >= kPcDevMax || !m->dev[d].id[0] || !value)
        return 0;
    s = m->dev[d].set;
    if (!SetValue(&s, key, value))
        return 0;
    if (!memcmp(&s, &m->dev[d].set, sizeof s))
        return 1;
    wasIgnored = m->dev[d].set.player == kPcDevIgnored;
    m->dev[d].set = s;
    m->dev[d].fresh = 0;
    m->dev[d].saved = 1;
    m->dirty = 1;
    m->generation++;
    if (!m->classic && s.player == kPcDevIgnored && m->dev[d].open)
        m->dev[d].closeAsked = 1;
    HostLog("input", "controller \"%s\": %s = %s%s", m->dev[d].id, key, value,
            wasIgnored && s.player != kPcDevIgnored ? " (opened again)" : "");
    return 1;
}

int PcDevSwap(PcDevModel* m, int d)
{
    int t, p, keep, close;
    if (d < 0 || d >= kPcDevMax || !m->dev[d].twin[0] || (t = PcDevById(m, m->dev[d].twin)) < 0)
        return 0;
    keep = m->dev[d].twinUsed ? d : t;              // the one used from now on
    close = keep == d ? t : d;
    m->dev[keep].twinUsed = 0;
    m->dev[close].twinUsed = 1;
    m->dev[keep].noticeDue = m->dev[close].noticeDue = 0;
    p = PcDevPlayerOf(m, close);
    if (m->dev[close].open) {
        m->dev[close].closeAsked = 1;
        Forget(m, close);
    }
    if (m->dev[keep].open) {
        m->dev[keep].closeAsked = 0;
        if (p >= 0 && m->active[p] < 0)
            m->active[p] = keep;
    } else {
        m->dev[keep].inherit = p;   // plat/input opens it (it is present): it takes the player then
    }
    m->dev[keep].saved = m->dev[close].saved = 1;
    m->dirty = 1;
    m->generation++;
    HostLog("input", "controllers: \"%s\" used, \"%s\" closed (swapped)", m->dev[keep].id, m->dev[close].id);
    return 1;
}

int PcDevForget(PcDevModel* m, int d)
{
    int t;
    if (d < 0 || d >= kPcDevMax || !m->dev[d].id[0])
        return 0;
    t = m->dev[d].twin[0] ? PcDevById(m, m->dev[d].twin) : -1;
    if (t >= 0 && !strcmp(m->dev[t].twin, m->dev[d].id)) {
        m->dev[t].twin[0] = 0;
        m->dev[t].twinUsed = 0;
    }
    PcDevDefaults(&m->dev[d].set);
    m->dev[d].twin[0] = 0;
    m->dev[d].twinUsed = m->dev[d].noticeDue = 0;
    m->dev[d].saved = 0;
    m->dev[d].fresh = 1;
    m->dev[d].closeAsked = 0;
    m->dirty = 1;
    m->generation++;
    HostLog("input", "controller \"%s\" forgotten (the defaults)", m->dev[d].id);
    return 1;
}

int PcDevAdopt(PcDevModel* m, int p, int layout, int vibration)
{
    int d = PcDevActive(m, p);
    PcDev* x;
    if (d < 0 || m->classic || !m->dev[d].fresh)
        return 0;
    x = &m->dev[d];
    x->fresh = 0;
    if ((layout ? 1 : 0) == x->set.layout && (vibration ? 100 : 0) == x->set.vibration)
        return 0;                   // the defaults already: nothing to keep (it stays out of the file)
    x->set.layout = layout ? 1 : 0;
    x->set.vibration = vibration ? 100 : 0;
    x->saved = 1;
    m->dirty = 1;
    HostLog("input", "controller \"%s\" takes player %d's layout (%s) and vibration (%s) from the save", x->id, p + 1,
            layout ? "Pro" : "Default", vibration ? "on" : "off");
    return 1;
}

int PcDevNoticeDue(const PcDevModel* m)
{
    int i;
    for (i = 0; i < kPcDevMax; i++)
        if (m->dev[i].id[0] && m->dev[i].noticeDue && m->dev[i].twinUsed && PcDevById(m, m->dev[i].twin) >= 0)
            return i;
    return -1;
}

// ---- controllers.ini -----------------------------------------------------------------------------------------------

/** @p s without leading and trailing blanks, in place. */
static char* Trim(char* s)
{
    size_t n;
    while (*s == ' ' || *s == '\t')
        s++;
    n = strlen(s);
    while (n && (s[n - 1] == ' ' || s[n - 1] == '\t' || s[n - 1] == '\r'))
        s[--n] = 0;
    return s;
}

/** VID and PID from an identity's start ("057E:2009:..."). */
static void IdIds(const char* id, PcDevFacts* f)
{
    unsigned int v = 0, p = 0;
    if (sscanf(id, "%4x:%4x:", &v, &p) == 2) {
        f->vid = (unsigned short)v;
        f->pid = (unsigned short)p;
    }
}

void PcDevParse(PcDevModel* m, const char* text)
{
    char line[256];
    int cur = -2;                   // -2 none, -1 the keyboard's section, else an entry
    int lineNo = 0;
    while (text && *text) {
        const char* nl = strchr(text, '\n');
        size_t n = nl ? (size_t)(nl - text) : strlen(text);
        char* l;
        char* eq;
        if (n >= sizeof line)
            n = sizeof line - 1;
        memcpy(line, text, n);
        line[n] = 0;
        text = nl ? nl + 1 : text + strlen(text);
        lineNo++;
        l = Trim(line);
        if (!*l || *l == ';' || *l == '#')
            continue;
        if (*l == '[') {
            char* close = strrchr(l, ']');
            if (close)
                *close = 0;
            l = Trim(l + 1);
            cur = -2;
            if (!strcmp(l, "keyboard"))
                cur = -1;
            else if (!strncmp(l, "controller ", 11)) {
                const char* id = Trim(l + 11);
                cur = *id ? PcDevById(m, id) : -2;
                if (cur < 0 && *id) {
                    cur = NewEntry(m, id);
                    if (cur >= 0)
                        IdIds(id, &m->dev[cur].facts);
                }
                if (cur >= 0)
                    m->dev[cur].saved = 1;
                else
                    cur = -2;
            }
            continue;
        }
        eq = strchr(l, '=');
        if (!eq || cur == -2)
            continue;
        *eq = 0;
        {
            char* key = Trim(l);
            char* value = Trim(eq + 1);
            if (cur == -1) {
                if (!strcmp(key, "player"))
                    m->keyboard = !strcmp(value, "2") ? 1 : !strcmp(value, "unused") ? -1 : 0;
                else if (!strcmp(key, "layout"))        // round C6
                    m->keyboardLayout = !strcmp(value, "pro") ? 1 : !strcmp(value, "default") ? 0 : -1;
                continue;
            }
            if (!strcmp(key, "name"))
                snprintf(m->dev[cur].facts.name, kPcDevNameMax, "%s", value);
            else if (!strcmp(key, "twin"))
                snprintf(m->dev[cur].twin, kPcDevIdMax, "%s", value);
            else if (!strcmp(key, "used"))
                m->dev[cur].twinUsed = !strcmp(value, "twin");
            else if (!SetValue(&m->dev[cur].set, key, value))
                HostLog("input", "controllers.ini line %d: %s = %s: unknown or out of range (the default kept)",
                        lineNo, key, value);
        }
    }
}

int PcDevFormat(const PcDevModel* m, char* out, int size)
{
    int i, k, n;
    n = snprintf(out, size,
                 "; SSX3+ controllers (docs/port/CONTROLS.md 6.7): the keyboard's player and one section per "
                 "controller the game\n; keeps settings for, written by the game. Values: player auto, 1, 2, unused, "
                 "ignored (never opened);\n; layout default, pro; vibration 100, 75, 50, 25, 0; prompts auto, xbox, "
                 "playstation, switch, ps2;\n; stick_response ps2, radial; ls_deadzone, rs_deadzone 0..50 and "
                 "stick_outer 0..30 (percent of the travel);\n; l2_press, r2_press 3..153 and trigger_release 0..51 "
                 "(255ths of the travel: 30 = 12 %%); trigger_mode\n; threshold, rapid; twin: the same controller "
                 "seen twice (another identity); used: this or twin.\n\n[keyboard]\nplayer = %s\n",
                 m->keyboard == 1 ? "2" : m->keyboard < 0 ? "unused" : "1");
    if (m->keyboardLayout >= 0 && n < size)    // round C6: the keyboard's layout, once set
        n += snprintf(out + n, size - n, "layout = %s\n", m->keyboardLayout ? "pro" : "default");
    for (i = 0; i < kPcDevMax && n < size; i++) {
        const PcDev* d = &m->dev[i];
        char name[kPcDevNameMax];
        if (!d->id[0] || d->fresh || (!d->saved && !d->twin[0]))
            continue;
        Clean(d->facts.name, name, sizeof name);
        n += snprintf(out + n, size - n, "\n[controller %s]\nname = %s\n", d->id, name);
        for (k = 0; k < kNumKeys && n < size; k++) {
            char v[24];
            GetValue(&d->set, kKeys[k], v, sizeof v);
            n += snprintf(out + n, size - n, "%s = %s\n", kKeys[k], v);
        }
        if (n < size)
            n += snprintf(out + n, size - n, "twin = %s\nused = %s\n", d->twin, d->twinUsed ? "twin" : "this");
    }
    return n < size ? n : size - 1;
}

int PcDevIgnoreHint(const PcDevModel* m, char* out, int size)
{
    int i, k, n = 0, count = 0;
    out[0] = 0;
    if (m->classic)
        return 0;
    for (i = 0; i < kPcDevMax; i++) {
        const PcDev* d = &m->dev[i];
        int all = 1, dup = 0;
        if (!d->id[0] || d->set.player != kPcDevIgnored || (!d->facts.vid && !d->facts.pid))
            continue;
        for (k = 0; k < kPcDevMax; k++) {
            const PcDev* o = &m->dev[k];
            if (!o->id[0] || o->facts.vid != d->facts.vid || o->facts.pid != d->facts.pid)
                continue;
            all &= o->set.player == kPcDevIgnored && NameBased(o) && !strchr(o->id + 10, '#');
            dup |= k < i;           // listed with an earlier entry
        }
        if (!all || dup || n >= size - 16)
            continue;
        n += snprintf(out + n, size - n, "%s0x%04X/0x%04X", count ? "," : "", d->facts.vid, d->facts.pid);
        count++;
    }
    return count;
}

// ---- sticks and triggers (CONTROLS.md section 7) -------------------------------------------------------------------

float PcDevPs2Half(int raw, int positive)
{
    int v = positive ? ((raw - 176) * 0xFF) / 79 : ((79 - raw) * 0xFF) / 79;
    if (v < 0)
        v = 0;
    return v * 0.003921568859368563f;      // cPS2PadDevice::sampleButtons' Analog (src/input/inputparse.cpp)
}

int PcDevPs2Raw(int v)
{
    return (v + 32768) >> 8;
}

void PcDevStickPs2(int x, int y, float* ox, float* oy)
{
    int rx = PcDevPs2Raw(x), ry = PcDevPs2Raw(y);
    *ox = PcDevPs2Half(rx, 1) - PcDevPs2Half(rx, 0);
    *oy = PcDevPs2Half(ry, 1) - PcDevPs2Half(ry, 0);
}

void PcDevStickRadial(int x, int y, float deadzone, float outer, float* ox, float* oy)
{
    float fx = x / 32767.0f;
    float fy = y / 32767.0f;
    float m = sqrtf(fx * fx + fy * fy);
    float span = 1.0f - deadzone - outer, s, k;
    if (m <= deadzone) {
        *ox = *oy = 0.0f;
        return;
    }
    s = m > 1.0f ? 1.0f : (m - deadzone) / span;
    if (s > 1.0f)
        s = 1.0f;
    k = s / m;
    *ox = fx * k < -1.0f ? -1.0f : fx * k > 1.0f ? 1.0f : fx * k;
    *oy = fy * k < -1.0f ? -1.0f : fy * k > 1.0f ? 1.0f : fy * k;
}

float PcDevTriggerRead(PcDevTrigger* t, int v, int press, int release, int mode)
{
    float f = v / 32767.0f, dz = press / 255.0f, out;
    const float kRapid = 0.08f, kHeldFloor = 1.0f / 255.0f;
    if (f <= 0.0f) {                                // at rest: released, whatever the mode
        t->held = 0;
        t->low = t->high = 0.0f;
        return 0.0f;
    }
    if (mode == kPcDevRapid) {
        if (!t->held) {
            t->low = f < t->low ? f : t->low;
            if (f >= t->low + kRapid && f > dz * 0.5f) {    // a press: 8 % down from the lowest point
                t->held = 1;
                t->high = f;
            }
        } else {
            t->high = f > t->high ? f : t->high;
            if (f <= t->high - kRapid) {                    // a release: 8 % up from the highest point
                t->held = 0;
                t->low = f;
            }
        }
        if (!t->held)
            return 0.0f;
        out = f > dz ? (f - dz) / (1.0f - dz) : 0.0f;
        return out > kHeldFloor ? (out > 1.0f ? 1.0f : out) : kHeldFloor;
    }
    if (f <= dz) {
        if (!t->held || release <= 0 || f <= (press - release) / 255.0f) {
            t->held = 0;
            return 0.0f;
        }
        return kHeldFloor;                          // under the press point, within the release: still held
    }
    t->held = 1;
    out = (f - dz) / (1.0f - dz);
    return out < 0.0f ? 0.0f : out > 1.0f ? 1.0f : out;
}
