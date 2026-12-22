// pc/net/inputlog.cpp: the race's input log (round L4, fork issue #20; pc/net/inputlog.h, docs/online/LEADERBOARDS.md
// section 12). Host build only; independent of the game (net_selftest links it with the session's files alone, so
// C++98 as they are).
#include "inputlog.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <windows.h>        // MultiByteToWideChar (a UTF-8 path)
#endif

namespace {

const uint64_t kFnvBasis = 14695981039346656037ull;

/** A growing byte buffer (the header's text). */
struct Text {
    char buf[4096];
    int n;
};

void Add(Text* t, const char* fmt, ...) __attribute__((format(printf, 2, 3)));

void Add(Text* t, const char* fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    if (t->n < (int)sizeof t->buf) {
        int k = vsnprintf(t->buf + t->n, sizeof t->buf - (size_t)t->n, fmt, ap);
        t->n = k < 0 ? (int)sizeof t->buf : t->n + k;
    }
    va_end(ap);
}

/** Byte @p k of slot @p s's column in frame @p f (0: the flags, 1 .. 24: the pad). */
inline unsigned char& Cell(PcNetFrameRec* f, int s, int k)
{
    return k == 0 ? f->flags[s] : f->pad[s].q[k - 1];
}

/** The stream's byte @p x: column x / ticks (a slot's flags, then its pad's values), tick x % ticks. */
unsigned char At(const PcNetFrameRec* frames, int ticks, long x)
{
    const long col = x / ticks;
    PcNetFrameRec* f = const_cast<PcNetFrameRec*>(&frames[x % ticks]);
    return Cell(f, (int)(col / kPcInputLogColumns), (int)(col % kPcInputLogColumns));
}

/** A LEB128 token into @p out at @p n (null: counted only). */
long PutToken(unsigned char* out, long n, unsigned long v)
{
    do {
        unsigned char b = (unsigned char)(v & 0x7F);
        v >>= 7;
        if (out) {
            out[n] = (unsigned char)(b | (v ? 0x80 : 0));
        }
        n++;
    } while (v);
    return n;
}

/** The stream's bytes @p from .. @p to - 1 as one literal token into @p out at @p n (null: counted). @return n */
long Literals(const PcNetFrameRec* frames, int ticks, long from, long to, unsigned char* out, long n)
{
    if (to <= from) {
        return n;
    }
    n = PutToken(out, n, (unsigned long)(to - from) << 1);
    for (long x = from; x < to; x++, n++) {
        if (out) {
            out[n] = At(frames, ticks, x);
        }
    }
    return n;
}

/**
 * Round RW: puts the written file @p tmp in @p path's place, an older log there or not. Windows' rename() refuses an
 * existing target (the race server writes its log at each heat's end and again at the session's end).
 */
int MoveOver(const char* tmp, const char* path)
{
#ifdef _WIN32
    return MoveFileExA(tmp, path, MOVEFILE_REPLACE_EXISTING) != 0;
#else
    return rename(tmp, path) == 0;
#endif
}

/** Writes @p n bytes of @p p, or fails. */
int Put(FILE* f, const void* p, size_t n)
{
    return n == 0 || fwrite(p, 1, n, f) == n;
}

}  // namespace

extern "C" uint64_t PcInputLogFnv64(const void* data, long n, uint64_t h)
{
    const unsigned char* p = (const unsigned char*)data;
    for (long i = 0; i < n; i++) {
        h = (h ^ p[i]) * 1099511628211ull;
    }
    return h;
}

extern "C" long PcInputLogEncode(const PcNetFrameRec* frames, int ticks, int slots, unsigned char* out)
{
    // the columns as one stream: a run of 3 or more equal bytes is a run token, anything else literal tokens
    const long total = (long)ticks * slots * kPcInputLogColumns;
    long n = 0, i = 0, lit = 0;     // lit: where the pending literals begin
    while (i < total) {
        const unsigned char b = At(frames, ticks, i);
        long r = 1;
        while (i + r < total && At(frames, ticks, i + r) == b) {
            r++;
        }
        if (r >= 3) {
            n = Literals(frames, ticks, lit, i, out, n);
            n = PutToken(out, n, ((unsigned long)r << 1) | 1);
            if (out) {
                out[n] = b;
            }
            n++;
            lit = i + r;
        }
        i += r;
    }
    return Literals(frames, ticks, lit, total, out, n);
}

