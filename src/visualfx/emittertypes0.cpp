#include "common.h"
#include "render/particle.h"
#include "visualfx/attachedemitterfx.h"
#include "ai/rider.h"
#include "worldpainter/worldpainterquery.h"
#include "visualfx/worldlightman.h"
#include "bx/appman.h"
#include "ui/uithing.h"
#include "visualfx/snowfall.h"
#include "visualfx/visualeffectsman.h"
#include "visualfx/transitionobj.h"
#include "visualfx/aivisualeffectsman.h"
#include "visualfx/lensfx.h"
#include "visualfx/avalanche.h"
#include "visualfx/cutscenetransitionman.h"
#include "replay/replay.h"
#include "visualfx/transitionman.h"
#include "visualfx/fog.h"
#include "ai/riderhandler.h"
#include "be/beintnetwork.h"
#include "main/ssxapp.h"
#include "util/cfm_sav.h"
#include "bx/memory.h"
#include "visualfx/splashfx.h"

//100%
INCLUDE_ASM("visualfx/emittertypes0", fillEmitterTypes0To9__18cAttachedEmitterFX);
#ifdef SKIP_ASM
/**
 * Fills attached-emitter types 0 to 9 of the table cAttachedEmitterFX::mEmitterDataArray (tAttachedEmitterTypeData
 * records).
 *
 * cAttachedEmitterFX::loadEmitterTypes allocates the 20-record table (5440 bytes, "AttachedEmitterTypeData") and then calls this and
 * cAttachedEmitterFX::fillEmitterTypes10To19 (types 10 to 19). cAttachedEmitterFX::createEmitter creates attached emitters from it by kind.
 */
