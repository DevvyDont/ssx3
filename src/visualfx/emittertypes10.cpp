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
INCLUDE_ASM("visualfx/emittertypes10", fillEmitterTypes10To19__18cAttachedEmitterFX);
#ifdef SKIP_ASM
/**
 * Fills attached-emitter types 10 to 19 of the table cAttachedEmitterFX::mEmitterDataArray (tAttachedEmitterTypeData
 * records).
 *
 * cAttachedEmitterFX::loadEmitterTypes calls it right after cAttachedEmitterFX::fillEmitterTypes0To9 (types 0 to 9).
 */
void cAttachedEmitterFX::fillEmitterTypes10To19()
{
    tAttachedEmitterTypeData* emitterTypes = cAttachedEmitterFX::mEmitterDataArray;
    emitterTypes[10].particle.NumParticles = 5;
    emitterTypes[10].particle.NumBlur = 0;
    emitterTypes[10].particle.Duration = -1.0f;
    emitterTypes[10].particle.Damp = 0.8f;
    emitterTypes[10].particle.Size = 5.0f;
    emitterTypes[10].particle.Life = 0.25f;
    emitterTypes[10].particle.SizeR = 0.0f;
    emitterTypes[10].particle.LifeR = 0.1f;
    emitterTypes[10].particle.BlurStep = 0.0f;
    emitterTypes[10].particle.OffX = 0.0f;
    emitterTypes[10].particle.OffY = 0.0f;
    emitterTypes[10].particle.OffZ = 0.0f;
    emitterTypes[10].particle.R0X = 0.0f;
    emitterTypes[10].particle.R0Y = 0.0f;
    emitterTypes[10].particle.R0Z = 0.0f;
    emitterTypes[10].particle.R1X = 0.0f;
    emitterTypes[10].particle.R1Y = 0.0f;
    emitterTypes[10].particle.R1Z = 0.0f;
    emitterTypes[10].particle.VelX = 0.0f;
    emitterTypes[10].particle.VelY = 0.0f;
    emitterTypes[10].particle.VelZ = 0.0f;
    emitterTypes[10].particle.R0VX = 400.0f;
    emitterTypes[10].particle.R0VY = 0.0f;
    emitterTypes[10].particle.R0VZ = 0.0f;
    emitterTypes[10].particle.R1VX = 0.0f;
    emitterTypes[10].particle.R1VY = 400.0f;
    emitterTypes[10].particle.R1VZ = 0.0f;
    emitterTypes[10].particle.R2VX = 0.0f;
    emitterTypes[10].particle.R2VY = 0.0f;
    emitterTypes[10].particle.R2VZ = 400.0f;
    emitterTypes[10].particle.ForceX = 0.0f;
    emitterTypes[10].particle.ForceY = 0.0f;
    emitterTypes[10].particle.ForceZ = -185.0f;
    emitterTypes[10].particle.StartColA = 1.0f;
    emitterTypes[10].particle.StartColR = 1.0f;
    emitterTypes[10].particle.StartColG = 0.391f;
    emitterTypes[10].particle.StartColB = 0.059f;
    emitterTypes[10].particle.EndColA = 0.0f;
    emitterTypes[10].particle.EndColR = 1.0f;
    emitterTypes[10].particle.EndColG = 0.97275f;
    emitterTypes[10].particle.EndColB = 0.0f;
    emitterTypes[10].particle.R0A = 0.0f;
    emitterTypes[10].particle.R0R = 0.0f;
    emitterTypes[10].particle.R0G = 0.0f;
    emitterTypes[10].particle.R0B = 0.0f;
    emitterTypes[10].particle.R1A = 0.0f;
    emitterTypes[10].particle.R1R = 0.3515f;
    emitterTypes[10].particle.R1G = 0.0f;
    emitterTypes[10].particle.R1B = 0.0f;
    emitterTypes[10].particle.BlendMode = 0;
    emitterTypes[10].particle.SizeFinal = 0.0f;
    emitterTypes[10].particle.TextureId = 41;
    emitterTypes[10].particle.NumFlipTextures = 1;
    emitterTypes[10].particle.FlipTextureRate = 20.0f;
    emitterTypes[10].velScale = 1.2f;
    emitterTypes[10].nrmScale = 0.0f;
    emitterTypes[10].nrmSpeedScale = 0.0f;
    emitterTypes[10].offX = 16.25f;
    emitterTypes[10].offY = 3.0f;
    emitterTypes[10].offZ = 18.0f;
    emitterTypes[10].dirX = 0.0f;
    emitterTypes[10].dirY = 0.0f;
    emitterTypes[10].dirZ = 0.0f;
    emitterTypes[10].minSpeed = 0.0f;
    emitterTypes[10].maxSpeed = 140.0f;
    emitterTypes[10].chance = 1.0f;
    emitterTypes[10].pulse = 0.45f;
    emitterTypes[10].pulseRate = 0.7f;
    emitterTypes[11].particle.NumParticles = 10;
    emitterTypes[11].particle.NumBlur = 0;
    emitterTypes[11].particle.Duration = -1.0f;
    emitterTypes[11].particle.Damp = 1.0f;
    emitterTypes[11].particle.Size = 4.0f;
    emitterTypes[11].particle.Life = 1.2f;
    emitterTypes[11].particle.SizeR = 5.0f;
    emitterTypes[11].particle.LifeR = 2.0f;
    emitterTypes[11].particle.BlurStep = 0.0f;
    emitterTypes[11].particle.OffX = 0.0f;
    emitterTypes[11].particle.OffY = 0.0f;
    emitterTypes[11].particle.OffZ = 0.0f;
    emitterTypes[11].particle.R0X = 17.75f;
    emitterTypes[11].particle.R0Y = 0.0f;
    emitterTypes[11].particle.R0Z = 0.0f;
    emitterTypes[11].particle.R1X = 0.0f;
    emitterTypes[11].particle.R1Y = 17.75f;
    emitterTypes[11].particle.R1Z = 0.0f;
    emitterTypes[11].particle.VelX = 0.0f;
    emitterTypes[11].particle.VelY = 0.0f;
    emitterTypes[11].particle.VelZ = 0.0f;
    emitterTypes[11].particle.R0VX = 75.0f;
    emitterTypes[11].particle.R0VY = 0.0f;
    emitterTypes[11].particle.R0VZ = 0.0f;
    emitterTypes[11].particle.R1VX = 0.0f;
    emitterTypes[11].particle.R1VY = 75.0f;
    emitterTypes[11].particle.R1VZ = 0.0f;
    emitterTypes[11].particle.R2VX = 0.0f;
    emitterTypes[11].particle.R2VY = 0.0f;
    emitterTypes[11].particle.R2VZ = 120.0f;
    emitterTypes[11].particle.ForceX = 0.0f;
    emitterTypes[11].particle.ForceY = 0.0f;
    emitterTypes[11].particle.ForceZ = 10.0f;
    emitterTypes[11].particle.StartColA = 0.56375f;
    emitterTypes[11].particle.StartColR = 0.76525f;
    emitterTypes[11].particle.StartColG = 0.75725f;
    emitterTypes[11].particle.StartColB = 0.7755f;
    emitterTypes[11].particle.EndColA = 0.0f;
    emitterTypes[11].particle.EndColR = 1.0f;
    emitterTypes[11].particle.EndColG = 1.0f;
    emitterTypes[11].particle.EndColB = 1.0f;
    emitterTypes[11].particle.R0A = 0.0f;
    emitterTypes[11].particle.R0R = 0.02975f;
    emitterTypes[11].particle.R0G = 0.02975f;
    emitterTypes[11].particle.R0B = 0.0f;
    emitterTypes[11].particle.R1A = 0.0f;
    emitterTypes[11].particle.R1R = 0.4395f;
    emitterTypes[11].particle.R1G = 0.43625f;
    emitterTypes[11].particle.R1B = 0.4485f;
    emitterTypes[11].particle.BlendMode = 1;
    emitterTypes[11].particle.SizeFinal = 70.0f;
    emitterTypes[11].particle.TextureId = 5;
    emitterTypes[11].particle.NumFlipTextures = 1;
    emitterTypes[11].particle.FlipTextureRate = 20.0f;
    emitterTypes[11].velScale = 1.1f;
    emitterTypes[11].nrmScale = 0.0f;
    emitterTypes[11].nrmSpeedScale = 0.0f;
    emitterTypes[11].offX = 75.0f;
    emitterTypes[11].offY = 0.0f;
    emitterTypes[11].offZ = -60.0f;
    emitterTypes[11].dirX = 172.5f;
    emitterTypes[11].dirY = 0.0f;
    emitterTypes[11].dirZ = -223.0f;
    emitterTypes[11].minSpeed = 0.0f;
    emitterTypes[11].maxSpeed = 55.0f;
    emitterTypes[11].chance = 1.0f;
    emitterTypes[11].pulse = 0.42f;
    emitterTypes[11].pulseRate = 0.2f;
    emitterTypes[12].particle.NumParticles = 8;
    emitterTypes[12].particle.NumBlur = 4;
    emitterTypes[12].particle.Duration = -1.0f;
    emitterTypes[12].particle.Damp = 1.0f;
    emitterTypes[12].particle.Size = 1e-05f;
    emitterTypes[12].particle.Life = 0.01f;
    emitterTypes[12].particle.SizeR = 10.112f;
    emitterTypes[12].particle.LifeR = 0.0f;
    emitterTypes[12].particle.BlurStep = 0.001f;
    emitterTypes[12].particle.OffX = 0.0f;
    emitterTypes[12].particle.OffY = 0.0f;
    emitterTypes[12].particle.OffZ = 0.0f;
    emitterTypes[12].particle.R0X = 0.0f;
    emitterTypes[12].particle.R0Y = 0.0f;
    emitterTypes[12].particle.R0Z = 0.0f;
    emitterTypes[12].particle.R1X = 0.0f;
    emitterTypes[12].particle.R1Y = 0.0f;
    emitterTypes[12].particle.R1Z = 0.0f;
    emitterTypes[12].particle.VelX = 0.0f;
    emitterTypes[12].particle.VelY = 0.0f;
    emitterTypes[12].particle.VelZ = 0.0f;
    emitterTypes[12].particle.R0VX = 0.0f;
    emitterTypes[12].particle.R0VY = 0.0f;
    emitterTypes[12].particle.R0VZ = 0.0f;
    emitterTypes[12].particle.R1VX = 0.0f;
    emitterTypes[12].particle.R1VY = 0.0f;
    emitterTypes[12].particle.R1VZ = 0.0f;
    emitterTypes[12].particle.R2VX = 0.0f;
    emitterTypes[12].particle.R2VY = 0.0f;
    emitterTypes[12].particle.R2VZ = 0.0f;
    emitterTypes[12].particle.ForceX = 0.0f;
    emitterTypes[12].particle.ForceY = 0.0f;
    emitterTypes[12].particle.ForceZ = 0.0f;
    emitterTypes[12].particle.StartColA = 1.0f;
    emitterTypes[12].particle.StartColR = 1.0f;
    emitterTypes[12].particle.StartColG = 0.37575f;
    emitterTypes[12].particle.StartColB = 0.21975f;
    emitterTypes[12].particle.EndColA = 0.0f;
    emitterTypes[12].particle.EndColR = 1.0f;
    emitterTypes[12].particle.EndColG = 0.97275f;
    emitterTypes[12].particle.EndColB = 0.0f;
    emitterTypes[12].particle.R0A = 0.0f;
    emitterTypes[12].particle.R0R = 0.045f;
    emitterTypes[12].particle.R0G = 0.045f;
    emitterTypes[12].particle.R0B = 0.0485f;
    emitterTypes[12].particle.R1A = 0.0f;
    emitterTypes[12].particle.R1R = 0.2725f;
    emitterTypes[12].particle.R1G = 0.0f;
    emitterTypes[12].particle.R1B = 0.0f;
    emitterTypes[12].particle.BlendMode = 0;
    emitterTypes[12].particle.SizeFinal = 0.0f;
    emitterTypes[12].particle.TextureId = 41;
    emitterTypes[12].particle.NumFlipTextures = 1;
    emitterTypes[12].particle.FlipTextureRate = 20.0f;
    emitterTypes[12].velScale = 1.2f;
    emitterTypes[12].nrmScale = 0.0f;
    emitterTypes[12].nrmSpeedScale = 0.0f;
    emitterTypes[12].offX = 16.25f;
    emitterTypes[12].offY = 3.0f;
    emitterTypes[12].offZ = 18.0f;
    emitterTypes[12].dirX = 0.0f;
    emitterTypes[12].dirY = 0.0f;
    emitterTypes[12].dirZ = 0.0f;
    emitterTypes[12].minSpeed = 0.0f;
    emitterTypes[12].maxSpeed = 140.0f;
    emitterTypes[12].chance = 1.0f;
    emitterTypes[12].pulse = 1.0f;
    emitterTypes[12].pulseRate = 1.0f;
    emitterTypes[13].particle.NumParticles = 15;
    emitterTypes[13].particle.NumBlur = 0;
    emitterTypes[13].particle.Duration = -1.0f;
    emitterTypes[13].particle.Damp = 1.0f;
    emitterTypes[13].particle.Size = 2.0f;
    emitterTypes[13].particle.Life = 1.2f;
    emitterTypes[13].particle.SizeR = 2.5f;
    emitterTypes[13].particle.LifeR = 2.0f;
    emitterTypes[13].particle.BlurStep = 0.0f;
    emitterTypes[13].particle.OffX = 0.0f;
    emitterTypes[13].particle.OffY = 0.0f;
    emitterTypes[13].particle.OffZ = 0.0f;
    emitterTypes[13].particle.R0X = 17.75f;
    emitterTypes[13].particle.R0Y = 0.0f;
    emitterTypes[13].particle.R0Z = 0.0f;
    emitterTypes[13].particle.R1X = 0.0f;
    emitterTypes[13].particle.R1Y = 17.75f;
    emitterTypes[13].particle.R1Z = 0.0f;
    emitterTypes[13].particle.VelX = 0.0f;
    emitterTypes[13].particle.VelY = 0.0f;
    emitterTypes[13].particle.VelZ = 0.0f;
    emitterTypes[13].particle.R0VX = 87.5f;
    emitterTypes[13].particle.R0VY = 0.0f;
    emitterTypes[13].particle.R0VZ = 0.0f;
    emitterTypes[13].particle.R1VX = 0.0f;
    emitterTypes[13].particle.R1VY = 152.5f;
    emitterTypes[13].particle.R1VZ = 0.0f;
    emitterTypes[13].particle.R2VX = 0.0f;
    emitterTypes[13].particle.R2VY = 0.0f;
    emitterTypes[13].particle.R2VZ = 100.0f;
    emitterTypes[13].particle.ForceX = 0.0f;
    emitterTypes[13].particle.ForceY = 0.0f;
    emitterTypes[13].particle.ForceZ = 10.0f;
    emitterTypes[13].particle.StartColA = 0.5755f;
    emitterTypes[13].particle.StartColR = 0.66125f;
    emitterTypes[13].particle.StartColG = 0.6485f;
    emitterTypes[13].particle.StartColB = 0.66825f;
    emitterTypes[13].particle.EndColA = 0.0f;
    emitterTypes[13].particle.EndColR = 0.2725f;
    emitterTypes[13].particle.EndColG = 0.2725f;
    emitterTypes[13].particle.EndColB = 0.28475f;
    emitterTypes[13].particle.R0A = 0.0f;
    emitterTypes[13].particle.R0R = 0.02975f;
    emitterTypes[13].particle.R0G = 0.02975f;
    emitterTypes[13].particle.R0B = 0.0f;
    emitterTypes[13].particle.R1A = 0.0f;
    emitterTypes[13].particle.R1R = 0.24525f;
    emitterTypes[13].particle.R1G = 0.24525f;
    emitterTypes[13].particle.R1B = 0.26675f;
    emitterTypes[13].particle.BlendMode = 1;
    emitterTypes[13].particle.SizeFinal = 200.0f;
    emitterTypes[13].particle.TextureId = 5;
    emitterTypes[13].particle.NumFlipTextures = 1;
    emitterTypes[13].particle.FlipTextureRate = 20.0f;
    emitterTypes[13].velScale = 1.2f;
    emitterTypes[13].nrmScale = 0.0f;
    emitterTypes[13].nrmSpeedScale = 0.0f;
    emitterTypes[13].offX = 75.0f;
    emitterTypes[13].offY = 0.0f;
    emitterTypes[13].offZ = -60.0f;
    emitterTypes[13].dirX = 172.5f;
    emitterTypes[13].dirY = 0.0f;
    emitterTypes[13].dirZ = -223.0f;
    emitterTypes[13].minSpeed = 55.0f;
    emitterTypes[13].maxSpeed = 105.0f;
    emitterTypes[13].chance = 1.0f;
    emitterTypes[13].pulse = 0.5f;
    emitterTypes[13].pulseRate = 0.3f;
    emitterTypes[14].particle.NumParticles = 10;
    emitterTypes[14].particle.NumBlur = 0;
    emitterTypes[14].particle.Duration = -1.0f;
    emitterTypes[14].particle.Damp = 1.0f;
    emitterTypes[14].particle.Size = 3.52001f;
    emitterTypes[14].particle.Life = 1.2f;
    emitterTypes[14].particle.SizeR = 2.24f;
    emitterTypes[14].particle.LifeR = 2.3f;
    emitterTypes[14].particle.BlurStep = 0.0f;
    emitterTypes[14].particle.OffX = 0.0f;
    emitterTypes[14].particle.OffY = 0.0f;
    emitterTypes[14].particle.OffZ = 0.0f;
    emitterTypes[14].particle.R0X = 17.75f;
    emitterTypes[14].particle.R0Y = 0.0f;
    emitterTypes[14].particle.R0Z = 0.0f;
    emitterTypes[14].particle.R1X = 0.0f;
    emitterTypes[14].particle.R1Y = 17.75f;
    emitterTypes[14].particle.R1Z = 0.0f;
    emitterTypes[14].particle.VelX = 0.0f;
    emitterTypes[14].particle.VelY = 0.0f;
    emitterTypes[14].particle.VelZ = 0.0f;
    emitterTypes[14].particle.R0VX = 87.5f;
    emitterTypes[14].particle.R0VY = 0.0f;
    emitterTypes[14].particle.R0VZ = 0.0f;
    emitterTypes[14].particle.R1VX = 0.0f;
    emitterTypes[14].particle.R1VY = 152.5f;
    emitterTypes[14].particle.R1VZ = 0.0f;
    emitterTypes[14].particle.R2VX = 0.0f;
    emitterTypes[14].particle.R2VY = 0.0f;
    emitterTypes[14].particle.R2VZ = 270.0f;
    emitterTypes[14].particle.ForceX = 0.0f;
    emitterTypes[14].particle.ForceY = 0.0f;
    emitterTypes[14].particle.ForceZ = 10.0f;
    emitterTypes[14].particle.StartColA = 0.33f;
    emitterTypes[14].particle.StartColR = 0.36125f;
    emitterTypes[14].particle.StartColG = 0.3485f;
    emitterTypes[14].particle.StartColB = 0.391f;
    emitterTypes[14].particle.EndColA = 0.0f;
    emitterTypes[14].particle.EndColR = 0.0f;
    emitterTypes[14].particle.EndColG = 0.0f;
    emitterTypes[14].particle.EndColB = 0.0f;
    emitterTypes[14].particle.R0A = 0.0f;
    emitterTypes[14].particle.R0R = 0.1295f;
    emitterTypes[14].particle.R0G = 0.1295f;
    emitterTypes[14].particle.R0B = 0.0f;
    emitterTypes[14].particle.R1A = 0.0f;
    emitterTypes[14].particle.R1R = 0.44525f;
    emitterTypes[14].particle.R1G = 0.44525f;
    emitterTypes[14].particle.R1B = 0.4665f;
    emitterTypes[14].particle.BlendMode = 1;
    emitterTypes[14].particle.SizeFinal = 300.0f;
    emitterTypes[14].particle.TextureId = 5;
    emitterTypes[14].particle.NumFlipTextures = 1;
    emitterTypes[14].particle.FlipTextureRate = 20.0f;
    emitterTypes[14].velScale = 1.1f;
    emitterTypes[14].nrmScale = 0.0f;
    emitterTypes[14].nrmSpeedScale = 0.0f;
    emitterTypes[14].offX = 75.0f;
    emitterTypes[14].offY = 0.0f;
    emitterTypes[14].offZ = -60.0f;
    emitterTypes[14].dirX = 200.0f;
    emitterTypes[14].dirY = 0.0f;
    emitterTypes[14].dirZ = -273.0f;
    emitterTypes[14].minSpeed = 105.0f;
    emitterTypes[14].maxSpeed = 140.0f;
    emitterTypes[14].chance = 1.0f;
    emitterTypes[14].pulse = 1.0f;
    emitterTypes[14].pulseRate = 0.4f;
    emitterTypes[15].particle.NumParticles = 1;
    emitterTypes[15].particle.NumBlur = 0;
    emitterTypes[15].particle.Duration = -1.0f;
    emitterTypes[15].particle.Damp = 1.0f;
    emitterTypes[15].particle.Size = 4.0f;
    emitterTypes[15].particle.Life = 1.0f;
    emitterTypes[15].particle.SizeR = 0.0f;
    emitterTypes[15].particle.LifeR = 0.0f;
    emitterTypes[15].particle.BlurStep = 0.0f;
    emitterTypes[15].particle.OffX = 0.0f;
    emitterTypes[15].particle.OffY = 0.0f;
    emitterTypes[15].particle.OffZ = 0.0f;
    emitterTypes[15].particle.R0X = 0.0f;
    emitterTypes[15].particle.R0Y = 0.0f;
    emitterTypes[15].particle.R0Z = 0.0f;
    emitterTypes[15].particle.R1X = 0.0f;
    emitterTypes[15].particle.R1Y = 0.0f;
    emitterTypes[15].particle.R1Z = 0.0f;
    emitterTypes[15].particle.VelX = 0.0f;
    emitterTypes[15].particle.VelY = 0.0f;
    emitterTypes[15].particle.VelZ = 0.0f;
    emitterTypes[15].particle.R0VX = 0.0f;
    emitterTypes[15].particle.R0VY = 0.0f;
    emitterTypes[15].particle.R0VZ = 0.0f;
    emitterTypes[15].particle.R1VX = 0.0f;
    emitterTypes[15].particle.R1VY = 0.0f;
    emitterTypes[15].particle.R1VZ = 0.0f;
    emitterTypes[15].particle.R2VX = 0.0f;
    emitterTypes[15].particle.R2VY = 0.0f;
    emitterTypes[15].particle.R2VZ = 0.0f;
    emitterTypes[15].particle.ForceX = 0.0f;
    emitterTypes[15].particle.ForceY = 0.0f;
    emitterTypes[15].particle.ForceZ = 0.0f;
    emitterTypes[15].particle.StartColA = 1.0f;
    emitterTypes[15].particle.StartColR = 1.0f;
    emitterTypes[15].particle.StartColG = 1.0f;
    emitterTypes[15].particle.StartColB = 1.0f;
    emitterTypes[15].particle.EndColA = 1.0f;
    emitterTypes[15].particle.EndColR = 1.0f;
    emitterTypes[15].particle.EndColG = 1.0f;
    emitterTypes[15].particle.EndColB = 1.0f;
    emitterTypes[15].particle.R0A = 0.0f;
    emitterTypes[15].particle.R0R = 0.0f;
    emitterTypes[15].particle.R0G = 0.0f;
    emitterTypes[15].particle.R0B = 0.0f;
    emitterTypes[15].particle.R1A = 0.0f;
    emitterTypes[15].particle.R1R = 0.0f;
    emitterTypes[15].particle.R1G = 0.0f;
    emitterTypes[15].particle.R1B = 0.0f;
    emitterTypes[15].particle.BlendMode = 1;
    emitterTypes[15].particle.SizeFinal = 0.0f;
    emitterTypes[15].particle.TextureId = 5;
    emitterTypes[15].particle.NumFlipTextures = 1;
    emitterTypes[15].particle.FlipTextureRate = 20.0f;
    emitterTypes[15].velScale = 0.0f;
    emitterTypes[15].nrmScale = 0.0f;
    emitterTypes[15].nrmSpeedScale = 0.0f;
    emitterTypes[15].offX = 0.0f;
    emitterTypes[15].offY = 0.0f;
    emitterTypes[15].offZ = 0.0f;
    emitterTypes[15].dirX = 0.0f;
    emitterTypes[15].dirY = 0.0f;
    emitterTypes[15].dirZ = 0.0f;
    emitterTypes[15].minSpeed = 0.0f;
    emitterTypes[15].maxSpeed = 140.0f;
    emitterTypes[15].chance = 1.0f;
    emitterTypes[15].pulse = 1.0f;
    emitterTypes[15].pulseRate = 1.0f;
    emitterTypes[16].particle.NumParticles = 3;
    emitterTypes[16].particle.NumBlur = 0;
    emitterTypes[16].particle.Duration = -1.0f;
    emitterTypes[16].particle.Damp = 1.0f;
    emitterTypes[16].particle.Size = 9.21601f;
    emitterTypes[16].particle.Life = 0.09001f;
    emitterTypes[16].particle.SizeR = 12.416f;
    emitterTypes[16].particle.LifeR = 0.07625f;
    emitterTypes[16].particle.BlurStep = 0.0f;
    emitterTypes[16].particle.OffX = 0.0f;
    emitterTypes[16].particle.OffY = 0.0f;
    emitterTypes[16].particle.OffZ = 0.0f;
    emitterTypes[16].particle.R0X = 0.1f;
    emitterTypes[16].particle.R0Y = 0.0f;
    emitterTypes[16].particle.R0Z = 0.0f;
    emitterTypes[16].particle.R1X = 0.0f;
    emitterTypes[16].particle.R1Y = 0.1f;
    emitterTypes[16].particle.R1Z = 0.0f;
    emitterTypes[16].particle.VelX = 0.0f;
    emitterTypes[16].particle.VelY = 0.0f;
    emitterTypes[16].particle.VelZ = 0.0f;
    emitterTypes[16].particle.R0VX = 20.0f;
    emitterTypes[16].particle.R0VY = 0.0f;
    emitterTypes[16].particle.R0VZ = 0.0f;
    emitterTypes[16].particle.R1VX = 0.0f;
    emitterTypes[16].particle.R1VY = 20.0f;
    emitterTypes[16].particle.R1VZ = 0.0f;
    emitterTypes[16].particle.R2VX = 0.0f;
    emitterTypes[16].particle.R2VY = 0.0f;
    emitterTypes[16].particle.R2VZ = 20.0f;
    emitterTypes[16].particle.ForceX = 0.0f;
    emitterTypes[16].particle.ForceY = 0.0f;
    emitterTypes[16].particle.ForceZ = 0.0f;
    emitterTypes[16].particle.StartColA = 0.45425f;
    emitterTypes[16].particle.StartColR = 0.0f;
    emitterTypes[16].particle.StartColG = 0.0f;
    emitterTypes[16].particle.StartColB = 1.0f;
    emitterTypes[16].particle.EndColA = 0.0f;
    emitterTypes[16].particle.EndColR = 1.0f;
    emitterTypes[16].particle.EndColG = 0.62725f;
    emitterTypes[16].particle.EndColB = 0.98175f;
    emitterTypes[16].particle.R0A = 0.0f;
    emitterTypes[16].particle.R0R = 0.0f;
    emitterTypes[16].particle.R0G = 0.0f;
    emitterTypes[16].particle.R0B = 0.0f;
    emitterTypes[16].particle.R1A = 0.0f;
    emitterTypes[16].particle.R1R = 0.0f;
    emitterTypes[16].particle.R1G = 0.0f;
    emitterTypes[16].particle.R1B = 0.0f;
    emitterTypes[16].particle.BlendMode = 0;
    emitterTypes[16].particle.SizeFinal = 0.0f;
    emitterTypes[16].particle.TextureId = 5;
    emitterTypes[16].particle.NumFlipTextures = 1;
    emitterTypes[16].particle.FlipTextureRate = 20.0f;
    emitterTypes[16].velScale = 1.2f;
    emitterTypes[16].nrmScale = 0.0f;
    emitterTypes[16].nrmSpeedScale = 0.0f;
    emitterTypes[16].offX = 9.0f;
    emitterTypes[16].offY = 6.25f;
    emitterTypes[16].offZ = 9.0f;
    emitterTypes[16].dirX = 0.0f;
    emitterTypes[16].dirY = 0.0f;
    emitterTypes[16].dirZ = 0.0f;
    emitterTypes[16].minSpeed = 0.0f;
    emitterTypes[16].maxSpeed = 140.0f;
    emitterTypes[16].chance = 1.0f;
    emitterTypes[16].pulse = 0.45f;
    emitterTypes[16].pulseRate = 0.24f;
    emitterTypes[17].particle.NumParticles = 8;
    emitterTypes[17].particle.NumBlur = 0;
    emitterTypes[17].particle.Duration = -1.0f;
    emitterTypes[17].particle.Damp = 1.0f;
    emitterTypes[17].particle.Size = 19.39201f;
    emitterTypes[17].particle.Life = 0.1f;
    emitterTypes[17].particle.SizeR = 36.416f;
    emitterTypes[17].particle.LifeR = 0.09f;
    emitterTypes[17].particle.BlurStep = 0.0f;
    emitterTypes[17].particle.OffX = 0.0f;
    emitterTypes[17].particle.OffY = 0.0f;
    emitterTypes[17].particle.OffZ = 0.0f;
    emitterTypes[17].particle.R0X = 3.0f;
    emitterTypes[17].particle.R0Y = 0.0f;
    emitterTypes[17].particle.R0Z = 0.0f;
    emitterTypes[17].particle.R1X = 0.0f;
    emitterTypes[17].particle.R1Y = 3.0f;
    emitterTypes[17].particle.R1Z = 0.0f;
    emitterTypes[17].particle.VelX = 0.0f;
    emitterTypes[17].particle.VelY = 0.0f;
    emitterTypes[17].particle.VelZ = 0.0f;
    emitterTypes[17].particle.R0VX = 100.0f;
    emitterTypes[17].particle.R0VY = 0.0f;
    emitterTypes[17].particle.R0VZ = 0.0f;
    emitterTypes[17].particle.R1VX = 0.0f;
    emitterTypes[17].particle.R1VY = 100.0f;
    emitterTypes[17].particle.R1VZ = 0.0f;
    emitterTypes[17].particle.R2VX = 0.0f;
    emitterTypes[17].particle.R2VY = 0.0f;
    emitterTypes[17].particle.R2VZ = 100.0f;
    emitterTypes[17].particle.ForceX = 0.0f;
    emitterTypes[17].particle.ForceY = 0.0f;
    emitterTypes[17].particle.ForceZ = 0.0f;
    emitterTypes[17].particle.StartColA = 0.4605f;
    emitterTypes[17].particle.StartColR = 0.0f;
    emitterTypes[17].particle.StartColG = 0.0f;
    emitterTypes[17].particle.StartColB = 0.0f;
    emitterTypes[17].particle.EndColA = 0.0f;
    emitterTypes[17].particle.EndColR = 1.0f;
    emitterTypes[17].particle.EndColG = 1.0f;
    emitterTypes[17].particle.EndColB = 1.0f;
    emitterTypes[17].particle.R0A = 0.0f;
    emitterTypes[17].particle.R0R = 1.0f;
    emitterTypes[17].particle.R0G = 0.0f;
    emitterTypes[17].particle.R0B = 0.0f;
    emitterTypes[17].particle.R1A = 0.0f;
    emitterTypes[17].particle.R1R = 0.0f;
    emitterTypes[17].particle.R1G = 1.0f;
    emitterTypes[17].particle.R1B = 0.0f;
    emitterTypes[17].particle.BlendMode = 0;
    emitterTypes[17].particle.SizeFinal = 1.75f;
    emitterTypes[17].particle.TextureId = 38;
    emitterTypes[17].particle.NumFlipTextures = 1;
    emitterTypes[17].particle.FlipTextureRate = 20.0f;
    emitterTypes[17].velScale = 1.2f;
    emitterTypes[17].nrmScale = 0.0f;
    emitterTypes[17].nrmSpeedScale = 0.0f;
    emitterTypes[17].offX = 36.0f;
    emitterTypes[17].offY = -15.25f;
    emitterTypes[17].offZ = -12.0f;
    emitterTypes[17].dirX = 0.0f;
    emitterTypes[17].dirY = 0.0f;
    emitterTypes[17].dirZ = 0.0f;
    emitterTypes[17].minSpeed = 0.0f;
    emitterTypes[17].maxSpeed = 140.0f;
    emitterTypes[17].chance = 1.0f;
    emitterTypes[17].pulse = 0.7425f;
    emitterTypes[17].pulseRate = 4.25f;
    emitterTypes[18].particle.NumParticles = 3;
    emitterTypes[18].particle.NumBlur = 0;
    emitterTypes[18].particle.Duration = -1.0f;
    emitterTypes[18].particle.Damp = 1.0f;
    emitterTypes[18].particle.Size = 16.25601f;
    emitterTypes[18].particle.Life = 0.27251f;
    emitterTypes[18].particle.SizeR = 11.968f;
    emitterTypes[18].particle.LifeR = 0.13625f;
    emitterTypes[18].particle.BlurStep = 0.0f;
    emitterTypes[18].particle.OffX = 0.0f;
    emitterTypes[18].particle.OffY = 0.0f;
    emitterTypes[18].particle.OffZ = 0.0f;
    emitterTypes[18].particle.R0X = 0.0f;
    emitterTypes[18].particle.R0Y = 0.0f;
    emitterTypes[18].particle.R0Z = 10.0f;
    emitterTypes[18].particle.R1X = 10.0f;
    emitterTypes[18].particle.R1Y = 10.0f;
    emitterTypes[18].particle.R1Z = 0.0f;
    emitterTypes[18].particle.VelX = 0.0f;
    emitterTypes[18].particle.VelY = 0.0f;
    emitterTypes[18].particle.VelZ = 0.0f;
    emitterTypes[18].particle.R0VX = 177.5f;
    emitterTypes[18].particle.R0VY = 0.0f;
    emitterTypes[18].particle.R0VZ = 0.0f;
    emitterTypes[18].particle.R1VX = 0.0f;
    emitterTypes[18].particle.R1VY = 242.5f;
    emitterTypes[18].particle.R1VZ = 0.0f;
    emitterTypes[18].particle.R2VX = 0.0f;
    emitterTypes[18].particle.R2VY = 0.0f;
    emitterTypes[18].particle.R2VZ = 242.5f;
    emitterTypes[18].particle.ForceX = 0.0f;
    emitterTypes[18].particle.ForceY = 0.0f;
    emitterTypes[18].particle.ForceZ = -240.0f;
    emitterTypes[18].particle.StartColA = 1.0f;
    emitterTypes[18].particle.StartColR = 0.90275f;
    emitterTypes[18].particle.StartColG = 0.545f;
    emitterTypes[18].particle.StartColB = 0.0f;
    emitterTypes[18].particle.EndColA = 0.0f;
    emitterTypes[18].particle.EndColR = 0.16975f;
    emitterTypes[18].particle.EndColG = 0.00875f;
    emitterTypes[18].particle.EndColB = 0.0f;
    emitterTypes[18].particle.R0A = 0.0f;
    emitterTypes[18].particle.R0R = 0.0f;
    emitterTypes[18].particle.R0G = 0.0f;
    emitterTypes[18].particle.R0B = 0.1665f;
    emitterTypes[18].particle.R1A = 0.0f;
    emitterTypes[18].particle.R1R = 0.2425f;
    emitterTypes[18].particle.R1G = 0.0f;
    emitterTypes[18].particle.R1B = 0.0f;
    emitterTypes[18].particle.BlendMode = 0;
    emitterTypes[18].particle.SizeFinal = 2.4f;
    emitterTypes[18].particle.TextureId = 41;
    emitterTypes[18].particle.NumFlipTextures = 1;
    emitterTypes[18].particle.FlipTextureRate = 20.0f;
    emitterTypes[18].velScale = 1.5f;
    emitterTypes[18].nrmScale = 0.0f;
    emitterTypes[18].nrmSpeedScale = 0.0f;
    emitterTypes[18].offX = 15.25f;
    emitterTypes[18].offY = -9.25f;
    emitterTypes[18].offZ = 0.0f;
    emitterTypes[18].dirX = 0.0f;
    emitterTypes[18].dirY = 0.0f;
    emitterTypes[18].dirZ = 0.0f;
    emitterTypes[18].minSpeed = 0.0f;
    emitterTypes[18].maxSpeed = 140.0f;
    emitterTypes[18].chance = 1.0f;
    emitterTypes[18].pulse = 1.0f;
    emitterTypes[18].pulseRate = 1.0f;
    emitterTypes[19].particle.NumParticles = 3;
    emitterTypes[19].particle.NumBlur = 0;
    emitterTypes[19].particle.Duration = -1.0f;
    emitterTypes[19].particle.Damp = 1.0f;
    emitterTypes[19].particle.Size = 9.21601f;
    emitterTypes[19].particle.Life = 0.09001f;
    emitterTypes[19].particle.SizeR = 12.416f;
    emitterTypes[19].particle.LifeR = 0.07625f;
    emitterTypes[19].particle.BlurStep = 0.0f;
    emitterTypes[19].particle.OffX = 0.0f;
    emitterTypes[19].particle.OffY = 0.0f;
    emitterTypes[19].particle.OffZ = 0.0f;
    emitterTypes[19].particle.R0X = 0.1f;
    emitterTypes[19].particle.R0Y = 0.0f;
    emitterTypes[19].particle.R0Z = 0.0f;
    emitterTypes[19].particle.R1X = 0.0f;
    emitterTypes[19].particle.R1Y = 0.1f;
    emitterTypes[19].particle.R1Z = 0.0f;
    emitterTypes[19].particle.VelX = 0.0f;
    emitterTypes[19].particle.VelY = 0.0f;
    emitterTypes[19].particle.VelZ = 0.0f;
    emitterTypes[19].particle.R0VX = 20.0f;
    emitterTypes[19].particle.R0VY = 0.0f;
    emitterTypes[19].particle.R0VZ = 0.0f;
    emitterTypes[19].particle.R1VX = 0.0f;
    emitterTypes[19].particle.R1VY = 20.0f;
    emitterTypes[19].particle.R1VZ = 0.0f;
    emitterTypes[19].particle.R2VX = 0.0f;
    emitterTypes[19].particle.R2VY = 0.0f;
    emitterTypes[19].particle.R2VZ = 20.0f;
    emitterTypes[19].particle.ForceX = 0.0f;
    emitterTypes[19].particle.ForceY = 0.0f;
    emitterTypes[19].particle.ForceZ = 0.0f;
    emitterTypes[19].particle.StartColA = 0.45425f;
    emitterTypes[19].particle.StartColR = 0.0f;
    emitterTypes[19].particle.StartColG = 0.0f;
    emitterTypes[19].particle.StartColB = 1.0f;
    emitterTypes[19].particle.EndColA = 0.0f;
    emitterTypes[19].particle.EndColR = 1.0f;
    emitterTypes[19].particle.EndColG = 0.62725f;
    emitterTypes[19].particle.EndColB = 0.98175f;
    emitterTypes[19].particle.R0A = 0.0f;
    emitterTypes[19].particle.R0R = 0.0f;
    emitterTypes[19].particle.R0G = 0.0f;
    emitterTypes[19].particle.R0B = 0.0f;
    emitterTypes[19].particle.R1A = 0.0f;
    emitterTypes[19].particle.R1R = 0.0f;
    emitterTypes[19].particle.R1G = 0.0f;
    emitterTypes[19].particle.R1B = 0.0f;
    emitterTypes[19].particle.BlendMode = 0;
    emitterTypes[19].particle.SizeFinal = 0.0f;
    emitterTypes[19].particle.TextureId = 5;
    emitterTypes[19].particle.NumFlipTextures = 1;
    emitterTypes[19].particle.FlipTextureRate = 20.0f;
    emitterTypes[19].velScale = 1.2f;
    emitterTypes[19].nrmScale = 0.0f;
    emitterTypes[19].nrmSpeedScale = 0.0f;
    emitterTypes[19].offX = 9.0f;
    emitterTypes[19].offY = -6.25f;
    emitterTypes[19].offZ = 9.0f;
    emitterTypes[19].dirX = 0.0f;
    emitterTypes[19].dirY = 0.0f;
    emitterTypes[19].dirZ = 0.0f;
    emitterTypes[19].minSpeed = 0.0f;
    emitterTypes[19].maxSpeed = 140.0f;
    emitterTypes[19].chance = 1.0f;
    emitterTypes[19].pulse = 0.47275f;
    emitterTypes[19].pulseRate = 0.2f;
}
#endif