extern "C" int PcInputLogDecode(const unsigned char* in, long n, int ticks, int slots, PcNetFrameRec* frames)
{
    const long total = (long)ticks * slots * kPcInputLogColumns;
    long p = 0, x = 0;
    memset(frames, 0, (size_t)ticks * sizeof *frames);
    for (int t = 0; t < ticks; t++) {
        frames[t].tick = t;
    }
    while (p < n) {
        unsigned long v = 0;
        int shift = 0;
        unsigned char b;
        do {
            if (p >= n || shift > 56) {
                return 0;
            }
            b = in[p++];
            v |= (unsigned long)(b & 0x7F) << shift;
            shift += 7;
        } while (b & 0x80);
        const long len = (long)(v >> 1);
        if (len <= 0 || x + len > total || (v & 1 ? p + 1 : p + len) > n) {
            return 0;
        }
        for (long k = 0; k < len; k++, x++) {
            const long col = x / ticks, t = x % ticks;
            Cell(&frames[t], (int)(col / kPcInputLogColumns), (int)(col % kPcInputLogColumns)) = v & 1 ? in[p]
                                                                                                    : in[p + k];
        }
        p += v & 1 ? 1 : len;
    }
    return x == total;
}

extern "C" long PcInputLogEncodeBytes(const unsigned char* in, long n, unsigned char* out)
{
    long o = 0, i = 0, lit = 0;     // as PcInputLogEncode, over plain bytes
    while (i <= n) {
        long r = 0;
        if (i < n) {
            r = 1;
            while (i + r < n && in[i + r] == in[i]) {
                r++;
            }
        }
        if (r >= 3 || i == n) {
            if (i > lit) {
                o = PutToken(out, o, (unsigned long)(i - lit) << 1);
                for (long x = lit; x < i; x++, o++) {
                    if (out) {
                        out[o] = in[x];
                    }
                }
            }
            if (i == n) {
                break;
            }
            o = PutToken(out, o, ((unsigned long)r << 1) | 1);
            if (out) {
                out[o] = in[i];
            }
            o++;
            lit = i + r;
        }
        i += r;
    }
    return o;
}

extern "C" int PcInputLogDecodeBytes(const unsigned char* in, long n, unsigned char* out, long want)
{
    long p = 0, x = 0;
    while (p < n) {
        unsigned long v = 0;
        int shift = 0;
        unsigned char b;
        do {
            if (p >= n || shift > 56) {
                return 0;
            }
            b = in[p++];
            v |= (unsigned long)(b & 0x7F) << shift;
            shift += 7;
        } while (b & 0x80);
        const long len = (long)(v >> 1);
        if (len <= 0 || x + len > want || (v & 1 ? p + 1 : p + len) > n) {
            return 0;
        }
        if (v & 1) {
            memset(out + x, in[p], (size_t)len);
            p++;
        } else {
            memcpy(out + x, in + p, (size_t)len);
            p += len;
        }
        x += len;
    }
    return x == want;
}

extern "C" int PcInputLogBlankNames(const char* desc, char* out, int size)
{
    int n = 0;
    for (const char* line = desc; *line;) {
        const char* eol = strchr(line, '\n');
        const int len = eol ? (int)(eol - line) + 1 : (int)strlen(line);
        if (!strncmp(line, "name ", 5)) {
            line += len;            // a "name <slot> <text>" line (round N3J's form): left out
            continue;
        }
        if (n + len >= size) {
            return 0;
        }
        memcpy(out + n, line, (size_t)len);
        if (!strncmp(line, "slot ", 5)) {
            const char* nm = strstr(out + n, " name ");
            for (char* c = nm && nm < out + n + len ? (char*)nm + 6 : NULL; c && c < out + n + len; c++) {
                if ((*c >= '0' && *c <= '9') || (*c >= 'a' && *c <= 'f') || (*c >= 'A' && *c <= 'F')) {
                    *c = '0';       // the slot line's name field (24 hex digits) to zeros
                } else {
                    break;
                }
            }
        }
        n += len;
        line += len;
    }
    out[n] = 0;
    return 1;
}

