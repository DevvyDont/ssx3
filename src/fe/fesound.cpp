#include "common.h"
#include "fe/festatetransition.h"
#include "fe/feinput.h"
#include "be/beintoption.h"
#include "sound/ssxaudio.h"
#include "bx/appman.h"
#include "fe/fesound.h"
#include "fe/festateselectmp.h"
#include "fe/fereal.h"
#include "fe/fecustom.h"
#include "be/beintnewrace.h"
#include "main/ssxapp.h"
#include "main/loadscreens.h"
#include "fe/festatebigradio.h"     // cFEStateRequestLine (its size: the host's holds 128 songs)
#include "be/beintnetwork.h"
#include "fe/festatenet.h"
#include "fe/festatetitle.h"
#include "util/locale.h"
#include "fe/fepopupselectmultiplayermode.h"
#include "sound/audiointerface.h"
#include "fe/festateaudiooptions.h"
#include "fe/festatebonusmaterial.h"
#include "fe/festatebuyattrib.h"
#include "fe/festatecareerstats.h"
#include "fe/festatecharselect.h"
#include "fe/festatecharsetup.h"
#include "fe/festatecredits.h"
#include "fe/festateload.h"
#include "fe/festatelodge.h"
#include "fe/festatelodgeriderdetail.h"
#include "fe/festatemainmenu.h"
#include "fe/festatemountainroom.h"
#include "fe/festatempcircuit.h"
#include "fe/festatenetconfig.h"
#include "fe/festatenetssxworld.h"
#include "fe/festateonlinemainmenu.h"
#include "fe/festateoptions.h"
#include "fe/festateoptionsgame.h"
#include "fe/festateoptionshud.h"
#include "fe/festateoptionssound.h"
#include "fe/festatepeakroom.h"
#include "fe/festateprofile.h"
#include "fe/festaterelogin.h"
#include "fe/festaterewards.h"
#include "fe/festaterewardsroom.h"
#include "fe/festateriderbio.h"
#include "fe/festateruleselect.h"
#include "fe/festatetrophyroom.h"
#include "fe/festateubertrick.h"

#ifdef SKIP_ASM
extern "C" void* cFESound_cFESound(cFESound* self);
#endif

//100%
INCLUDE_ASM("fe/fesound", cFESound_cFESound);
#ifdef SKIP_ASM
/**
 * Constructs the front end's sound interface.
 *
 * Runs the base constructor (cUISoundInterface_cUISoundInterface), stores the vtable cFESound_vtbl and zeroes +0x4.
 */
cFESound::cFESound()
{
    mDummyVar = 0;
}
#endif

//100%
INCLUDE_ASM("fe/fesound", cFESound_playSound);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/**
 * Plays the front-end menu sound for a UI sound event (vtable cFESound_vtbl entry 2, playSound).
 *
 * kMenuNavHorizontal plays keMenuSoundType_FELeftRight, kMenuNavVertical FEUpDown, kMenuCancel FEBack, kMenuError
 * FEError, and kMenuOption and kMenuSelect FEForward (cSSXAudio_MenuSound on cAudioInterface_bxAudio()); other events
 * are silent.
 *
 * @param sel  the UI sound event (cUISoundInterface::tUISoundEnums)
 */
void cFESound::playSound(int sel)
{
    switch (sel) {
    case kMenuNavHorizontal:
        cAudioInterface::bxAudio()->MenuSound(keMenuSoundType_FELeftRight);
        break;
    case kMenuNavVertical:
        cAudioInterface::bxAudio()->MenuSound(keMenuSoundType_FEUpDown);
        break;
    case kMenuCancel:
        cAudioInterface::bxAudio()->MenuSound(keMenuSoundType_FEBack);
        break;
    case kMenuError:
        cAudioInterface::bxAudio()->MenuSound(keMenuSoundType_FEError);
        break;
    case kMenuOption:
        cAudioInterface::bxAudio()->MenuSound(keMenuSoundType_FEForward);
        break;
    case kMenuSelect:
        cAudioInterface::bxAudio()->MenuSound(keMenuSoundType_FEForward);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/fesound", cOVSound_cOVSound);
#ifdef SKIP_ASM
/**
 * Constructs the overlay sound interface.
 *
 * Runs cUISoundInterface_cUISoundInterface (the UI sound interface base), installs cOVSound_vtbl at +0x0 and clears +0x4.
 */
cOVSound::cOVSound()
{
    mDummyVar = 0;
}
#endif

//100%
INCLUDE_ASM("fe/fesound", cOVSound_playSound);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/**
 * Plays the overlay menu sound for a UI sound event.
 *
 * Maps @p sel to an in-game menu sound played with cSSXAudio_MenuSound() on the audio object
 * (cAudioInterface_bxAudio()): kMenuNavHorizontal plays keMenuSoundType_IGLeftRight, kMenuNavVertical IGUpDown,
 * kMenuCancel IGBack, kMenuError IGError, and kMenuOption and kMenuSelect IGForward; other values play nothing.
 *
 * @param sel  the sound event (cUISoundInterface::tUISoundEnums; On Tour: int e)
 */
void cOVSound::playSound(int sel)
{
    switch (sel) {
    case kMenuNavHorizontal:
        cAudioInterface::bxAudio()->MenuSound(keMenuSoundType_IGLeftRight);
        break;
    case kMenuNavVertical:
        cAudioInterface::bxAudio()->MenuSound(keMenuSoundType_IGUpDown);
        break;
    case kMenuCancel:
        cAudioInterface::bxAudio()->MenuSound(keMenuSoundType_IGBack);
        break;
    case kMenuError:
        cAudioInterface::bxAudio()->MenuSound(keMenuSoundType_IGError);
        break;
    case kMenuOption:
        cAudioInterface::bxAudio()->MenuSound(keMenuSoundType_IGForward);
        break;
    case kMenuSelect:
        cAudioInterface::bxAudio()->MenuSound(keMenuSoundType_IGForward);
        break;
    }
}
#endif
