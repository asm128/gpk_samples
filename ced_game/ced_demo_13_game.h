#include "gpk_array.h"
#include "gpk_color.h"
#include "gpk_image.h"
#include "gpk_matrix.h"
#include "gpk_model.h"
#include "gpk_rigidbody.h"
#include "gpk_geometry_lh.h"

#include <mutex>

#ifndef CED_DEMO_13_GAME_H_293874239874
#define CED_DEMO_13_GAME_H_293874239874

namespace ssg
{
	struct SStars	{
		::gpk::array_pod<::gpk::SCoord2<::gpk::f2_t>>		Position			= {};
		::gpk::array_pod<::gpk::f2_t>						Speed				= {};
		::gpk::array_pod<::gpk::f2_t>						Brightness			= {};

		::gpk::s2_t											Update				(::gpk::u2_t yMax, ::gpk::f2_t secondsLastFrame)	{
			static constexpr const ::gpk::f3_t					randUnit			= 1.0 / RAND_MAX;
			for(::gpk::u2_t iStar = 0; iStar < Brightness.size(); ++iStar) {
				::gpk::SCoord2<::gpk::f2_t>							& starPos			= Position[iStar];
				::gpk::f2_t											& starSpeed			= Speed[iStar];
				starPos.y									+= starSpeed * secondsLastFrame;
				Brightness[iStar]							= ::gpk::f2_t(randUnit * rand());
				if(starPos.y >= yMax) {
					starSpeed									= ::gpk::f2_t(16 + (rand() % 64)) * .1f;
					starPos.y									= 0;
				}
			}
			return 0;
		}
	};

	struct SParticles3 {
		::gpk::array_pod<::gpk::SCoord3<::gpk::f2_t>>		Position			= {};
		::gpk::array_pod<::gpk::SCoord3<::gpk::f2_t>>		Direction			= {};
		::gpk::array_pod<::gpk::f2_t>						Speed				= {};

		::gpk::s2_t											IntegrateSpeed		(::gpk::f3_t secondsLastFrame)	{
			for(::gpk::u2_t iShot = 0; iShot < Position.size(); ++iShot) {
				::gpk::SCoord3<::gpk::f2_t>							& direction			= Direction	[iShot];
				::gpk::SCoord3<::gpk::f2_t>							& position			= Position	[iShot];
				::gpk::f2_t											& speed				= Speed		[iShot];
				position									+= direction * speed * secondsLastFrame;
			}
			return 0;
		}
		::gpk::s2_t											Remove				(::gpk::s2_t iParticle)	{
			Position	.remove_unordered(iParticle);
			Direction	.remove_unordered(iParticle);
			return Speed.remove_unordered(iParticle);
		}
		::gpk::s2_t											Spawn				(const ::gpk::SCoord3<::gpk::f2_t> & position, const ::gpk::SCoord3<::gpk::f2_t> & direction, ::gpk::f2_t speed)	{
			Position	.push_back(position);
			Direction	.push_back(direction);
			return Speed.push_back(speed);
		}
	};

	struct SDebris	{
		::gpk::SColorBGRA							Colors[4]			=
			{ {0x80, 0xAF, 0xFF, }
			, {0x40, 0x80, 0xFF, }
			, {0x20, 0x80, 0xFF, }
			, {0x00, 0x00, 0xFF, }
			};
		::gpk::array_pod<::gpk::f2_t>						Brightness			= {};
		::ssg::SParticles3							Particles			= {};

