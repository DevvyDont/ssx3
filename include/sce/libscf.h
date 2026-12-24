#ifndef SCE_LIBSCF_H
#define SCE_LIBSCF_H

// Sony's SDK: the libscf functions the game calls.

#ifdef __cplusplus
extern "C" {
#endif
int sceScfGetDateFormat(void);
int sceScfGetLanguage(void);
int sceScfGetSpdif(void);
int sceScfGetTimeNotation(void);
void sceScfGetGMTfromRTC(void*);
void sceScfGetLocalTimefromRTC(unsigned char* clock);
#ifdef __cplusplus
}
#endif

#endif // SCE_LIBSCF_H
