#ifndef EALIB_MIX_H
#define EALIB_MIX_H

// EA's library code around mix.

struct SNDFILTERDEF;

struct MIXCONFIG;

#ifdef __cplusplus
extern "C" {
#endif
extern unsigned int sndmixfastramleft;     // what the voices have left of SNDSYSSET::fastramsize

void MIX_create(struct MIXCONFIG* cfg);
int MIX_getframe(int idx);
void MIX_audio(short** outs, int frames);
void MIX_audioslice(short** outs, int n);
void MIX_destroy(void);
void MIXI_mixScaled(int n, float* src, float* dst, float scale);
void SNDMIX_setmasterlowpass(float cutoff);
void MIX_filteradd(int voice, int channelIndex, struct SNDFILTERDEF* filterDesc);
void MIX_filterremove(int voice, int filterOrder);
void MIX_play(int voice);
void MIX_playinit(int id, int fmt, int ch, int sampleData, unsigned int loopStart, int strm, int channelCount,
                  int totalFrames,
                  int sustainStart, int sustainEnd, int u10, int u11, int platformVersion, int prio);
void MIX_reset(void);
void MIX_setClipFilter(int voice, int level);
void MIX_setFxSendOutput(int* sendOutput);
void MIX_sethighpass(int voice, int cutoff);
void MIX_setpitch(int idx, int n);
void MIX_setresamplequality(int quality);
void MIX_settimemult(int voice, int timeMult);
void MIX_startSoftwareFx(int outputRate, unsigned char* data);
void MIX_stop(int idx);
void MIX_stopSoftwareFx(void);
void MIXI_convert16ToFloat(int n, short* src, float* dst);
void MIXI_convert16ToFloatUnaligned(int n, short* src, float* dst);
void MIXI_initunpack16(void);
void MIXI_initunpackmt(void);
void MIXI_initunpackxa(void);
void MIXI_interpolatemix(float* input, float* accum, float fparg0, float fparg1);
void MIXI_stop(int voice);
struct MIXCONFIG;

#ifdef __cplusplus
}
#endif

#endif // EALIB_MIX_H