		::gpk::s2_t											Spawn				(const ::gpk::SCoord3<::gpk::f2_t> & position, const ::gpk::SCoord3<::gpk::f2_t> & direction, ::gpk::f2_t speed, ::gpk::f2_t brightness)	{
			Particles.Spawn(position, direction, speed);
			return Brightness.push_back(brightness);
		}
		::gpk::s2_t											SpawnSpherical		(::gpk::u2_t countDebris, const ::gpk::SCoord3<::gpk::f2_t> & position, ::gpk::f2_t speedDebris, ::gpk::f2_t brightness)	{
			static constexpr const ::gpk::f3_t					randUnit			= ::gpk::math_2pi / RAND_MAX;
			for(::gpk::u2_t iDebris = 0; iDebris < countDebris; ++iDebris) {
				::gpk::SCoord3<::gpk::f2_t>							direction			= {0, 1, 0};
				direction.RotateX(rand() * randUnit);
				direction.RotateY(rand() * randUnit);
				direction.Normalize();
				Spawn(position, direction, speedDebris, brightness);
			}
			return 0;
		}
		::gpk::s2_t											SpawnDirected		(::gpk::u2_t countDebris, ::gpk::f3_t noiseFactor, const ::gpk::SCoord3<::gpk::f2_t> & direction, const ::gpk::SCoord3<::gpk::f2_t> & position, ::gpk::f2_t speedDebris, ::gpk::f2_t brightness)	{
			static constexpr const ::gpk::f3_t					randUnit			= ::gpk::math_2pi / RAND_MAX;
			for(::gpk::u2_t iDebris = 0; iDebris < countDebris; ++iDebris) {
				::gpk::SCoord3<::gpk::f2_t>							finalDirection		= {0, 1, 0};
				finalDirection.RotateX(rand() * randUnit);
				finalDirection.RotateY(rand() * randUnit);
				finalDirection.Normalize();
				Spawn(position, ::gpk::interpolate_linear(direction, finalDirection, noiseFactor), speedDebris, brightness);
			}
			return 0;
		}
		::gpk::s2_t											Update				(::gpk::f2_t secondsLastFrame)	{
			Particles.IntegrateSpeed(secondsLastFrame);
			for(::gpk::u2_t iShot = 0; iShot < Particles.Position.size(); ++iShot) {
				::gpk::f2_t											& speed				= Particles.Speed		[iShot];
				::gpk::f2_t											& brightness 		= Brightness			[iShot];
				brightness									-= secondsLastFrame;
				speed										-= secondsLastFrame * ((0 > speed) ? (rand() % 16) * 5 : (rand() % 16));

				if(0 > brightness) {
					Particles.Remove(iShot);
					Brightness.remove_unordered(iShot--);
				}
			}
			return 0;
		}
	};

	enum WEAPON_TYPE
		{ WEAPON_TYPE_GUN		= 0
		, WEAPON_TYPE_CANNON
		, WEAPON_TYPE_ROCKET
		, WEAPON_TYPE_SHOTGUN
		, WEAPON_TYPE_SHIELD
		, WEAPON_TYPE_COUNT
		};

	enum MUNITION_TYPE
		{ MUNITION_TYPE_BULLET		= 0
		, MUNITION_TYPE_SHELL
		, MUNITION_TYPE_RAY
		, MUNITION_TYPE_ROCKET
		, MUNITION_TYPE_MISSILE
		, MUNITION_TYPE_WAVE
		, MUNITION_TYPE_FLARE
		, MUNITION_TYPE_COUNT
		};

	struct SShots	{
		::gpk::s2_t										Weapon				= WEAPON_TYPE_GUN;
		::gpk::f3_t										Delay				= 0;
		::gpk::s2_t										Damage				= 1;
		::gpk::f3_t										MaxDelay			= .1;
		MUNITION_TYPE								Type				= MUNITION_TYPE_BULLET;

		::gpk::array_pod<::gpk::f2_t>						Brightness			= {};
		::gpk::array_pod<::gpk::SCoord3<::gpk::f2_t>>		PositionPrev		= {};
		::gpk::array_pod<::gpk::SCoord3<::gpk::f2_t>>		PositionDraw		= {};
		::ssg::SParticles3							Particles;
		::gpk::SIntegrator3							Bodies;

