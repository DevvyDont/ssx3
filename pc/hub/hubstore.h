// pc/hub/hubstore.h: round H5's stored sign-in and the sign-in page's browser (docs/online/HUB.md section 16). Host
// build only.
//
// The online service's refresh token is kept per user so that the next visit signs in silently (pc/hub/hubhttp.cpp):
//   - the text "ssx3-session 1", "service ADDRESS", "refresh TOKEN" lines;
//   - Windows (round LT, docs/port/ANTIVIRUS.md 4, option B): in Windows Credential Manager, a generic credential
//     "SSX3+ online sign-in <16 hex>" (the hex: the save folder's path hashed, so each save folder, SSX3_SAVE_DIR or a
//     test's APPDATA, has its own, as the file had), user name "SSX3+", kept on this PC only
//     (CRED_PERSIST_LOCAL_MACHINE); Windows encrypts it for the current user (DPAPI underneath). The player sees it
//     in Control Panel > Credential Manager. The file of earlier versions (<save folder>\pc\online_session.bin under
//     CryptProtectData) is removed unread at the first load: no crypt32 import; the player signs in once more;
//   - Linux: one file, <save folder>/pc/online_session.bin, 0600 (written as a 0600 temporary, then renamed);
//   - a token stored for another service address reads as none (it is never sent elsewhere); the token is never in
//     settings.ini or a log.
//
// Round AV3 (docs/port/ANTIVIRUS.md 8): a Windows release (SSX3_RELEASE_BUILD, _WIN32: the exe testers run) has no
// sign-in of its own: no device flow, no stored token, no Credential Manager call. The SSX3+ launcher signs in, keeps
// the refresh token and renews it; the game gets its access tokens over the launcher's channel (pc/launcher.h) and
// keeps them in memory only. Development builds keep the device flow and the store below for a game started without
// the launcher (play.sh, the tests), and so does a release's Linux build (release.sh's build_win/ssx3_host: the VPS's
// tools/online/vps/release_race.sh signs its clients in through the fake Discord; never shipped to players).
#ifndef PC_HUB_HUBSTORE_H
#define PC_HUB_HUBSTORE_H

#if defined(SSX3_RELEASE_BUILD) && defined(_WIN32)
#define PC_HUB_OWN_SIGNIN 0     ///< round AV3: a Windows release signs in through the launcher only
#else
#define PC_HUB_OWN_SIGNIN 1     ///< development builds: the device flow and the stored token too
#endif

enum { kPcHubTokenMax = 384 };  ///< an access or refresh token's characters and the NUL

/**
 * The refresh token stored for @p service ("ip:port"; a release: none, ever, round AV3). @return 1 with it in
 * @p token (@p size bytes), 0 when none is stored, it is for another service, or it cannot be read (then it is
 * forgotten)
 */
int PcHubStoreLoad(const char* service, char* token, int size);
/** Stores @p token for @p service, protected (see the file comment). @return 1 when written */
int PcHubStoreSave(const char* service, const char* token);
/** Forgets the stored sign-in (the credential, or the file, is removed; Windows: an earlier version's file too). */
void PcHubStoreForget(void);
/**
 * Opens @p url (http:// or https:// only) in the system browser: Windows (ShellExecuteW on a thread of its own); never
 * in a hidden run (SSX3_HIDDEN) or on Linux. @return 1 when it was asked to open
 */
int PcHubStoreOpenUrl(const char* url);
/** Zeroes @p n bytes at @p p in a way the compiler keeps (a token's copies). */
void PcHubWipe(void* p, int n);

#endif /* PC_HUB_HUBSTORE_H */