extern "C" int PcInputLogWrite(const char* path, const PcInputLog* log, long* bytes, char* err, int errSize)
{
    char tmp[600];
    Text h;
    const long encN = PcInputLogEncode(log->frames, log->ticks, log->slots, NULL);
    const int v1 = log->version == 1 && !log->motion;   // round RP1: a version 1 file (the self test's old log)
    const int motionN = log->motion ? log->numHashes : 0;    // round RP1: version 2's motion hashes
    const int careers = v1 ? 0 : log->numCareers;          // round K3: version 3's careers
    long carN[kNetMaxSlots], carAll = 0;
    for (int i = 0; i < careers; i++) {
        carN[i] = PcInputLogEncodeBytes(log->career[i], log->careerLen[i], NULL);
        carAll += carN[i];
    }
    unsigned char* car = (unsigned char*)malloc((size_t)carAll + 1);
    unsigned char* enc = (unsigned char*)malloc((size_t)encN + 1);
    unsigned char* hb = (unsigned char*)calloc((size_t)(log->numHashes + motionN) + 1, 8);
    FILE* f;
    int ok;
    if (!enc || !hb || !car) {
        free(enc);
        free(hb);
        free(car);
        snprintf(err, (size_t)errSize, "out of memory");
        return 0;
    }
    for (long i = 0, at = 0; i < careers; i++) {
        at += PcInputLogEncodeBytes(log->career[i], log->careerLen[i], car + at);
    }
    PcInputLogEncode(log->frames, log->ticks, log->slots, enc);
    for (int k = 0; k < log->numHashes + motionN; k++) {
        const uint64_t v = k < log->numHashes ? log->hashes[k] : log->motion[k - log->numHashes];
        for (int b = 0; b < 8; b++) {
            hb[8 * k + b] = (unsigned char)(v >> (8 * b));
        }
    }
    const long hbN = 8L * (log->numHashes + motionN);
    uint64_t sum = PcInputLogFnv64(log->desc, log->descLen, kFnvBasis);
    sum = PcInputLogFnv64(enc, encN, sum);
    sum = PcInputLogFnv64(hb, hbN, sum);
    sum = PcInputLogFnv64(car, carAll, sum);
    h.n = 0;
    Add(&h, "ssx3inputlog %d\nbuild %s\nbuild_id %08x\ndata %08x\ntables %08x\nepoch %s\nslots %d\nticks %d\nheats %d",
        v1 ? 1 : careers ? 3 : 2, log->build[0] ? log->build : "-", log->buildId, log->dataHash, log->tablesHash,
        log->epoch[0] ? log->epoch : "-", log->slots, log->ticks, log->heats);
    for (int i = 0; i < log->heats && i < kPcInputLogHeats; i++) {
        Add(&h, " %d", log->heatFirst[i]);
    }
    Add(&h, "\nend %d %d\n", log->endClosed, log->endTick);
    for (int i = 0; i < log->numFinish; i++) {
        const PcInputLogFinish* x = &log->finish[i];
        Add(&h, "finish %d %d %d %d\n", x->heat, x->slot, x->tick, x->bot);
    }
    Add(&h, "hash_every %d\nhashes %d\n", log->hashEvery, log->numHashes);
    if (!v1) {
        Add(&h, "hash_version %d %d\nmotion %d\n", log->hashVersion, log->motionVersion, motionN);
    }
    for (int i = 0; i < careers; i++) {
        Add(&h, "career %d %d %ld\n", log->careerSlot[i], log->careerLen[i], carN[i]);
    }
    if (log->test[0]) {
        Add(&h, "test %s\n", log->test);       // round K14b
    }
    Add(&h, "desc %d\nframes %ld\nsum %016llx\n.\n", log->descLen, encN, (unsigned long long)sum);
    snprintf(tmp, sizeof tmp, "%s.tmp", path);
    f = h.n < (int)sizeof h.buf ? fopen(tmp, "wb") : NULL;
    ok = f && Put(f, h.buf, (size_t)h.n) && Put(f, log->desc, (size_t)log->descLen) && Put(f, enc, (size_t)encN)
         && Put(f, hb, (size_t)hbN) && Put(f, car, (size_t)carAll);
    ok = f && fclose(f) == 0 && ok;
    free(enc);
    free(hb);
    free(car);
    if (!ok || !MoveOver(tmp, path)) {
        remove(tmp);
        snprintf(err, (size_t)errSize, "cannot write %s", path);
        return 0;
    }
    if (bytes) {
        *bytes = h.n + log->descLen + encN + hbN + carAll;
    }
    return 1;
}

extern "C" void PcInputLogFree(PcInputLog* log)
{
    free(log->hashes);
    free(log->motion);
    free(log->desc);
    free(log->frames);
    for (int i = 0; i < log->numCareers && i < kNetMaxSlots; i++) {
        free(log->career[i]);
    }
    memset(log, 0, sizeof *log);
}

/** Round RP1: opens UTF-8 path @p path for reading (Windows: _wfopen; a replay's file can sit in a user's folder). */
static FILE* OpenRead(const char* path)
{
#ifdef _WIN32
    wchar_t w[1024];
    if (MultiByteToWideChar(CP_UTF8, 0, path, -1, w, 1024) > 0) {
        return _wfopen(w, L"rb");
    }
#endif
    return fopen(path, "rb");
}

