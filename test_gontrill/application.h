// Tip: Best viewed with zoom level at 81%.
// Tip: Hold Left ALT + SHIFT while tapping or holding the arrow keys in order to select multiple columns and write on them at once.
//		Also useful for copy & paste operations in which you need to copy a bunch of variable or function names and you can't afford the time of copying them one by one.
#include "spawner.h"
#include "gpk_particle.h"
#include "gpk_framework.h"
#include "game.h"
#include "track.h"
#include "gpk_line2.h"

#ifndef APPLICATION_H_23627
#define APPLICATION_H_23627

enum PARTICLE_TYPE : ::gpk::s0_t
	{	PARTICLE_TYPE_SNOW			= 0
	,	PARTICLE_TYPE_SHIP_THRUST
	,	PARTICLE_TYPE_STAR
	,	PARTICLE_TYPE_PROJECTILE
	,	PARTICLE_TYPE_BOMB
	,	PARTICLE_TYPE_DEBRIS
	,	PARTICLE_TYPE_COUNT
	,	PARTICLE_TYPE_INVALID		= -1
	};

#pragma pack(push, 1)
struct SGameParticle {
	PARTICLE_TYPE		Type					= (PARTICLE_TYPE)-1;
	PLAYER_TYPE			TypePlayer				= (PLAYER_TYPE	)-1;
	WEAPON_TYPE			TypeWeapon				= (WEAPON_TYPE	)-1;
	::gpk::s0_t				IndexWeapon				= -1;
	::gpk::s0_t				Padding					= 0;
	::gpk::u2_t			OwnerIndex				= (::gpk::u2_t		)-1;
	::gpk::f2_t				TimeLived				= 0;
	::gpk::b8_t				Lit						= true;
};

struct SParticleToDraw {
	::gpk::s2_t				IndexParticlePhysics;
	::gpk::s2_t				IndexParticleInstance;
	::gpk::f2_t				TimeLived;
	::gpk::n2s2_t		Position;
};

struct SLaserToDraw {
	::gpk::s2_t				IndexParticlePhysics;
	::gpk::s2_t				IndexParticleInstance;
	::gpk::line2f32		Segment;
};
#pragma pack(pop)

struct SStuffToDraw {
	::gpk::apod<::SLaserToDraw>		ProjectilePaths		= {};
	::gpk::apod<::SParticleToDraw>	Stars				= {};
	::gpk::apod<::SParticleToDraw>	Thrust				= {};
	::gpk::apod<::SParticleToDraw>	Debris				= {};
	::gpk::apod<::gpk::n2f2_t>		CollisionPoints		= {};

	::gpk::aobj<::gpk::g8bgra>		TexturesPowerup0	= {};
	::gpk::aobj<::gpk::g8bgra>		TexturesPowerup1	= {};
};

enum GAME_TEXTURE : ::gpk::s0_t
	{ GAME_TEXTURE_FONT_ATLAS		= 0
	, GAME_TEXTURE_SHIP0
	, GAME_TEXTURE_SHIP1
	, GAME_TEXTURE_POWCORESQUARE
	, GAME_TEXTURE_POWCOREDIAGONAL
	, GAME_TEXTURE_CROSSHAIR
	, GAME_TEXTURE_POWICON
	, GAME_TEXTURE_ENEMY
	, GAME_TEXTURE_COUNT
	, GAME_TEXTURE_INVALID			= -1
	};

struct SEffectsDelay {
	::gpk::f3_t							Thrust;
	::gpk::f3_t							Star;
};

stacxpr	const ::gpk::n2u1_t		GAME_SCREEN_SIZE	= {640 / 2 * 3, 360 / 2 * 3};

struct SLevelState {
	::gpk::s2_t							Number;
	::gpk::f2_t							Time;
};

struct SApplication {
	typedef	::gpk::SParticleSystem<::SGameParticle, ::gpk::f2_t>	TParticleSystem;
	typedef	TParticleSystem::TParticleInstance				TParticleInstance;
	typedef	TParticleSystem::TIntegrator					TIntegrator;
	typedef	TIntegrator::TParticle							TParticle;

	::gpk::SFramework			Framework					;

	::SGame						Game						= {};
	::SLevelState				Level						= {0, 0};
	::gpk::b8_t						Playing						= true;
	::gpk::b8_t						Paused						= true;
	::gpk::b8_t						Debugging					= true;

	TParticleSystem				ParticleSystemThrust		= {};
	TParticleSystem				ParticleSystemProjectiles	= {};
	TParticleSystem				ParticleSystemDebris		= {};
	TParticleSystem				ParticleSystemStars			= {};

	::gpk::bgra					ColorBackground				= ::gpk::rgbaf(.15f, .15f, .15f, 1.0f);

	::gpk::astatic<::gpk::img8bgra, GAME_TEXTURE_COUNT>		Original		= {};
	::gpk::astatic<::gpk::img8bgra, GAME_TEXTURE_COUNT>		Processed		= {};
	::gpk::astatic<::gpk::n2s2_t, GAME_TEXTURE_COUNT>		TextureCenters	= {};

	::gpk::n2s2_t				PSOffsetFromShipCenter		= {};
	::gpk::imgmonou64			TextureFontMonochrome		= {};

	::SStuffToDraw				StuffToDraw					= {};
	::gpk::apod<::gpk::n2s1_t>	CacheLinePoints				= {};
	::SEffectsDelay				EffectsDelay				= {};

								SApplication				(::gpk::SRuntimeValues& runtimeValues)			noexcept	: Framework(runtimeValues) {}
};

#endif // APPLICATION_H_23627
