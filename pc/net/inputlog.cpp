// pc/net/inputlog.cpp: the race's input log (round L4, fork issue #20; pc/net/inputlog.h, docs/online/LEADERBOARDS.md
// section 12). Host build only; independent of the game (net_selftest links it with the session's files alone, so
// C++98 as they are).
#include "inputlog.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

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
    unsigned char* enc = (unsigned char*)malloc((size_t)encN + 1);
    unsigned char* hb = (unsigned char*)calloc((size_t)log->numHashes + 1, 8);
    FILE* f;
    int ok;
    if (!enc || !hb) {
        free(enc);
        free(hb);
        snprintf(err, (size_t)errSize, "out of memory");
        return 0;
    }
    PcInputLogEncode(log->frames, log->ticks, log->slots, enc);
    for (int k = 0; k < log->numHashes; k++) {
        for (int b = 0; b < 8; b++) {
            hb[8 * k + b] = (unsigned char)(log->hashes[k] >> (8 * b));
        }
    }
    uint64_t sum = PcInputLogFnv64(log->desc, log->descLen, kFnvBasis);
    sum = PcInputLogFnv64(enc, encN, sum);
    sum = PcInputLogFnv64(hb, 8L * log->numHashes, sum);
    h.n = 0;
    Add(&h, "ssx3inputlog %d\nbuild %s\nbuild_id %08x\ndata %08x\ntables %08x\nepoch %s\nslots %d\nticks %d\nheats %d",
        kPcInputLogVersion, log->build[0] ? log->build : "-", log->buildId, log->dataHash, log->tablesHash,
        log->epoch[0] ? log->epoch : "-", log->slots, log->ticks, log->heats);
    for (int i = 0; i < log->heats && i < kPcInputLogHeats; i++) {
        Add(&h, " %d", log->heatFirst[i]);
    }
    Add(&h, "\nend %d %d\n", log->endClosed, log->endTick);
    for (int i = 0; i < log->numFinish; i++) {
        const PcInputLogFinish* x = &log->finish[i];
        Add(&h, "finish %d %d %d %d\n", x->heat, x->slot, x->tick, x->bot);
    }
    Add(&h, "hash_every %d\nhashes %d\ndesc %d\nframes %ld\nsum %016llx\n.\n", log->hashEvery, log->numHashes,
        log->descLen, encN, (unsigned long long)sum);
    snprintf(tmp, sizeof tmp, "%s.tmp", path);
    f = h.n < (int)sizeof h.buf ? fopen(tmp, "wb") : NULL;
    ok = f && Put(f, h.buf, (size_t)h.n) && Put(f, log->desc, (size_t)log->descLen) && Put(f, enc, (size_t)encN)
         && Put(f, hb, 8 * (size_t)log->numHashes);
    ok = f && fclose(f) == 0 && ok;
    free(enc);
    free(hb);
    if (!ok || rename(tmp, path) != 0) {
        remove(tmp);
        snprintf(err, (size_t)errSize, "cannot write %s", path);
        return 0;
    }
    if (bytes) {
        *bytes = h.n + log->descLen + encN + 8L * log->numHashes;
    }
    return 1;
}

extern "C" void PcInputLogFree(PcInputLog* log)
{
    free(log->hashes);
    free(log->desc);
    free(log->frames);
    memset(log, 0, sizeof *log);
}

extern "C" int PcInputLogRead(const char* path, PcInputLog* log, char* err, int errSize)
{
    FILE* f = fopen(path, "rb");
    char line[256];
    long encN = -1;
    int version = -1, hashes = -1, descN = -1, ok = 1;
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
        } else if (!strcmp(key, "desc")) {
            ok = sscanf(line + m, "%d", &descN) == 1 && descN >= 0 && descN < kNetMaxDesc;
        } else if (!strcmp(key, "frames")) {
            ok = sscanf(line + m, "%ld", &encN) == 1 && encN >= 0 && encN < (1L << 30);
        } else if (!strcmp(key, "sum")) {
            ok = sscanf(line + m, "%llx", &sum) == 1;
        }                           // (an unknown key: a later version's addition, ignored)
    }
    if (ok && version != kPcInputLogVersion) {
        snprintf(err, (size_t)errSize, "not an input log of version %d (%d)", kPcInputLogVersion, version);
        fclose(f);
        return 0;
    }
    if (!ok || log->slots < 0 || log->ticks < 0 || hashes < 0 || descN < 0 || encN < 0) {
        snprintf(err, (size_t)errSize, "the header is not an input log's (line \"%.60s\")", line);
        fclose(f);
        return 0;
    }
    log->numHashes = hashes;
    log->descLen = descN;
    log->desc = (char*)calloc((size_t)descN + 1, 1);
    enc = (unsigned char*)malloc((size_t)encN + 1);
    hb = (unsigned char*)malloc(8 * (size_t)hashes + 1);
    log->hashes = (uint64_t*)calloc((size_t)hashes + 1, sizeof *log->hashes);
    log->frames = (PcNetFrameRec*)calloc((size_t)log->ticks + 1, sizeof *log->frames);
    ok = log->desc && enc && hb && log->hashes && log->frames && fread(log->desc, 1, (size_t)descN, f) == (size_t)descN
         && fread(enc, 1, (size_t)encN, f) == (size_t)encN && fread(hb, 1, 8 * (size_t)hashes, f) == 8 * (size_t)hashes
         && fgetc(f) == EOF;
    fclose(f);
    if (!ok) {
        snprintf(err, (size_t)errSize, "the payload's size is not the header's (a cut or a changed file)");
    } else {
        uint64_t s = PcInputLogFnv64(log->desc, descN, kFnvBasis);
        s = PcInputLogFnv64(enc, encN, s);
        s = PcInputLogFnv64(hb, 8L * hashes, s);
        if (s != sum) {
            ok = 0;
            snprintf(err, (size_t)errSize, "the payload's sum is %016llx, the header's %016llx: the log was changed "
                     "or damaged after the race server wrote it", (unsigned long long)s, sum);
        } else if (!PcInputLogDecode(enc, encN, log->ticks, log->slots, log->frames)) {
            ok = 0;
            snprintf(err, (size_t)errSize, "the frames' encoding does not hold %d ticks of %d slots", log->ticks,
                     log->slots);
        }
    }
    for (int k = 0; ok && k < hashes; k++) {
        uint64_t v = 0;
        for (int b = 7; b >= 0; b--) {
            v = (v << 8) | hb[8 * k + b];
        }
        log->hashes[k] = v;
    }
    free(enc);
    free(hb);
    if (!ok) {
        PcInputLogFree(log);
    }
    return ok;
}
