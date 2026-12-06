// pc/hub/hubstore.h: round H5's stored sign-in and the sign-in page's browser (notes/online/HUB.md section 16). Host
// build only.
//
// The online service's refresh token is kept per user so that the next visit signs in silently (pc/hub/hubhttp.cpp):
//   - one file, <save folder>/pc/online_session.bin (Windows: %APPDATA%\SSX3\pc\, or SSX3_SAVE_DIR's): the text
//     "ssx3-session 1", "service ADDRESS", "refresh TOKEN" lines;
//   - Windows: protected with DPAPI (CryptProtectData: the current user's scope, no UI), so another Windows user or
//     another PC cannot read it; Linux: a 0600 file (written as a 0600 temporary, then renamed);
//   - a token stored for another service address reads as none (it is never sent elsewhere); the token is never in
//     settings.ini or a log.
#ifndef PC_HUB_HUBSTORE_H
#define PC_HUB_HUBSTORE_H

enum { kPcHubTokenMax = 384 };  ///< an access or refresh token's characters and the NUL

/**
 * The refresh token stored for service @p service ("ip:port"). @return 1 with it in @p token (@p size bytes), 0 when
 * none is stored, it is for another service, or it cannot be read (then it is forgotten)
 */
int PcHubStoreLoad(const char* service, char* token, int size);
/** Stores @p token for @p service, protected (see the file comment). @return 1 when written */
int PcHubStoreSave(const char* service, const char* token);
/** Forgets the stored sign-in (the file is removed). */
void PcHubStoreForget(void);
/**
 * Opens @p url (http:// or https:// only) in the system browser: Windows (ShellExecuteW on a thread of its own); never
 * in a hidden run (SSX3_HIDDEN) or on Linux. @return 1 when it was asked to open
 */
int PcHubStoreOpenUrl(const char* url);
/** Zeroes @p n bytes at @p p in a way the compiler keeps (a token's copies). */
void PcHubWipe(void* p, int n);

#endif /* PC_HUB_HUBSTORE_H */