void cAttachedEmitterFX::fillEmitterTypes0To9()
{
    tAttachedEmitterTypeData* emitterTypes = cAttachedEmitterFX::mEmitterDataArray;
    emitterTypes[0].particle.NumParticles = 1;
    emitterTypes[0].particle.NumBlur = 0;
    emitterTypes[0].particle.Duration = -1.0f;
    emitterTypes[0].particle.Damp = 1.0f;
    emitterTypes[0].particle.Size = 40.0f;
    emitterTypes[0].particle.Life = 1.0f;
    emitterTypes[0].particle.SizeR = 0.0f;
    emitterTypes[0].particle.LifeR = 0.0f;
    emitterTypes[0].particle.BlurStep = 0.0f;
    emitterTypes[0].particle.OffX = 0.0f;
    emitterTypes[0].particle.OffY = 0.0f;
    emitterTypes[0].particle.OffZ = 0.0f;
    emitterTypes[0].particle.R0X = 0.0f;
    emitterTypes[0].particle.R0Y = 0.0f;
    emitterTypes[0].particle.R0Z = 0.0f;
    emitterTypes[0].particle.R1X = 0.0f;
    emitterTypes[0].particle.R1Y = 0.0f;
    emitterTypes[0].particle.R1Z = 0.0f;
    emitterTypes[0].particle.VelX = 0.0f;
    emitterTypes[0].particle.VelY = 0.0f;
    emitterTypes[0].particle.VelZ = 0.0f;
    emitterTypes[0].particle.R0VX = 150.0f;
    emitterTypes[0].particle.R0VY = 0.0f;
    emitterTypes[0].particle.R0VZ = 0.0f;
    emitterTypes[0].particle.R1VX = 0.0f;
    emitterTypes[0].particle.R1VY = 150.0f;
    emitterTypes[0].particle.R1VZ = 0.0f;
    emitterTypes[0].particle.R2VX = 0.0f;
    emitterTypes[0].particle.R2VY = 0.0f;
    emitterTypes[0].particle.R2VZ = 150.0f;
    emitterTypes[0].particle.ForceX = 0.0f;
    emitterTypes[0].particle.ForceY = 0.0f;
    emitterTypes[0].particle.ForceZ = 0.0f;
    emitterTypes[0].particle.StartColA = 1.0f;
    emitterTypes[0].particle.StartColR = 1.0f;
    emitterTypes[0].particle.StartColG = 1.0f;
    emitterTypes[0].particle.StartColB = 1.0f;
    emitterTypes[0].particle.EndColA = 1.0f;
    emitterTypes[0].particle.EndColR = 1.0f;
    emitterTypes[0].particle.EndColG = 1.0f;
    emitterTypes[0].particle.EndColB = 1.0f;
    emitterTypes[0].particle.R0A = 0.0f;
    emitterTypes[0].particle.R0R = 0.0f;
    emitterTypes[0].particle.R0G = 0.0f;
    emitterTypes[0].particle.R0B = 0.0f;
    emitterTypes[0].particle.R1A = 0.0f;
    emitterTypes[0].particle.R1R = 0.0f;
    emitterTypes[0].particle.R1G = 0.0f;
    emitterTypes[0].particle.R1B = 0.0f;
    emitterTypes[0].particle.BlendMode = 1;
    emitterTypes[0].particle.SizeFinal = 20.0f;
    emitterTypes[0].particle.TextureId = 5;
    emitterTypes[0].particle.NumFlipTextures = 1;
    emitterTypes[0].particle.FlipTextureRate = 20.0f;
    emitterTypes[0].velScale = 1.0f;
    emitterTypes[0].nrmScale = 0.0f;
    emitterTypes[0].nrmSpeedScale = 0.0f;
    emitterTypes[0].offX = 0.0f;
    emitterTypes[0].offY = 0.0f;
    emitterTypes[0].offZ = 0.0f;
    emitterTypes[0].dirX = 0.0f;
    emitterTypes[0].dirY = 0.0f;
    emitterTypes[0].dirZ = 0.0f;
    emitterTypes[0].minSpeed = 0.0f;
    emitterTypes[0].maxSpeed = 140.0f;
    emitterTypes[0].chance = 1.0f;
    emitterTypes[0].pulse = 1.0f;
    emitterTypes[0].pulseRate = 1.0f;
    emitterTypes[1].particle.NumParticles = 1;
    emitterTypes[1].particle.NumBlur = 0;
    emitterTypes[1].particle.Duration = -1.0f;
    emitterTypes[1].particle.Damp = 1.5f;
    emitterTypes[1].particle.Size = 70.0f;
    emitterTypes[1].particle.Life = 0.25f;
    emitterTypes[1].particle.SizeR = 50.0f;
    emitterTypes[1].particle.LifeR = 0.0f;
    emitterTypes[1].particle.BlurStep = 0.0f;
    emitterTypes[1].particle.OffX = 0.0f;
    emitterTypes[1].particle.OffY = 0.0f;
    emitterTypes[1].particle.OffZ = 0.0f;
    emitterTypes[1].particle.R0X = 10.0f;
    emitterTypes[1].particle.R0Y = 0.0f;
    emitterTypes[1].particle.R0Z = 0.0f;
    emitterTypes[1].particle.R1X = 0.0f;
    emitterTypes[1].particle.R1Y = 10.0f;
    emitterTypes[1].particle.R1Z = 0.0f;
    emitterTypes[1].particle.VelX = 0.0f;
    emitterTypes[1].particle.VelY = 0.0f;
    emitterTypes[1].particle.VelZ = 0.0f;
    emitterTypes[1].particle.R0VX = 100.0f;
    emitterTypes[1].particle.R0VY = 0.0f;
    emitterTypes[1].particle.R0VZ = 0.0f;
    emitterTypes[1].particle.R1VX = 0.0f;
    emitterTypes[1].particle.R1VY = 100.0f;
    emitterTypes[1].particle.R1VZ = 0.0f;
    emitterTypes[1].particle.R2VX = 0.0f;
    emitterTypes[1].particle.R2VY = 0.0f;
    emitterTypes[1].particle.R2VZ = 100.0f;
    emitterTypes[1].particle.ForceX = 0.0f;
    emitterTypes[1].particle.ForceY = 0.0f;
    emitterTypes[1].particle.ForceZ = 1690.0f;
    emitterTypes[1].particle.StartColA = 1.0f;
    emitterTypes[1].particle.StartColR = 1.0f;
    emitterTypes[1].particle.StartColG = 1.0f;
    emitterTypes[1].particle.StartColB = 1.0f;
    emitterTypes[1].particle.EndColA = 0.0f;
    emitterTypes[1].particle.EndColR = 1.0f;
    emitterTypes[1].particle.EndColG = 0.0f;
    emitterTypes[1].particle.EndColB = 0.0f;
    emitterTypes[1].particle.R0A = 0.0f;
    emitterTypes[1].particle.R0R = 0.0f;
    emitterTypes[1].particle.R0G = 0.0f;
    emitterTypes[1].particle.R0B = 0.0f;
    emitterTypes[1].particle.R1A = 0.0f;
    emitterTypes[1].particle.R1R = 0.0f;
    emitterTypes[1].particle.R1G = 0.0f;
    emitterTypes[1].particle.R1B = 0.0f;
    emitterTypes[1].particle.BlendMode = 0;
    emitterTypes[1].particle.SizeFinal = 0.0f;
    emitterTypes[1].particle.TextureId = 24;
    emitterTypes[1].particle.NumFlipTextures = 1;
    emitterTypes[1].particle.FlipTextureRate = 20.0f;
    emitterTypes[1].velScale = 1.0f;
    emitterTypes[1].nrmScale = 0.0f;
    emitterTypes[1].nrmSpeedScale = 0.0f;
    emitterTypes[1].offX = 3.0f;
    emitterTypes[1].offY = 0.0f;
    emitterTypes[1].offZ = 3.0f;
    emitterTypes[1].dirX = 0.0f;
    emitterTypes[1].dirY = 0.0f;
    emitterTypes[1].dirZ = 0.0f;
    emitterTypes[1].minSpeed = 0.0f;
    emitterTypes[1].maxSpeed = 140.0f;
    emitterTypes[1].chance = 1.0f;
    emitterTypes[1].pulse = 1.0f;
    emitterTypes[1].pulseRate = 1.0f;
    emitterTypes[2].particle.NumParticles = 1;
    emitterTypes[2].particle.NumBlur = 0;
    emitterTypes[2].particle.Duration = -1.0f;
    emitterTypes[2].particle.Damp = 1.0f;
    emitterTypes[2].particle.Size = 30.0f;
    emitterTypes[2].particle.Life = 0.16501f;
    emitterTypes[2].particle.SizeR = 0.0f;
    emitterTypes[2].particle.LifeR = 0.0f;
    emitterTypes[2].particle.BlurStep = 0.0f;
    emitterTypes[2].particle.OffX = 0.0f;
    emitterTypes[2].particle.OffY = 0.0f;
    emitterTypes[2].particle.OffZ = 0.0f;
    emitterTypes[2].particle.R0X = 0.0f;
    emitterTypes[2].particle.R0Y = 0.0f;
    emitterTypes[2].particle.R0Z = 0.0f;
    emitterTypes[2].particle.R1X = 0.0f;
    emitterTypes[2].particle.R1Y = 0.0f;
    emitterTypes[2].particle.R1Z = 0.0f;
    emitterTypes[2].particle.VelX = 0.0f;
    emitterTypes[2].particle.VelY = 0.0f;
    emitterTypes[2].particle.VelZ = 0.0f;
    emitterTypes[2].particle.R0VX = 50.0f;
    emitterTypes[2].particle.R0VY = 0.0f;
    emitterTypes[2].particle.R0VZ = 0.0f;
    emitterTypes[2].particle.R1VX = 0.0f;
    emitterTypes[2].particle.R1VY = 100.0f;
    emitterTypes[2].particle.R1VZ = 0.0f;
    emitterTypes[2].particle.R2VX = 0.0f;
    emitterTypes[2].particle.R2VY = 0.0f;
    emitterTypes[2].particle.R2VZ = 100.0f;
    emitterTypes[2].particle.ForceX = 0.0f;
    emitterTypes[2].particle.ForceY = 0.0f;
    emitterTypes[2].particle.ForceZ = 655.0f;
    emitterTypes[2].particle.StartColA = 1.0f;
    emitterTypes[2].particle.StartColR = 1.0f;
    emitterTypes[2].particle.StartColG = 1.0f;
    emitterTypes[2].particle.StartColB = 1.0f;
    emitterTypes[2].particle.EndColA = 0.0f;
    emitterTypes[2].particle.EndColR = 1.0f;
    emitterTypes[2].particle.EndColG = 0.0f;
    emitterTypes[2].particle.EndColB = 0.0f;
    emitterTypes[2].particle.R0A = 0.0f;
    emitterTypes[2].particle.R0R = 0.0f;
    emitterTypes[2].particle.R0G = 0.0f;
    emitterTypes[2].particle.R0B = 0.0f;
    emitterTypes[2].particle.R1A = 0.0f;
    emitterTypes[2].particle.R1R = 0.0f;
    emitterTypes[2].particle.R1G = 0.0f;
    emitterTypes[2].particle.R1B = 0.0f;
    emitterTypes[2].particle.BlendMode = 0;
    emitterTypes[2].particle.SizeFinal = 0.0f;
    emitterTypes[2].particle.TextureId = 24;
    emitterTypes[2].particle.NumFlipTextures = 1;
    emitterTypes[2].particle.FlipTextureRate = 20.0f;
    emitterTypes[2].velScale = 1.0f;
    emitterTypes[2].nrmScale = 0.0f;
    emitterTypes[2].nrmSpeedScale = 0.0f;
    emitterTypes[2].offX = 10.0f;
    emitterTypes[2].offY = 0.0f;
    emitterTypes[2].offZ = 0.0f;
    emitterTypes[2].dirX = 0.0f;
    emitterTypes[2].dirY = 0.0f;
    emitterTypes[2].dirZ = 0.0f;
    emitterTypes[2].minSpeed = 0.0f;
    emitterTypes[2].maxSpeed = 140.0f;
    emitterTypes[2].chance = 1.0f;
    emitterTypes[2].pulse = 1.0f;
    emitterTypes[2].pulseRate = 1.0f;
    emitterTypes[3].particle.NumParticles = 1;
    emitterTypes[3].particle.NumBlur = 0;
    emitterTypes[3].particle.Duration = -1.0f;
    emitterTypes[3].particle.Damp = 1.0f;
    emitterTypes[3].particle.Size = 55.55201f;
    emitterTypes[3].particle.Life = 0.1f;
    emitterTypes[3].particle.SizeR = 0.0f;
    emitterTypes[3].particle.LifeR = 0.0f;
    emitterTypes[3].particle.BlurStep = 0.0f;
    emitterTypes[3].particle.OffX = 0.0f;
    emitterTypes[3].particle.OffY = 0.0f;
    emitterTypes[3].particle.OffZ = 0.0f;
    emitterTypes[3].particle.R0X = 0.0f;
    emitterTypes[3].particle.R0Y = 0.0f;
    emitterTypes[3].particle.R0Z = 0.0f;
    emitterTypes[3].particle.R1X = 0.0f;
    emitterTypes[3].particle.R1Y = 0.0f;
    emitterTypes[3].particle.R1Z = 0.0f;
    emitterTypes[3].particle.VelX = 0.0f;
    emitterTypes[3].particle.VelY = 0.0f;
    emitterTypes[3].particle.VelZ = 0.0f;
    emitterTypes[3].particle.R0VX = 50.0f;
    emitterTypes[3].particle.R0VY = 0.0f;
    emitterTypes[3].particle.R0VZ = 0.0f;
    emitterTypes[3].particle.R1VX = 0.0f;
    emitterTypes[3].particle.R1VY = 500.0f;
    emitterTypes[3].particle.R1VZ = 0.0f;
    emitterTypes[3].particle.R2VX = 0.0f;
    emitterTypes[3].particle.R2VY = 0.0f;
    emitterTypes[3].particle.R2VZ = 500.0f;
    emitterTypes[3].particle.ForceX = 0.0f;
    emitterTypes[3].particle.ForceY = 0.0f;
    emitterTypes[3].particle.ForceZ = -200.0f;
    emitterTypes[3].particle.StartColA = 1.0f;
    emitterTypes[3].particle.StartColR = 1.0f;
    emitterTypes[3].particle.StartColG = 0.2f;
    emitterTypes[3].particle.StartColB = 0.2f;
    emitterTypes[3].particle.EndColA = 0.0f;
    emitterTypes[3].particle.EndColR = 1.0f;
    emitterTypes[3].particle.EndColG = 0.2f;
    emitterTypes[3].particle.EndColB = 0.2f;
    emitterTypes[3].particle.R0A = 0.0f;
    emitterTypes[3].particle.R0R = 0.0f;
    emitterTypes[3].particle.R0G = 0.0f;
    emitterTypes[3].particle.R0B = 0.0f;
    emitterTypes[3].particle.R1A = 0.0f;
    emitterTypes[3].particle.R1R = 0.0f;
    emitterTypes[3].particle.R1G = 0.0f;
    emitterTypes[3].particle.R1B = 0.0f;
    emitterTypes[3].particle.BlendMode = 0;
    emitterTypes[3].particle.SizeFinal = 0.0f;
    emitterTypes[3].particle.TextureId = 24;
    emitterTypes[3].particle.NumFlipTextures = 1;
    emitterTypes[3].particle.FlipTextureRate = 20.0f;
    emitterTypes[3].velScale = 1.0f;
    emitterTypes[3].nrmScale = 0.0f;
    emitterTypes[3].nrmSpeedScale = 0.0f;
    emitterTypes[3].offX = 10.0f;
    emitterTypes[3].offY = 0.0f;
    emitterTypes[3].offZ = 0.0f;
    emitterTypes[3].dirX = 0.0f;
    emitterTypes[3].dirY = 0.0f;
    emitterTypes[3].dirZ = 0.0f;
    emitterTypes[3].minSpeed = 0.0f;
    emitterTypes[3].maxSpeed = 140.0f;
    emitterTypes[3].chance = 1.0f;
    emitterTypes[3].pulse = 1.0f;
    emitterTypes[3].pulseRate = 1.0f;
    emitterTypes[4].particle.NumParticles = 2;
    emitterTypes[4].particle.NumBlur = 0;
    emitterTypes[4].particle.Duration = -1.0f;
    emitterTypes[4].particle.Damp = 1.0f;
    emitterTypes[4].particle.Size = 100.0f;
    emitterTypes[4].particle.Life = 0.4f;
    emitterTypes[4].particle.SizeR = 0.0f;
    emitterTypes[4].particle.LifeR = 0.0f;
    emitterTypes[4].particle.BlurStep = 0.0f;
    emitterTypes[4].particle.OffX = 0.0f;
    emitterTypes[4].particle.OffY = 0.0f;
    emitterTypes[4].particle.OffZ = 0.0f;
    emitterTypes[4].particle.R0X = 0.0f;
    emitterTypes[4].particle.R0Y = 0.0f;
    emitterTypes[4].particle.R0Z = 0.0f;
    emitterTypes[4].particle.R1X = 0.0f;
    emitterTypes[4].particle.R1Y = 0.0f;
    emitterTypes[4].particle.R1Z = 0.0f;
    emitterTypes[4].particle.VelX = 0.0f;
    emitterTypes[4].particle.VelY = 0.0f;
    emitterTypes[4].particle.VelZ = 0.0f;
    emitterTypes[4].particle.R0VX = 100.0f;
    emitterTypes[4].particle.R0VY = 0.0f;
    emitterTypes[4].particle.R0VZ = 0.0f;
    emitterTypes[4].particle.R1VX = 0.0f;
    emitterTypes[4].particle.R1VY = 100.0f;
    emitterTypes[4].particle.R1VZ = 0.0f;
    emitterTypes[4].particle.R2VX = 0.0f;
    emitterTypes[4].particle.R2VY = 0.0f;
    emitterTypes[4].particle.R2VZ = 100.0f;
    emitterTypes[4].particle.ForceX = 0.0f;
    emitterTypes[4].particle.ForceY = 0.0f;
    emitterTypes[4].particle.ForceZ = 500.0f;
    emitterTypes[4].particle.StartColA = 1.0f;
    emitterTypes[4].particle.StartColR = 1.0f;
    emitterTypes[4].particle.StartColG = 1.0f;
    emitterTypes[4].particle.StartColB = 1.0f;
    emitterTypes[4].particle.EndColA = 0.0f;
    emitterTypes[4].particle.EndColR = 1.0f;
    emitterTypes[4].particle.EndColG = 0.0f;
    emitterTypes[4].particle.EndColB = 0.0f;
    emitterTypes[4].particle.R0A = 0.0f;
    emitterTypes[4].particle.R0R = 0.0f;
    emitterTypes[4].particle.R0G = 0.0f;
    emitterTypes[4].particle.R0B = 0.0f;
    emitterTypes[4].particle.R1A = 0.0f;
    emitterTypes[4].particle.R1R = 0.0f;
    emitterTypes[4].particle.R1G = 0.0f;
    emitterTypes[4].particle.R1B = 0.0f;
    emitterTypes[4].particle.BlendMode = 0;
    emitterTypes[4].particle.SizeFinal = 40.0f;
    emitterTypes[4].particle.TextureId = 24;
    emitterTypes[4].particle.NumFlipTextures = 1;
    emitterTypes[4].particle.FlipTextureRate = 20.0f;
    emitterTypes[4].velScale = 1.25f;
    emitterTypes[4].nrmScale = 0.0f;
    emitterTypes[4].nrmSpeedScale = 0.0f;
    emitterTypes[4].offX = 0.0f;
    emitterTypes[4].offY = 8.0f;
    emitterTypes[4].offZ = 0.0f;
    emitterTypes[4].dirX = 0.0f;
    emitterTypes[4].dirY = 0.0f;
    emitterTypes[4].dirZ = 0.0f;
    emitterTypes[4].minSpeed = 0.0f;
    emitterTypes[4].maxSpeed = 140.0f;
    emitterTypes[4].chance = 1.0f;
    emitterTypes[4].pulse = 1.0f;
    emitterTypes[4].pulseRate = 1.0f;
    emitterTypes[5].particle.NumParticles = 1;
    emitterTypes[5].particle.NumBlur = 0;
    emitterTypes[5].particle.Duration = -1.0f;
    emitterTypes[5].particle.Damp = 1.5f;
    emitterTypes[5].particle.Size = 10.0f;
    emitterTypes[5].particle.Life = 0.5f;
    emitterTypes[5].particle.SizeR = 0.0f;
    emitterTypes[5].particle.LifeR = 0.0f;
    emitterTypes[5].particle.BlurStep = 0.0f;
    emitterTypes[5].particle.OffX = 0.0f;
    emitterTypes[5].particle.OffY = 0.0f;
    emitterTypes[5].particle.OffZ = 0.0f;
    emitterTypes[5].particle.R0X = 0.0f;
    emitterTypes[5].particle.R0Y = 0.0f;
    emitterTypes[5].particle.R0Z = 0.0f;
    emitterTypes[5].particle.R1X = 0.0f;
    emitterTypes[5].particle.R1Y = 0.0f;
    emitterTypes[5].particle.R1Z = 0.0f;
    emitterTypes[5].particle.VelX = 0.0f;
    emitterTypes[5].particle.VelY = 0.0f;
    emitterTypes[5].particle.VelZ = 0.0f;
    emitterTypes[5].particle.R0VX = 40.0f;
    emitterTypes[5].particle.R0VY = 0.0f;
    emitterTypes[5].particle.R0VZ = 0.0f;
    emitterTypes[5].particle.R1VX = 0.0f;
    emitterTypes[5].particle.R1VY = 40.0f;
    emitterTypes[5].particle.R1VZ = 0.0f;
    emitterTypes[5].particle.R2VX = 0.0f;
    emitterTypes[5].particle.R2VY = 0.0f;
    emitterTypes[5].particle.R2VZ = 40.0f;
    emitterTypes[5].particle.ForceX = 0.0f;
    emitterTypes[5].particle.ForceY = 0.0f;
    emitterTypes[5].particle.ForceZ = 500.0f;
    emitterTypes[5].particle.StartColA = 0.999f;
    emitterTypes[5].particle.StartColR = 0.3995f;
    emitterTypes[5].particle.StartColG = 0.4f;
    emitterTypes[5].particle.StartColB = 0.4f;
    emitterTypes[5].particle.EndColA = 0.0f;
    emitterTypes[5].particle.EndColR = 0.09875f;
    emitterTypes[5].particle.EndColG = 0.115f;
    emitterTypes[5].particle.EndColB = 0.1075f;
    emitterTypes[5].particle.R0A = 0.0f;
    emitterTypes[5].particle.R0R = 0.0f;
    emitterTypes[5].particle.R0G = 0.0f;
    emitterTypes[5].particle.R0B = 0.0f;
    emitterTypes[5].particle.R1A = 0.0f;
    emitterTypes[5].particle.R1R = 0.0f;
    emitterTypes[5].particle.R1G = 0.0f;
    emitterTypes[5].particle.R1B = 0.0f;
    emitterTypes[5].particle.BlendMode = 1;
    emitterTypes[5].particle.SizeFinal = 120.0f;
    emitterTypes[5].particle.TextureId = 25;
    emitterTypes[5].particle.NumFlipTextures = 1;
    emitterTypes[5].particle.FlipTextureRate = 20.0f;
    emitterTypes[5].velScale = 0.8f;
    emitterTypes[5].nrmScale = 0.0f;
    emitterTypes[5].nrmSpeedScale = 0.0f;
    emitterTypes[5].offX = 0.0f;
    emitterTypes[5].offY = 7.0f;
    emitterTypes[5].offZ = 0.0f;
    emitterTypes[5].dirX = 0.0f;
    emitterTypes[5].dirY = 0.0f;
    emitterTypes[5].dirZ = 0.0f;
    emitterTypes[5].minSpeed = 0.0f;
    emitterTypes[5].maxSpeed = 140.0f;
    emitterTypes[5].chance = 1.0f;
    emitterTypes[5].pulse = 1.0f;
    emitterTypes[5].pulseRate = 1.0f;
    emitterTypes[6].particle.NumParticles = 2;
    emitterTypes[6].particle.NumBlur = 0;
    emitterTypes[6].particle.Duration = -1.0f;
    emitterTypes[6].particle.Damp = 1.0f;
    emitterTypes[6].particle.Size = 24.0f;
    emitterTypes[6].particle.Life = 0.1f;
    emitterTypes[6].particle.SizeR = 6.0f;
    emitterTypes[6].particle.LifeR = 0.1f;
    emitterTypes[6].particle.BlurStep = 0.09f;
    emitterTypes[6].particle.OffX = 0.0f;
    emitterTypes[6].particle.OffY = 0.0f;
    emitterTypes[6].particle.OffZ = 0.0f;
    emitterTypes[6].particle.R0X = 0.0f;
    emitterTypes[6].particle.R0Y = 0.0f;
    emitterTypes[6].particle.R0Z = 0.0f;
    emitterTypes[6].particle.R1X = 0.0f;
    emitterTypes[6].particle.R1Y = 0.0f;
    emitterTypes[6].particle.R1Z = 0.0f;
    emitterTypes[6].particle.VelX = 0.0f;
    emitterTypes[6].particle.VelY = 0.0f;
    emitterTypes[6].particle.VelZ = 0.0f;
    emitterTypes[6].particle.R0VX = 0.0f;
    emitterTypes[6].particle.R0VY = 0.0f;
    emitterTypes[6].particle.R0VZ = 0.0f;
    emitterTypes[6].particle.R1VX = 0.0f;
    emitterTypes[6].particle.R1VY = 0.0f;
    emitterTypes[6].particle.R1VZ = 0.0f;
    emitterTypes[6].particle.R2VX = 0.0f;
    emitterTypes[6].particle.R2VY = 0.0f;
    emitterTypes[6].particle.R2VZ = 0.0f;
    emitterTypes[6].particle.ForceX = 0.0f;
    emitterTypes[6].particle.ForceY = 0.0f;
    emitterTypes[6].particle.ForceZ = 0.0f;
    emitterTypes[6].particle.StartColA = 1.0f;
    emitterTypes[6].particle.StartColR = 0.045f;
    emitterTypes[6].particle.StartColG = 0.00875f;
    emitterTypes[6].particle.StartColB = 1.0f;
    emitterTypes[6].particle.EndColA = 0.0f;
    emitterTypes[6].particle.EndColR = 1.0f;
    emitterTypes[6].particle.EndColG = 0.96675f;
    emitterTypes[6].particle.EndColB = 1.0f;
    emitterTypes[6].particle.R0A = 0.5f;
    emitterTypes[6].particle.R0R = 0.0f;
    emitterTypes[6].particle.R0G = 0.0f;
    emitterTypes[6].particle.R0B = 0.0f;
    emitterTypes[6].particle.R1A = 0.0f;
    emitterTypes[6].particle.R1R = 0.0f;
    emitterTypes[6].particle.R1G = 0.0f;
    emitterTypes[6].particle.R1B = 0.0f;
    emitterTypes[6].particle.BlendMode = 0;
    emitterTypes[6].particle.SizeFinal = 0.0f;
    emitterTypes[6].particle.TextureId = 5;
    emitterTypes[6].particle.NumFlipTextures = 1;
    emitterTypes[6].particle.FlipTextureRate = 20.0f;
    emitterTypes[6].velScale = 1.2f;
    emitterTypes[6].nrmScale = 0.0f;
    emitterTypes[6].nrmSpeedScale = 0.0f;
    emitterTypes[6].offX = -21.5f;
    emitterTypes[6].offY = -13.75f;
    emitterTypes[6].offZ = -21.5f;
    emitterTypes[6].dirX = -372.75f;
    emitterTypes[6].dirY = 0.0f;
    emitterTypes[6].dirZ = -3.0f;
    emitterTypes[6].minSpeed = 0.0f;
    emitterTypes[6].maxSpeed = 140.0f;
    emitterTypes[6].chance = 1.0f;
    emitterTypes[6].pulse = 1.0f;
    emitterTypes[6].pulseRate = 0.0f;
    emitterTypes[7].particle.NumParticles = 2;
    emitterTypes[7].particle.NumBlur = 0;
    emitterTypes[7].particle.Duration = -1.0f;
    emitterTypes[7].particle.Damp = 1.0f;
    emitterTypes[7].particle.Size = 24.0f;
    emitterTypes[7].particle.Life = 0.1f;
    emitterTypes[7].particle.SizeR = 6.0f;
    emitterTypes[7].particle.LifeR = 0.1f;
    emitterTypes[7].particle.BlurStep = 0.09f;
    emitterTypes[7].particle.OffX = 0.0f;
    emitterTypes[7].particle.OffY = 0.0f;
    emitterTypes[7].particle.OffZ = 0.0f;
    emitterTypes[7].particle.R0X = 0.0f;
    emitterTypes[7].particle.R0Y = 0.0f;
    emitterTypes[7].particle.R0Z = 0.0f;
    emitterTypes[7].particle.R1X = 0.0f;
    emitterTypes[7].particle.R1Y = 0.0f;
    emitterTypes[7].particle.R1Z = 0.0f;
    emitterTypes[7].particle.VelX = 0.0f;
    emitterTypes[7].particle.VelY = 0.0f;
    emitterTypes[7].particle.VelZ = 0.0f;
    emitterTypes[7].particle.R0VX = 0.0f;
    emitterTypes[7].particle.R0VY = 0.0f;
    emitterTypes[7].particle.R0VZ = 0.0f;
    emitterTypes[7].particle.R1VX = 0.0f;
    emitterTypes[7].particle.R1VY = 0.0f;
    emitterTypes[7].particle.R1VZ = 0.0f;
    emitterTypes[7].particle.R2VX = 0.0f;
    emitterTypes[7].particle.R2VY = 0.0f;
    emitterTypes[7].particle.R2VZ = 0.0f;
    emitterTypes[7].particle.ForceX = 0.0f;
    emitterTypes[7].particle.ForceY = 0.0f;
    emitterTypes[7].particle.ForceZ = 0.0f;
    emitterTypes[7].particle.StartColA = 1.0f;
    emitterTypes[7].particle.StartColR = 0.045f;
    emitterTypes[7].particle.StartColG = 0.00875f;
    emitterTypes[7].particle.StartColB = 1.0f;
    emitterTypes[7].particle.EndColA = 0.0f;
    emitterTypes[7].particle.EndColR = 1.0f;
    emitterTypes[7].particle.EndColG = 0.96675f;
    emitterTypes[7].particle.EndColB = 1.0f;
    emitterTypes[7].particle.R0A = 0.5f;
    emitterTypes[7].particle.R0R = 0.0f;
    emitterTypes[7].particle.R0G = 0.0f;
    emitterTypes[7].particle.R0B = 0.0f;
    emitterTypes[7].particle.R1A = 0.0f;
    emitterTypes[7].particle.R1R = 0.0f;
    emitterTypes[7].particle.R1G = 0.0f;
    emitterTypes[7].particle.R1B = 0.0f;
    emitterTypes[7].particle.BlendMode = 0;
    emitterTypes[7].particle.SizeFinal = 0.0f;
    emitterTypes[7].particle.TextureId = 5;
    emitterTypes[7].particle.NumFlipTextures = 1;
    emitterTypes[7].particle.FlipTextureRate = 20.0f;
    emitterTypes[7].velScale = 1.2f;
    emitterTypes[7].nrmScale = 0.0f;
    emitterTypes[7].nrmSpeedScale = 0.0f;
    emitterTypes[7].offX = -21.5f;
    emitterTypes[7].offY = 16.25f;
    emitterTypes[7].offZ = -21.5f;
    emitterTypes[7].dirX = -372.75f;
    emitterTypes[7].dirY = 0.0f;
    emitterTypes[7].dirZ = -3.0f;
    emitterTypes[7].minSpeed = 0.0f;
    emitterTypes[7].maxSpeed = 140.0f;
    emitterTypes[7].chance = 1.0f;
    emitterTypes[7].pulse = 1.0f;
    emitterTypes[7].pulseRate = 54.5f;
    emitterTypes[8].particle.NumParticles = 3;
    emitterTypes[8].particle.NumBlur = 0;
    emitterTypes[8].particle.Duration = -1.0f;
    emitterTypes[8].particle.Damp = 1.0f;
    emitterTypes[8].particle.Size = 6.97601f;
    emitterTypes[8].particle.Life = 0.1f;
    emitterTypes[8].particle.SizeR = 6.208f;
    emitterTypes[8].particle.LifeR = 0.1f;
    emitterTypes[8].particle.BlurStep = 0.01f;
    emitterTypes[8].particle.OffX = 0.0f;
    emitterTypes[8].particle.OffY = 0.0f;
    emitterTypes[8].particle.OffZ = 0.0f;
    emitterTypes[8].particle.R0X = 6.0f;
    emitterTypes[8].particle.R0Y = 0.0f;
    emitterTypes[8].particle.R0Z = 0.0f;
    emitterTypes[8].particle.R1X = 0.0f;
    emitterTypes[8].particle.R1Y = 6.0f;
    emitterTypes[8].particle.R1Z = 0.0f;
    emitterTypes[8].particle.VelX = 0.0f;
    emitterTypes[8].particle.VelY = 0.0f;
    emitterTypes[8].particle.VelZ = 0.0f;
    emitterTypes[8].particle.R0VX = 0.0f;
    emitterTypes[8].particle.R0VY = 0.0f;
    emitterTypes[8].particle.R0VZ = 0.0f;
    emitterTypes[8].particle.R1VX = 87.5f;
    emitterTypes[8].particle.R1VY = 0.0f;
    emitterTypes[8].particle.R1VZ = 0.0f;
    emitterTypes[8].particle.R2VX = 0.0f;
    emitterTypes[8].particle.R2VY = 270.0f;
    emitterTypes[8].particle.R2VZ = 0.0f;
    emitterTypes[8].particle.ForceX = 0.0f;
    emitterTypes[8].particle.ForceY = 0.0f;
    emitterTypes[8].particle.ForceZ = 0.0f;
    emitterTypes[8].particle.StartColA = 0.92425f;
    emitterTypes[8].particle.StartColR = 1.0f;
    emitterTypes[8].particle.StartColG = 1.0f;
    emitterTypes[8].particle.StartColB = 0.42425f;
    emitterTypes[8].particle.EndColA = 0.0f;
    emitterTypes[8].particle.EndColR = 0.93575f;
    emitterTypes[8].particle.EndColG = 0.0f;
    emitterTypes[8].particle.EndColB = 0.0f;
    emitterTypes[8].particle.R0A = 0.0f;
    emitterTypes[8].particle.R0R = 0.115f;
    emitterTypes[8].particle.R0G = 0.0f;
    emitterTypes[8].particle.R0B = 0.0f;
    emitterTypes[8].particle.R1A = 0.0f;
    emitterTypes[8].particle.R1R = 0.0f;
    emitterTypes[8].particle.R1G = 0.0f;
    emitterTypes[8].particle.R1B = 0.0f;
    emitterTypes[8].particle.BlendMode = 0;
    emitterTypes[8].particle.SizeFinal = 20.6f;
    emitterTypes[8].particle.TextureId = 5;
    emitterTypes[8].particle.NumFlipTextures = 1;
    emitterTypes[8].particle.FlipTextureRate = 20.0f;
    emitterTypes[8].velScale = 1.2f;
    emitterTypes[8].nrmScale = 0.0f;
    emitterTypes[8].nrmSpeedScale = 0.0f;
    emitterTypes[8].offX = -39.5f;
    emitterTypes[8].offY = 0.0f;
    emitterTypes[8].offZ = -21.5f;
    emitterTypes[8].dirX = -394.25f;
    emitterTypes[8].dirY = 0.0f;
    emitterTypes[8].dirZ = 0.0f;
    emitterTypes[8].minSpeed = 0.0f;
    emitterTypes[8].maxSpeed = 110.0f;
    emitterTypes[8].chance = 1.0f;
    emitterTypes[8].pulse = 1.0f;
    emitterTypes[8].pulseRate = 1.0f;
    emitterTypes[9].particle.NumParticles = 8;
    emitterTypes[9].particle.NumBlur = 0;
    emitterTypes[9].particle.Duration = -1.0f;
    emitterTypes[9].particle.Damp = 1.0f;
    emitterTypes[9].particle.Size = 6.97601f;
    emitterTypes[9].particle.Life = 0.2f;
    emitterTypes[9].particle.SizeR = 6.208f;
    emitterTypes[9].particle.LifeR = 0.2f;
    emitterTypes[9].particle.BlurStep = 0.01f;
    emitterTypes[9].particle.OffX = 0.0f;
    emitterTypes[9].particle.OffY = 0.0f;
    emitterTypes[9].particle.OffZ = 0.0f;
    emitterTypes[9].particle.R0X = 6.0f;
    emitterTypes[9].particle.R0Y = 0.0f;
    emitterTypes[9].particle.R0Z = 0.0f;
    emitterTypes[9].particle.R1X = 0.0f;
    emitterTypes[9].particle.R1Y = 6.0f;
    emitterTypes[9].particle.R1Z = 0.0f;
    emitterTypes[9].particle.VelX = 0.0f;
    emitterTypes[9].particle.VelY = 0.0f;
    emitterTypes[9].particle.VelZ = 0.0f;
    emitterTypes[9].particle.R0VX = 0.0f;
    emitterTypes[9].particle.R0VY = 0.0f;
    emitterTypes[9].particle.R0VZ = 0.0f;
    emitterTypes[9].particle.R1VX = 87.5f;
    emitterTypes[9].particle.R1VY = 0.0f;
    emitterTypes[9].particle.R1VZ = 0.0f;
    emitterTypes[9].particle.R2VX = 0.0f;
    emitterTypes[9].particle.R2VY = 270.0f;
    emitterTypes[9].particle.R2VZ = 0.0f;
    emitterTypes[9].particle.ForceX = 0.0f;
    emitterTypes[9].particle.ForceY = 0.0f;
    emitterTypes[9].particle.ForceZ = 0.0f;
    emitterTypes[9].particle.StartColA = 0.92425f;
    emitterTypes[9].particle.StartColR = 1.0f;
    emitterTypes[9].particle.StartColG = 1.0f;
    emitterTypes[9].particle.StartColB = 0.42425f;
    emitterTypes[9].particle.EndColA = 0.0f;
    emitterTypes[9].particle.EndColR = 0.93575f;
    emitterTypes[9].particle.EndColG = 0.0f;
    emitterTypes[9].particle.EndColB = 0.0f;
    emitterTypes[9].particle.R0A = 0.0f;
    emitterTypes[9].particle.R0R = 0.115f;
    emitterTypes[9].particle.R0G = 0.0f;
    emitterTypes[9].particle.R0B = 0.0f;
    emitterTypes[9].particle.R1A = 0.0f;
    emitterTypes[9].particle.R1R = 0.0f;
    emitterTypes[9].particle.R1G = 0.0f;
    emitterTypes[9].particle.R1B = 0.0f;
    emitterTypes[9].particle.BlendMode = 0;
    emitterTypes[9].particle.SizeFinal = 20.6f;
    emitterTypes[9].particle.TextureId = 5;
    emitterTypes[9].particle.NumFlipTextures = 1;
    emitterTypes[9].particle.FlipTextureRate = 20.0f;
    emitterTypes[9].velScale = 1.2f;
    emitterTypes[9].nrmScale = 0.0f;
    emitterTypes[9].nrmSpeedScale = 0.0f;
    emitterTypes[9].offX = -39.5f;
    emitterTypes[9].offY = 0.0f;
    emitterTypes[9].offZ = -21.5f;
    emitterTypes[9].dirX = -394.25f;
    emitterTypes[9].dirY = 0.0f;
    emitterTypes[9].dirZ = 0.0f;
    emitterTypes[9].minSpeed = 110.0f;
    emitterTypes[9].maxSpeed = 140.0f;
    emitterTypes[9].chance = 1.0f;
    emitterTypes[9].pulse = 1.0f;
    emitterTypes[9].pulseRate = 1.0f;
}
#endif

