// Host platform layer: plat/audio's output sinks: where the sound driver's mixed PCM goes (docs/port/AUDIO.md).
//
// audio.c's driver tick hands each mixed buffer here (AudioOutWrite) from the sound thread, and asks how much the
// device still has queued (AudioOutQueued) to pace itself. Devices: null (discard), wav (a file only) and, on
// Windows, sdl (an SDL3 audio stream on the default playback device; SDL converts the rate and plays silence when
// the stream runs dry, so an underrun never stalls the game). Any device can tee into a WAV file (SSX3_AUDIO_WAV),
// which is how a headless run is checked. The WAV's sizes are rewritten every half second and at exit, so a run
// that is killed still leaves a readable file.
//
// The PS2 build never compiles this file (configure.py globs only src/ and asm/).
#include "audioout.h"
#include "hostlog.h"

#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <SDL3/SDL.h>
#endif

/** The device behind the sink. */
enum AudioDevice { kDevNull, kDevWav, kDevSdl };

static pthread_mutex_t gLock = PTHREAD_MUTEX_INITIALIZER;   // the writer (sound thread) vs. the exit handler
static int gOpen;
static int gDevice;
static int gRate, gChannels;
static FILE* gWav;
static unsigned long gWavBytes;         // data bytes written so far
static unsigned long gWavPatched;       // gWavBytes at the last header rewrite
static unsigned long long gFrames;      // frames written (all devices)
#ifdef _WIN32
static SDL_AudioStream* gStream;
#endif

/** Writes a little-endian 32-bit word into @p p. */
static void PutLe32(unsigned char* p, unsigned long v)
{
    p[0] = (unsigned char)v;
    p[1] = (unsigned char)(v >> 8);
    p[2] = (unsigned char)(v >> 16);
    p[3] = (unsigned char)(v >> 24);
}

/** Writes the 44-byte RIFF / WAVE header for 16-bit PCM with @p dataBytes of data at the start of the file. */
static void WriteWavHeader(unsigned long dataBytes)
{
    unsigned char h[44];
    memcpy(h, "RIFF", 4);
    PutLe32(h + 4, 36 + dataBytes);
    memcpy(h + 8, "WAVEfmt ", 8);
    PutLe32(h + 16, 16);
    h[20] = 1;                                                  // PCM
    h[21] = 0;
    h[22] = (unsigned char)gChannels;
    h[23] = 0;
    PutLe32(h + 24, (unsigned long)gRate);
    PutLe32(h + 28, (unsigned long)gRate * gChannels * 2);       // byte rate
    h[32] = (unsigned char)(gChannels * 2);                     // block align
    h[33] = 0;
    h[34] = 16;                                                 // bits per sample
    h[35] = 0;
    memcpy(h + 36, "data", 4);
    PutLe32(h + 40, dataBytes);
    fseek(gWav, 0, SEEK_SET);
    fwrite(h, 1, sizeof h, gWav);
    fseek(gWav, 0, SEEK_END);
    fflush(gWav);
    gWavPatched = dataBytes;
}

/** Opens the WAV tee at @p path; 0 when it cannot be created. */
static int OpenWav(const char* path)
{
    gWav = fopen(path, "wb");
    if (!gWav) {
        HostLog("audio", "cannot create %s: no WAV", path);
        return 0;
    }
    WriteWavHeader(0);
    HostLog("audio", "WAV: %s (%d Hz, %d channels, 16-bit)", path, gRate, gChannels);
    return 1;
}

#ifdef _WIN32
/** Opens the SDL3 stream on the default playback device; 0 when SDL has no audio here. */
static int OpenSdl(void)
{
    SDL_AudioSpec spec;
    const char* vol = getenv("SSX3_AUDIO_VOLUME");
    static const short kSilence[2 * 1152];     // 32 ms of stereo at 36 kHz

    if (!SDL_InitSubSystem(SDL_INIT_AUDIO)) {
        HostLog("audio", "SDL_InitSubSystem(audio) failed: %s", SDL_GetError());
        return 0;
    }
    spec.format = SDL_AUDIO_S16LE;
    spec.channels = gChannels;
    spec.freq = gRate;
    gStream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, NULL, NULL);
    if (!gStream) {
        HostLog("audio", "SDL_OpenAudioDeviceStream failed: %s", SDL_GetError());
        return 0;
    }
    if (vol)
        SDL_SetAudioStreamGain(gStream, (float)atof(vol));
    // a little silence first, so the first ticks' scheduling jitter does not underrun
    SDL_PutAudioStreamData(gStream, kSilence, (int)sizeof kSilence);
    SDL_ResumeAudioStreamDevice(gStream);
    HostLog("audio", "SDL3 output: %s, stream %d Hz, %d channels%s%s",
            SDL_GetAudioDeviceName(SDL_GetAudioStreamDevice(gStream)), gRate, gChannels, vol ? ", volume " : "",
            vol ? vol : "");
    return 1;
}
#endif

