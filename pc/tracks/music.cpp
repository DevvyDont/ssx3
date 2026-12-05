// pc/tracks/music.cpp: an imported track's music (track import round T5B; notes/tracks/RECON_U.md 4, LOCATION22.md
// 2.5). Host build only.
//
// Location 22 sits past the hubs' ids (17-21), so the radio counts it as a hub: cSSXAudio::StartLocationMusic plays the
// peak theme of GetLocationPeakBit(22), kPEAKBIT_None, which falls through to Peak 3's (sphub3.mus), and
// cSSXAudio::GetSongCategory gives it category 4, which no race song has. While a track holds location 22, the music's
// questions take the host event's location instead (the event the track was entered from: Snow Jam's race for the
// development selector), so a race plays the EA Trax race songs (category 0) as that event does:
//  - hook track_music_location: StartLocationMusic's hub test and GetSongCategory's location;
//  - hook track_music_peak: the mountain radio's peak ambience (Peak1Amb-Peak3Amb), the host's peak.
// The rest of the radio (the playlist, the request line, the DJ's lines, which keep location 22's own peak bit, none)
// is SSX 3's own. Retail locations and the classic route: no track holds location 22, nothing changes.
#define SKIP_ASM 1
#define HOST 1
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Weverything"
#include "sound/ssxaudio.h"
#pragma clang diagnostic pop

#include "pc_hook.h"
#include "tracks.h"

/**
 * Hook track_music_location (cSSXAudio::StartLocationMusic, after it copies the race's location record;
 * cSSXAudio::GetSongCategory, after it reads the race's location): location 22, while a track holds it, is answered
 * as the host event's location.
 * @param location  the race's location id, replaced for location 22
 */
extern "C" void PcHook_track_music_location(int* location)
{
    const int host = PcTracksHostLocation();
    if (host >= 0 && *location == kPcTracksLocation)
        *location = host;
}

/**
 * Hook track_music_peak (cSSXAudio::StartLocationMusic, the mountain radio): when the peak comes from the location
 * (@p type kPEAKBIT_FromLocation) and a track holds location 22, the ambience is the host event's peak
 * (cSSXAudio::GetLocationPeakBit of the host location).
 * @param audio  the sound system
 * @param peak   the ePeakBit just looked up for the race's location, replaced
 * @param type   the caller's ePeakBit, or kPEAKBIT_FromLocation
 */
extern "C" void PcHook_track_music_peak(struct cSSXAudio* audio, int* peak, int type)
{
    const int host = PcTracksHostLocation();
    if (host >= 0 && type == kPEAKBIT_FromLocation)
        *peak = audio->GetLocationPeakBit((unsigned int)host);
}