		::gpk::s2_t											SpawnForgpk			(const ::gpk::SCoord3<::gpk::f2_t> & position, const ::gpk::SCoord3<::gpk::f2_t> & direction, ::gpk::f2_t speed, ::gpk::f2_t brightness)	{
			Particles.Spawn(position, direction, speed);
			PositionPrev.push_back(position);
			PositionDraw.push_back(position);
			return Brightness.push_back(brightness);
		}
		::gpk::s2_t											SpawnForgpkDirected	(::gpk::f3_t noiseFactor, const ::gpk::SCoord3<::gpk::f2_t> & position, const ::gpk::SCoord3<::gpk::f2_t> & direction, ::gpk::f2_t speedDebris, ::gpk::f2_t brightness)	{
			static constexpr const ::gpk::f3_t					randUnit			= ::gpk::math_2pi / RAND_MAX;
			::gpk::SCoord3<::gpk::f2_t>							finalDirection		= {0, 1, 0};
			finalDirection.RotateX(rand() * randUnit);
			finalDirection.RotateY(rand() * randUnit);
			finalDirection.Normalize();
			return SpawnForgpk(position, ::gpk::interpolate_linear(direction, finalDirection, noiseFactor), speedDebris, brightness);
		}
		::gpk::s2_t											Spawn				(const ::gpk::SCoord3<::gpk::f2_t> & position, const ::gpk::SCoord3<::gpk::f2_t> & direction, ::gpk::f2_t speed, ::gpk::f2_t brightness)	{
			if(Delay < MaxDelay)
				return 0;
			Delay										= 0;
			return SpawnForgpk(position, direction, speed, brightness);
		}
		::gpk::s2_t											SpawnDirected		(::gpk::f3_t noiseFactor, const ::gpk::SCoord3<::gpk::f2_t> & position, const ::gpk::SCoord3<::gpk::f2_t> & direction, ::gpk::f2_t speedDebris, ::gpk::f2_t brightness)	{
			if(Delay < MaxDelay)
				return 0;
			Delay										= 0;
			return SpawnForgpkDirected(noiseFactor, position, direction, speedDebris, brightness);
		}
		::gpk::s2_t											SpawnDirected		(::gpk::u2_t countShots, ::gpk::f3_t noiseFactor, const ::gpk::SCoord3<::gpk::f2_t> & position, const ::gpk::SCoord3<::gpk::f2_t> & direction, ::gpk::f2_t speedDebris, ::gpk::f2_t brightness)	{
			if(Delay < MaxDelay || 0 == countShots)
				return 0;
			::gpk::s2_t											indexFirst			= -1;
			if(countShots)
				indexFirst									= SpawnForgpkDirected(noiseFactor, position, direction, speedDebris, brightness);
			for(::gpk::u2_t iDebris = 0; iDebris < (countShots - 1); ++iDebris)
				SpawnForgpkDirected(noiseFactor, position, direction, speedDebris, brightness);
			Delay										= 0;
			return indexFirst;
		}
		::gpk::s2_t											Update				(::gpk::f2_t secondsLastFrame)	{
			static constexpr	const ::gpk::u2_t				maxRange			= 200;
			static constexpr	const ::gpk::u2_t				maxRangeSquared		= maxRange * maxRange;
			memcpy(PositionPrev.begin(), Particles.Position.begin(), Particles.Position.size() * sizeof(::gpk::SCoord3<::gpk::f2_t>));
			Particles.IntegrateSpeed(secondsLastFrame);
			for(::gpk::u2_t iShot = 0; iShot < Particles.Position.size(); ++iShot) {
				if (Particles.Position[iShot].LengthSquared() > maxRangeSquared)
					Remove(iShot--);
			}
			return 0;
		}
		::gpk::s2_t											Remove				(::gpk::u2_t iShot)			{
			Particles.Remove(iShot);
			PositionPrev		.remove_unordered(iShot);
			PositionDraw		.remove_unordered(iShot);
			return Brightness	.remove_unordered(iShot);
		}
	};

	struct SExplosion {
		::gpk::s2_t										IndexMesh;
		::gpk::array_pod<::gpk::SRange<::gpk::u1_t>>	Slices;
		::ssg::SParticles3							Particles;

		::gpk::s2_t											Update				(::gpk::f2_t secondsLastFrame)	{
			Particles.IntegrateSpeed(secondsLastFrame);
			for(::gpk::u2_t iShot = 0; iShot < Particles.Speed.size(); ++iShot) {
				::gpk::f2_t											& speed				= Particles.Speed[iShot];
				//speed										-= secondsLastFrame * (rand() % 16);
				speed										-= secondsLastFrame * ((0 > speed) ? (rand() % 16) * 5 : (rand() % 16));
				if (speed < -30)
					Remove(iShot--);
			}
			return 0;
		}
		::gpk::s2_t											Remove				(::gpk::u2_t iSlice)			{
			Particles.Remove(iSlice);
			return Slices.remove_unordered(iSlice);
		}
	};

	#pragma pack(push, 1)
	struct SEntityFlags {
		::gpk::s2_t												Padding						:1;
	};
	#pragma pack(pop)

	struct SEntity {
		::gpk::s2_t												Parent						;
		::gpk::s2_t												Geometry					;
		::gpk::s2_t												Transform					;
		::gpk::s2_t												Image						;
		::gpk::s2_t												Body						;
		SEntityFlags										Flags						;
		::gpk::array_pod<::gpk::u2_t>							Children					;
	};

	enum SHIP_PART_TYPE
		{ SHIP_PART_TYPE_CANNON		= 0
		, SHIP_PART_TYPE_WAFER
		, SHIP_PART_TYPE_GUN
		, SHIP_PART_TYPE_COIL
		, SHIP_PART_TYPE_SHIELD
		, SHIP_PART_TYPE_SILO
		, SHIP_PART_TYPE_TRACTOR
		, SHIP_PART_TYPE_COUNT
		};

	struct SShipPart {
		::gpk::s2_t												Entity	;
		::gpk::s2_t												Type	;
		::gpk::s2_t												Health	;
		::ssg::SShots										Shots	;
	};