extern "C" int PcInputLogRead(const char* path, PcInputLog* log, char* err, int errSize)
{
    FILE* f = OpenRead(path);
    char line[256];
    long encN = -1;
    int version = -1, hashes = -1, descN = -1, motionN = 0, ok = 1;
    long carN[kNetMaxSlots], carAll = 0;   // round K3: version 3's careers, coded
    unsigned long long sum = 0;
    unsigned char* enc = NULL;
    unsigned char* hb = NULL;
    memset(log, 0, sizeof *log);
    log->endClosed = log->endTick = -1;
    log->slots = log->ticks = -1;
    if (!f) {
        snprintf(err, (size_t)errSize, "cannot read %s", path);
        return 0;
    }
    while (ok && fgets(line, sizeof line, f)) {
        char key[32];
        int m = 0;
        line[strcspn(line, "\r\n")] = 0;
        if (!strcmp(line, ".")) {
            break;
        }
        if (sscanf(line, "%31s %n", key, &m) != 1) {
            ok = 0;
        } else if (!strcmp(key, "ssx3inputlog")) {
            ok = sscanf(line + m, "%d", &version) == 1;
        } else if (!strcmp(key, "build")) {
            snprintf(log->build, sizeof log->build, "%s", line + m);
        } else if (!strcmp(key, "build_id")) {
            ok = sscanf(line + m, "%x", &log->buildId) == 1;
        } else if (!strcmp(key, "data")) {
            ok = sscanf(line + m, "%x", &log->dataHash) == 1;
        } else if (!strcmp(key, "tables")) {
            ok = sscanf(line + m, "%x", &log->tablesHash) == 1;
        } else if (!strcmp(key, "epoch")) {
            snprintf(log->epoch, sizeof log->epoch, "%s", line + m);
        } else if (!strcmp(key, "slots")) {
            ok = sscanf(line + m, "%d", &log->slots) == 1 && log->slots >= 0 && log->slots <= kNetMaxSlots;
        } else if (!strcmp(key, "ticks")) {
            ok = sscanf(line + m, "%d", &log->ticks) == 1 && log->ticks >= 0 && log->ticks <= 4000000;
        } else if (!strcmp(key, "heats")) {
            const char* p = line + m;
            int k;
            ok = sscanf(p, "%d%n", &log->heats, &k) == 1 && log->heats >= 0 && log->heats <= kPcInputLogHeats;
            for (int i = 0; ok && i < log->heats; i++) {
                p += k;
                ok = sscanf(p, "%d%n", &log->heatFirst[i], &k) == 1;
            }
        } else if (!strcmp(key, "end")) {
            ok = sscanf(line + m, "%d %d", &log->endClosed, &log->endTick) == 2;
        } else if (!strcmp(key, "finish")) {
            PcInputLogFinish* x = &log->finish[log->numFinish];
            ok = log->numFinish < kPcInputLogFinish
                 && sscanf(line + m, "%d %d %d %d", &x->heat, &x->slot, &x->tick, &x->bot) == 4;
            log->numFinish += ok;
        } else if (!strcmp(key, "hash_every")) {
            ok = sscanf(line + m, "%d", &log->hashEvery) == 1 && log->hashEvery > 0;
        } else if (!strcmp(key, "hashes")) {
            ok = sscanf(line + m, "%d", &hashes) == 1 && hashes >= 0 && hashes <= 4000000;
        } else if (!strcmp(key, "hash_version")) {
            ok = sscanf(line + m, "%d %d", &log->hashVersion, &log->motionVersion) == 2;    // round RP1 (version 2)
        } else if (!strcmp(key, "motion")) {
            ok = sscanf(line + m, "%d", &motionN) == 1 && motionN >= 0 && motionN <= 4000000;
        } else if (!strcmp(key, "career")) {     // round K3 (version 3)
            const int i = log->numCareers;
            ok = i < kNetMaxSlots
                 && sscanf(line + m, "%d %d %ld", &log->careerSlot[i], &log->careerLen[i], &carN[i]) == 3
                 && log->careerSlot[i] >= 0 && log->careerSlot[i] < kNetMaxSlots && log->careerLen[i] > 0
                 && log->careerLen[i] <= kPcInputLogCareerMax && carN[i] > 0 && carN[i] <= 2L * kPcInputLogCareerMax;
            if (ok) {
                carAll += carN[i];
                log->numCareers++;
            }
        } else if (!strcmp(key, "test")) {       // round K14b
            snprintf(log->test, sizeof log->test, "%s", line + m);
        } else if (!strcmp(key, "desc")) {
            ok = sscanf(line + m, "%d", &descN) == 1 && descN >= 0 && descN < kNetMaxDesc;
        } else if (!strcmp(key, "frames")) {
            ok = sscanf(line + m, "%ld", &encN) == 1 && encN >= 0 && encN < (1L << 30);
        } else if (!strcmp(key, "sum")) {
            ok = sscanf(line + m, "%llx", &sum) == 1;
        }                           // (an unknown key: a later version's addition, ignored)
    }
    if (ok && (version < kPcInputLogOldest || version > kPcInputLogVersion)) {
        snprintf(err, (size_t)errSize, "not an input log of version %d to %d (%d)", kPcInputLogOldest,
                 kPcInputLogVersion, version);
        fclose(f);
        return 0;
    }
    if (ok && version < 2 && (motionN || log->hashVersion || log->motionVersion)) {
        ok = 0;                     // (version 1 has neither: a changed header)
    }
    if (ok && version < 3 && log->numCareers) {
        ok = 0;                     // (careers are version 3's)
    }
    if (ok && motionN && motionN != hashes) {
        ok = 0;                     // round RP1: a motion hash for each state hash, or none
    }
    log->version = version;
    if (!ok || log->slots < 0 || log->ticks < 0 || hashes < 0 || descN < 0 || encN < 0) {
        snprintf(err, (size_t)errSize, "the header is not an input log's (line \"%.60s\")", line);
        fclose(f);
        log->numCareers = 0;
        return 0;
    }
    unsigned char* car = (unsigned char*)malloc((size_t)carAll + 1);
    for (int i = 0; i < log->numCareers; i++) {
        log->career[i] = (unsigned char*)malloc((size_t)log->careerLen[i]);
        ok = ok && log->career[i];
    }
    log->numHashes = hashes;
    log->descLen = descN;
    log->desc = (char*)calloc((size_t)descN + 1, 1);
    enc = (unsigned char*)malloc((size_t)encN + 1);
    hb = (unsigned char*)malloc(8 * (size_t)(hashes + motionN) + 1);
    log->hashes = (uint64_t*)calloc((size_t)hashes + 1, sizeof *log->hashes);
    log->motion = motionN ? (uint64_t*)calloc((size_t)motionN + 1, sizeof *log->motion) : NULL;
    log->frames = (PcNetFrameRec*)calloc((size_t)log->ticks + 1, sizeof *log->frames);
    const size_t hbN = 8 * (size_t)(hashes + motionN);
    ok = ok && car && log->desc && enc && hb && log->hashes && log->frames && (!motionN || log->motion)
         && fread(log->desc, 1, (size_t)descN, f) == (size_t)descN && fread(enc, 1, (size_t)encN, f) == (size_t)encN
         && fread(hb, 1, hbN, f) == hbN && fread(car, 1, (size_t)carAll, f) == (size_t)carAll && fgetc(f) == EOF;
    fclose(f);
    if (!ok) {
        snprintf(err, (size_t)errSize, "the payload's size is not the header's (a cut or a changed file)");
    } else {
        uint64_t s = PcInputLogFnv64(log->desc, descN, kFnvBasis);
        s = PcInputLogFnv64(enc, encN, s);
        s = PcInputLogFnv64(hb, (long)hbN, s);
        s = PcInputLogFnv64(car, carAll, s);
        if (s != sum) {
            ok = 0;
            snprintf(err, (size_t)errSize, "the payload's sum is %016llx, the header's %016llx: the log was changed "
                     "or damaged after the race server wrote it", (unsigned long long)s, sum);
        } else if (!PcInputLogDecode(enc, encN, log->ticks, log->slots, log->frames)) {
            ok = 0;
            snprintf(err, (size_t)errSize, "the frames' encoding does not hold %d ticks of %d slots", log->ticks,
                     log->slots);
        }
        for (long i = 0, at = 0; ok && i < log->numCareers; at += carN[i], i++) {
            if (!PcInputLogDecodeBytes(car + at, carN[i], log->career[i], log->careerLen[i])) {
                ok = 0;
                snprintf(err, (size_t)errSize, "career %ld's coding does not hold its %d bytes", i, log->careerLen[i]);
            }
        }
    }
    for (int k = 0; ok && k < hashes + motionN; k++) {
        uint64_t v = 0;
        for (int b = 7; b >= 0; b--) {
            v = (v << 8) | hb[8 * k + b];
        }
        if (k < hashes) {
            log->hashes[k] = v;
        } else {
            log->motion[k - hashes] = v;
        }
    }
    free(enc);
    free(hb);
    free(car);
    if (!ok) {
        PcInputLogFree(log);
    }
    return ok;
}