//100%
INCLUDE_ASM("visualfx/emittertypes0", func_002F8FF8__FPv);
#ifdef SKIP_ASM
/**
 * Does nothing.
 *
 * cAttachedEmitterFX::freeEmitterTypes calls it, with func_002FA5F8__FPv, before freeing the attached-emitter type
 * table cAttachedEmitterFX::mEmitterDataArray.
 */
void func_002F8FF8(void* self)
{
}
#endif

//100%
INCLUDE_ASM("visualfx/emittertypes0", func_002F9000);
#ifdef SKIP_ASM
/**
 * Returns @p self unchanged.
 *
 * The definition is variadic, so it first spills the argument registers. Nothing in the retail code references it.
 *
 * @return @p self
 */
extern "C" void* func_002F9000(void* self, ...)
{
    return self;
}
#endif

//100%
INCLUDE_ASM("visualfx/emittertypes0", func_002F9040);
#ifdef SKIP_ASM
CFM_SAV_DECLARE(emitters0to9)


/**
 * Runs the static constructors of a second copy of the visual-effects colour presets (cfm_sav_*).
 *
 * Acts only for @p priority DEFAULT_INIT_PRIORITY with @p initialize set: builds the 56 (a, r, g, b) colours, the same
 * presets func_002F6B88 writes to cfm_sav_* onward. func_002F9818__FPv calls it.
 *
 * @param initialize  nonzero to construct; 0 does nothing
 * @param priority  the init priority; only DEFAULT_INIT_PRIORITY does anything
 */
extern "C" void func_002F9040(int initialize, int priority)
{
    if (priority == DEFAULT_INIT_PRIORITY && initialize != 0) {
        CFM_SAV_CONSTRUCT(emitters0to9);
    }
}
#endif


//99.38%
INCLUDE_ASM("visualfx/emittertypes0", func_002F9818__FPv);
#ifdef SKIP_ASM
/**
 * Runs func_002F9040(1, 0xFFFF): a global constructor listed in the constructor table.
 */
void func_002F9818(void* self)
{
    func_002F9040(1, 0xffff);
}
#endif
