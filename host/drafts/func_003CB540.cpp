// From peak3project's fork (github.com/peak3project/ssx3).
// PORT: PS2-only hand-written routine (splat-marked; hand-written add/addi in its VU0/MMI loop, all values kept in stack slots around a 156-instruction VU0 block, callback through jalr); the whole
// body is one asm block so the PS2 build stays byte-exact. A port replaces this function.
// host/drafts: the PS2 branch (#if EE_INLINE_ASM) is not vendored; the harness draft has it
/**
 * PORT: C port of the resampler above (SFILTER's rsf process function, the RSFSTATE node's filterfn; SFILTER_rsfinit
 * stores it). It pulls input from sfn.pfnnext (filterfn(next, count, scratch, dst, requester)) and writes `frames`
 * floats to out; history[] holds the 4 input samples the next call starts from, centersample offsets them.
 *
 * Pitch 1.0 (incr16_16 == 0x10000): the input goes straight to out, after history[centersample..3] (from the second
 * call on). Other pitches: the input goes to scratch after history[0..3] (or centersample zeros on the first call),
 * then out[k] = y0 + (y1 - y0) * frac at the 16.16 position acc16_16 + k * incr16_16 (16 outputs per pass, so
 * frames is a multiple of 16), and acc16_16 keeps the fraction. When the input node returns 0 or less, that is the
 * result and history[] is cleared. The asm's fifth argument is unused (it is overwritten).
 */
int func_003CB540(RSFSTATE* st, int frames, float* scratch, float* out, int req)
{
    SFILTERNODE* next;
    float* src;
    int count;
    int got;
    int i;

    if (st->incr16_16 == 0x10000) {
        float* dst = out;
        float* tail;
        count = frames;
        if (st->firstdone == 0) {
            count = frames + 4 - st->centersample;
        } else {
            for (i = 0; i < 4 - st->centersample; i++)
                *dst++ = st->history[i + st->centersample];
        }
        next = st->sfn.pfnnext;
        got = next != 0 ? next->filterfn(next, count, scratch, dst, st->sfn.requester) : frames;
        if (got <= 0) {
            if (st->firstdone == 0)
                st->firstdone = 1;
            for (i = 0; i < 4; i++)
                st->history[i] = 0.0f;
            return got;
        }
        if (st->firstdone == 0) {
            st->firstdone = 1;
            tail = dst + frames - st->centersample;
        } else {
            tail = dst + frames - 4;
        }
        for (i = 0; i < 4; i++)
            st->history[i] = tail[i];
        return frames;
    }

    count = (int)((st->incr16_16 * (unsigned int)frames + st->acc16_16) >> 16);
    src = scratch;
    if (st->firstdone == 0) {
        count = count + 4 - st->centersample;
        for (i = 0; i < st->centersample; i++)
            *src++ = 0.0f;
    } else {
        for (i = 0; i < 4; i++)
            *src++ = st->history[i];
    }
    next = st->sfn.pfnnext;
    if (count > 0 && next != 0) {
        got = next->filterfn(next, count, out, src, st->sfn.requester);
        if (got <= 0) {
            if (st->firstdone == 0)
                st->firstdone = 1;
            for (i = 0; i < 4; i++)
                st->history[i] = 0.0f;
            return got;
        }
    }
    if (st->firstdone != 0)
        src -= 4 - st->centersample;
    else
        st->firstdone = 1;
    {
        unsigned int incr = st->incr16_16;
        unsigned int acc = st->acc16_16;
        float* dst = out;
        float* end = out + frames;
        const float* tail;
        do {
            for (i = 0; i < 16; i++) {
                unsigned int pos = acc + (unsigned int)i * incr;
                const float* p = src + (pos >> 16);
                float frac = (float)(int)(pos & 0xFFFFu) * (1.0f / 65536.0f);
                float y0 = p[0];
                float diff = p[1] - y0;
                float step = diff * frac;
                dst[i] = step + y0;
            }
            acc += 16u * incr;
            dst += 16;
        } while (dst != end);
        tail = src + ((int)(acc >> 16) - st->centersample);
        for (i = 0; i < 4; i++)
            st->history[i] = tail[i];
        st->acc16_16 = acc & 0xFFFFu;
    }
    return frames;
}
