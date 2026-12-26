#ifndef EALIB_DTSENC_H
#define EALIB_DTSENC_H

// EA's library code around dtsenc.

// What the encoder takes: four channels, or five and the low-frequency one.
enum { kDTS_4_0 = 1, kDTS_5_1 = 2 };

// Four floats, for the VU0.
typedef struct DTSVEC {
    float lanes[4];
} __attribute__((aligned(16))) DTSVEC;

typedef struct DTSENCCHANNEL {
    float* history;                     // 0x00 its last samples, for the window
    unsigned char scalefactors[24];     // 0x04 of the frame, by subband: an index of DTSENC_scaleFactors
} DTSENCCHANNEL;

typedef struct DTSENCSTATE {
    unsigned char mode;                 // 0x00 kDTS_*
    unsigned char channels;             // 0x01 without the low-frequency one
    char unk_02[0x2];
    unsigned short history;             // 0x04 samples a window needs of the past: 224, 352 or 480, by the quality
    unsigned short bitpos;              // 0x06 of the frame
    unsigned char* frame;               // 0x08 bytes swapped in pairs
    float peakscale[24];                // 0x0C by subband: 1 / the largest code
    float lfehistory[6];                // 0x6C
    DTSENCCHANNEL* channel[5];          // 0x84
} DTSENCSTATE;

// What a frame needs while it is made; on the scratchpad if the caller has room there.
typedef struct DTSENCWORK {
    float subbands[24][16];             // 0x000
    DTSVEC block1[32];                  // 0x600 the filter bank's stages work from one to the other
    DTSVEC block2[32];                  // 0x800
    unsigned short codes[16];           // 0xA00 a subband, quantized
    float* input;                       // 0xA20 the history and the channel's samples; then its peaks
    DTSVEC* window;                     // 0xA24
    DTSVEC* coefs6;                     // 0xA28 of the filter bank's stages 6 to 10
    DTSVEC* coefs7;                     // 0xA2C
    DTSVEC* coefs8;                     // 0xA30
    DTSVEC* coefs9;                     // 0xA34
    DTSVEC* coefs10;                    // 0xA38
    unsigned char onscratchpad;         // 0xA3C
} DTSENCWORK;

extern DTSENCSTATE* DTSENC_state;
extern DTSENCWORK* DTSENC_work;
extern int DTSENC_scaleFactors[];
extern signed char DTSENC_smallScaleIndex[];    // of the peaks 0 to 3
extern float DTSENC_lfeFilter[];
extern float DTSENC_transformCoefs[];           // by subband
extern float DTSENC_scaledTransformCoefs[];     // times what the mode's codes allow
extern DTSVEC DTSENC_window4Tap[];
extern DTSVEC DTSENC_window6Tap[];
extern DTSVEC DTSENC_window8Tap[];
extern DTSVEC DTSENC_coefs6[];                     // the stages' coefficients: 1 row for the 6th
extern DTSVEC D_0044C990[];                     // 2 for the 7th
extern DTSVEC D_0044C9B0[];                     // 3 for the 8th
extern DTSVEC D_0044C9E0[];                     // 6 for the 9th

#ifdef __cplusplus
extern "C" {
#endif
// The driver's way to the encoder, so that a game without DTS output does not link it: DTSENC_install sets them.
extern int (*SNDDRV_dtsGetBufferSizes)(int mode, int quality, int* stateSize, int* workSize);
extern int (*SNDDRV_dtsInit)(int mode, int quality, char* state);
extern int (*SNDDRV_dtsEncodeFrame)(char** channels, char* out, char* work);
void DTSENC_install(void);
void DTSENC_dmaToScratchpad(void* mem, void* spr, int qwordCount, int flags);
void DTSENC_dmaFromScratchpad(void* spr, void* mem, int qwordCount, int flags);
void DTSENC_writeBits(int value, int n);
void DTSENC_writeFrameHeader(void);
void DTSENC_encodeLfe(short* lfeInput, signed char* out, signed char* out8);
void DTSENC_analyzeChannel(short* pcmInput, DTSVEC* bandSamples, float* history);
void DTSENC_quantizeChannel40(int ch);
void DTSENC_packScaleFactors40(void);
void DTSENC_quantizeChannel51(int ch);
void DTSENC_packScaleFactors51(short** pcm);
int DTSENC_getBufferSizes(int mode, int quality, int* outStateSize, int* outWorkSize);
int DTSENC_init(int mode, int rate, char* buf);
int DTSENC_encodeFrame(char** channels, char* out, char* work);
void DTSENC_copyBlock(DTSVEC* src, DTSVEC* dst, unsigned int n);
void DTSENC_convertPcmToFloat(long* src, DTSVEC* dst, unsigned int n);
void DTSENC_windowBlock4Tap(DTSVEC* input, DTSVEC* weights, DTSVEC* out);
void DTSENC_windowBlock6Tap(DTSVEC* input, DTSVEC* weights, DTSVEC* out);
void DTSENC_windowBlock8Tap(DTSVEC* input, DTSVEC* weights, DTSVEC* out);
void DTSENC_transformStage1(DTSVEC* front);
void DTSENC_transformStage2(DTSVEC* src, DTSVEC* dst);
void DTSENC_transformStage3(DTSVEC* src, DTSVEC* dst);
void DTSENC_transformStage4(DTSVEC* src, DTSVEC* dst);
void DTSENC_transformStage5(DTSVEC* src, DTSVEC* dst);
void DTSENC_transformStage6(DTSVEC* src, DTSVEC* dst);
void DTSENC_transformStage7(DTSVEC* src, DTSVEC* dst, DTSVEC* output);
void DTSENC_transformStage8(DTSVEC* src, DTSVEC* dst, DTSVEC* output);
void DTSENC_transformStage9(void* in, void* scale, void* out);
void DTSENC_transformStage10(void* in, void* scale, void* out, int stride);
void DTSENC_findBandPeaks(void* src, float* dst);
void DTSENC_quantize12Bit(void* in, void* out, float scale);
void DTSENC_quantize10Bit(void* in, void* out, float scale);
void DTSENC_quantize8Bit(void* in, void* out, float scale);
void DTSENC_quantize5Bit(void* in, void* out, float scale);
void DTSENC_decimateLfe(short* in, float* out, float* state, const float* coef);
#ifdef __cplusplus
}
#endif

#endif // EALIB_DTSENC_H
