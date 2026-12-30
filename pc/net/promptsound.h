// pc/net/promptsound.h: the prompts' sounds that a ride does not have loaded (round DUOUI). Host build only.
#ifndef PC_NET_PROMPTSOUND_H
#define PC_NET_PROMPTSOUND_H
#ifdef __cplusplus
extern "C" {
#endif

/** Where a prompt's sound is: a bank of the player's disc that this file attaches, or the ride's own main bank. */
enum PcPromptBank { kPcPromptMComm, kPcPromptMenus, kPcPromptBanks, kPcPromptMain = kPcPromptBanks };

/** At a co-op segment's load, on a client: the banks read from the player's disc (once) and attached. */
void PcPromptSoundsLoad(void);
/** Hook game_purge: the banks detached before the game's audio purge, which would free this file's memory as its own. */
void PcPromptSoundsPurge(void);
/** Plays patch @p patch of @p bank (inside the sound seam's presentation scope). @return its handle, < 0: not there */
int PcPromptSound(int bank, int patch);

#ifdef __cplusplus
}
#endif
#endif // PC_NET_PROMPTSOUND_H