void AudioOutOpen(int rate, int channels)
{
    const char* dev = getenv("SSX3_AUDIO");
    const char* wav = getenv("SSX3_AUDIO_WAV");

    pthread_mutex_lock(&gLock);
    if (gOpen) {
        pthread_mutex_unlock(&gLock);
        return;
    }
    gOpen = 1;
    gRate = rate;
    gChannels = channels;
#ifdef _WIN32
    gDevice = kDevSdl;
#else
    gDevice = kDevNull;
#endif
    if (dev && !strcmp(dev, "null"))
        gDevice = kDevNull;
    else if (dev && !strcmp(dev, "wav"))
        gDevice = kDevWav;
    else if (dev && !strcmp(dev, "sdl"))
        gDevice = kDevSdl;
    else if (dev)
        HostLog("audio", "SSX3_AUDIO=%s: not null / wav / sdl; the default is used", dev);
    if (gDevice == kDevWav && !wav)
        wav = "ssx3_audio.wav";
#ifdef _WIN32
    if (gDevice == kDevSdl && !OpenSdl())
        gDevice = kDevNull;
#else
    if (gDevice == kDevSdl) {
        HostLog("audio", "SSX3_AUDIO=sdl: this host has no SDL audio (Windows only); null output");
        gDevice = kDevNull;
    }
#endif
    if (wav && !OpenWav(wav) && gDevice == kDevWav)
        gDevice = kDevNull;
    if (gDevice == kDevNull)
        HostLog("audio", "null output: the mixed sound is discarded%s", gWav ? " (WAV tee on)" : "");
    pthread_mutex_unlock(&gLock);
    atexit(AudioOutClose);
}

void AudioOutWrite(const short* pcm, int frames)
{
    pthread_mutex_lock(&gLock);
    if (!gOpen || frames <= 0) {
        pthread_mutex_unlock(&gLock);
        return;
    }
    gFrames += (unsigned long long)frames;
#ifdef _WIN32
    if (gStream)
        SDL_PutAudioStreamData(gStream, pcm, frames * gChannels * 2);
#endif
    if (gWav) {
        size_t bytes = (size_t)frames * gChannels * 2;
        if (fwrite(pcm, 1, bytes, gWav) == bytes)
            gWavBytes += (unsigned long)bytes;
        if (gWavBytes - gWavPatched >= (unsigned long)gRate * gChannels)     // every half second
            WriteWavHeader(gWavBytes);
    }
    pthread_mutex_unlock(&gLock);
}

int AudioOutQueued(void)
{
#ifdef _WIN32
    if (gStream) {
        int bytes = SDL_GetAudioStreamQueued(gStream);
        return bytes < 0 ? 0 : bytes / (gChannels * 2);
    }
#endif
    return -1;
}

double AudioOutSeconds(void)
{
    double s;
    pthread_mutex_lock(&gLock);
    s = gOpen && gRate > 0 ? (double)gFrames / (double)gRate : -1.0;
    pthread_mutex_unlock(&gLock);
    return s;
}

void AudioOutClose(void)
{
    pthread_mutex_lock(&gLock);
    if (gOpen) {
        if (gWav) {
            WriteWavHeader(gWavBytes);
            fclose(gWav);
            gWav = NULL;
        }
#ifdef _WIN32
        if (gStream) {
            SDL_DestroyAudioStream(gStream);
            gStream = NULL;
        }
#endif
        HostLog("audio", "output closed: %llu frames (%.1f s)", gFrames, gRate ? (double)gFrames / gRate : 0.0);
        gOpen = 0;
    }
    pthread_mutex_unlock(&gLock);
}
