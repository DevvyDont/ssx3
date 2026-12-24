#ifndef EALIB_CDVD_H
#define EALIB_CDVD_H

// EA's library code around cdvd.

#ifdef __cplusplus
extern "C" {
#endif
extern char CDVD_callbackThreadStack[];
extern char CDVD_sectorBuffer[];
extern char* CDVD_fileTable[];
extern int CDVD_state[];

int CDVD_hashname(const char* str, int seed);
int CDVD_readFileEntry(int fileIndex, char* nameOut, int* sizeOut, int* sectorOut);
int CDVD_recoverRead(void);
void CDVD_issueStepRead(void);
void CDVD_readerThread(void);
void CDVD_shutdownFileSystem(void);
void CDVD_wakeReader(void);
#ifdef __cplusplus
}
#endif

#endif // EALIB_CDVD_H