	struct SShip {
		::gpk::s2_t												Entity	;
		::gpk::s2_t												Team	;
		::gpk::s2_t												Health	;
		::gpk::array_obj<::ssg::SShipPart>					Parts	;
	};

	enum CAMERA_MODE
		{ CAMERA_MODE_SKY			= 0
		, CAMERA_MODE_PERSPECTIVE
		, CAMERA_MODE_FOLLOW
		//, CAMERA_MODE_FRONT
		, CAMERA_MODE_COUNT
		};

	struct SShipScene	{
		::gpk::array_obj<::gpk::SGeometryQuads>				Geometry						= {};
		::gpk::array_obj<::gpk::SImage<::gpk::SColorBGRA>>	Image							= {};
		//::gpk::array_pod<::gpk::SMatrix4<float>>			ModelMatricesLocal				= {};
		::gpk::array_pod<::gpk::SMatrix4<::gpk::f2_t>>			ModelMatricesGlobal				= {};
		//::gpk::array_pod<::gpk::SModel3>					Transforms						= {};
		::gpk::SCamera										Camera[CAMERA_MODE_COUNT]		= {};
		::gpk::SCoord3	<::gpk::f2_t>								LightVector						= {0, -12, 0};
		::gpk::SMatrix4	<::gpk::f2_t>								MatrixProjection				= {};
		CAMERA_MODE											CameraMode						= CAMERA_MODE_PERSPECTIVE;
	};

	struct SSolarSystemDrawCache {
		::gpk::array_pod<::gpk::SCoord2<::gpk::s1_t>>			PixelCoords				;
		::gpk::array_pod<::gpk::STriangleWeights<::gpk::f2_t>>	PixelVertexWeights		;
		::gpk::array_pod<::gpk::SCoord3<::gpk::f2_t>>				LightPointsWorld		;
		::gpk::array_pod<::gpk::SColorBGRA>					LightColorsWorld		;
		::gpk::array_pod<::gpk::SCoord3<::gpk::f2_t>>				LightPointsModel		;
		::gpk::array_pod<::gpk::SColorBGRA>					LightColorsModel		;
	};

	struct SSolarSystem {
		::ssg::SShipScene									Scene							= {};
		::gpk::array_obj<::ssg::SEntity>					Entities						= {};
		::gpk::array_obj<::ssg::SShip>						Ships							= {};
		::gpk::SIntegrator3									ShipPhysics						= {};

		::ssg::SStars										Stars							= {};
		::ssg::SDebris										Debris							= {};
		::gpk::array_obj<::ssg::SExplosion>					Explosions						= {};

		::gpk::f3_t												AnimationTime					= 0;
		::gpk::f3_t												TimeScale						= 1;

		static constexpr const ::gpk::f3_t						RelativeSpeedTarget				= 20;
		::gpk::f3_t												RelativeSpeedCurrent			= -50;

		::gpk::SImage<::gpk::SColorBGRA>					BackgroundImage					= {};
		::gpk::b8_t												Slowing							= true;
		::gpk::s2_t													AccelerationControl				= 0;

		::gpk::u2_t											Stage							= 0;
		::gpk::u2_t											Score							= 0;
		::gpk::f3_t												CameraSwitchDelay				= 0;

		SSolarSystemDrawCache								DrawCache;
		::std::mutex										LockUpdate;
	};

	::gpk::s2_t													stageSetup						(::ssg::SSolarSystem & solarSystem);
	::gpk::s2_t													solarSystemSetup				(::ssg::SSolarSystem & solarSystem, ::gpk::SCoord2<::gpk::u2_t> windowSize);
	::gpk::s2_t													solarSystemDraw					(const ::ssg::SSolarSystem & solarSystem, ::ssg::SSolarSystemDrawCache & drawCache, ::std::mutex & lockUpdate, ::gpk::view_grid<::gpk::SColorBGRA> & targetPixels, ::gpk::view_grid<::gpk::u2_t> depthBuffer);
	::gpk::s2_t													solarSystemUpdate				(::ssg::SSolarSystem & solarSystem, ::gpk::f3_t secondsLastFrame, ::gpk::SCoord2<::gpk::u2_t> screenSize);
	::gpk::s2_t													solarSystemSetupBackgroundImage	(::gpk::SImage<::gpk::SColorBGRA> & backgroundImage, ::gpk::SCoord2<::gpk::u2_t> windowSize);
	::gpk::s2_t													setupStars						(SStars & stars, ::gpk::SCoord2<::gpk::u2_t> targetSize);
}

#endif // CED_DEMO_13_GAME_H_293874239874
