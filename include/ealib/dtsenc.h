#ifndef EALIB_DTSENC_H
#define EALIB_DTSENC_H

// EA's library code around dtsenc.

#ifdef __cplusplus
extern "C" {
#endif
int DTSENC_encodeFrame(int* data, int key, char* buf);
int DTSENC_getBufferSizes(int mode, int quality, int* outStateSize, int* outWorkSize);
int DTSENC_init(int mode, int rate, char* buf);
void DTSENC_decimateLfe(short* in, float* out, float* state, const float* coef);
void DTSENC_dmaFromScratchpad(int sprAddr, int memAddr, int qwordCount, int flags);
void DTSENC_dmaToScratchpad(int memAddr, int sprAddr, int qwordCount, int flags);
void DTSENC_findBandPeaks(void* src, float* dst);
void DTSENC_install(void);
void DTSENC_packScaleFactors40(void);
void DTSENC_packScaleFactors51(char* channelInputs);
void DTSENC_quantize10Bit(void* in, void* out, float scale);
void DTSENC_quantize5Bit(void* in, void* out, float scale);
void DTSENC_quantize8Bit(void* in, void* out, float scale);
void DTSENC_quantizeChannel40(int ch);
void DTSENC_quantizeChannel51(int ch);
void DTSENC_transformStage10(void* in, void* scale, void* out, int stride);
void DTSENC_transformStage9(void* in, void* scale, void* out);
void DTSENC_writeBits(int value, int n);
void DTSENC_writeFrameHeader(void);
#ifdef __cplusplus
}
#endif

#endif // EALIB_DTSENC_H