//100%
INCLUDE_ASM("visualfx/emittertypes10", func_002FA5F8__FPv);
#ifdef SKIP_ASM
/**
 * Does nothing.
 *
 * cAttachedEmitterFX::freeEmitterTypes calls it after func_002F8FF8__FPv, before freeing the attached-emitter type
 * table cAttachedEmitterFX::mEmitterDataArray.
 */
void func_002FA5F8(void* self)
{
}
#endif

//100%
INCLUDE_ASM("visualfx/emittertypes10", func_002FA600);
#ifdef SKIP_ASM
/**
 * Returns @p self unchanged.
 *
 * The definition is variadic, so it first spills the argument registers. Nothing in the retail code references it.
 *
 * @return @p self
 */
extern "C" void* func_002FA600(void* self, ...)
{
    return self;
}
#endif

//100%
INCLUDE_ASM("visualfx/emittertypes10", func_002FA640);
#ifdef SKIP_ASM
CFM_SAV_DECLARE(emitters10to19)


/**
 * Runs the static constructors of a third copy of the visual-effects colour presets (56 colours from cfm_sav_*).
 *
 * Acts only for @p priority DEFAULT_INIT_PRIORITY with @p initialize set; the same presets as func_002F9040.
 * func_002FAE18__FPv calls it.
 *
 * @param initialize  nonzero to construct; 0 does nothing
 * @param priority  the init priority; only DEFAULT_INIT_PRIORITY does anything
 */
extern "C" void func_002FA640(int initialize, int priority)
{
    if (priority == DEFAULT_INIT_PRIORITY && initialize != 0) {
        CFM_SAV_CONSTRUCT(emitters10to19);
    }
}
#endif


//99.38%
INCLUDE_ASM("visualfx/emittertypes10", func_002FAE18__FPv);
#ifdef SKIP_ASM
/**
 * Runs func_002FA640(1, 0xFFFF): a global constructor listed in the constructor table.
 */
void func_002FAE18(void* self)
{
    func_002FA640(1, 0xffff);
}
#endif
