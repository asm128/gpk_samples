#include "gpk_engine_planetary_system.h"

#include "gpk_engine.h"

#include "gpk_model.h"
#include "gpk_particle.h"

#include "gpk_camera.h"

#ifndef SOLARSYSTEM_H_23627
#define SOLARSYSTEM_H_23627

namespace ssg 
{
	enum PLANET
		{ PLANET_MERCURY
		, PLANET_VENUS
		, PLANET_EARTH
		, PLANET_MARS
		, PLANET_JUPITER
		, PLANET_SATURN
		, PLANET_URANUS
		, PLANET_NEPTUNE
		, PLANET_PLUTO

		, PLANET_COUNT
		};

	struct SModelPivot {
		::gpk::n3f2_t						Scale							= {1, 1, 1};
		::gpk::n3f2_t						Position						= {};
	};

	struct SScene {
		::gpk::apod<::ssg::SModelPivot>		Pivot							= {};
		::gpk::apod<::gpk::m4f32>			Transform						= {};

		::gpk::SCameraPoints				Camera							= {};
	};

	struct SEntity {
		::gpk::s2_t								Parent						;
		::gpk::s2_t								Geometry					;
		::gpk::s2_t								Model						;
		::gpk::s2_t								Images						;
		::gpk::s2_t								Body						;
		::gpk::au2_t							Children					;
	};

	struct SDebris	{
		::gpk::bgra					Colors[4]			=
			{ {0x80, 0xAF, 0xFF, }
			, {0x40, 0xAF, 0xFF, }
			, {0x80, 0xCF, 0xFF, }
			//, {0x00, 0x00, 0xFF, }
			};
		::gpk::af2_t					Brightness			= {};
		::gpk::SParticles3			Particles			= {};

		::gpk::s2_t							Create				(const ::gpk::n3f2_t & position, const ::gpk::n3f2_t & direction, ::gpk::f2_t speed, ::gpk::f2_t brightness)	{
			Particles.Create(position, direction, speed);
			return Brightness.push_back(brightness);
		}
		::gpk::s2_t							SpawnSpherical		(::gpk::u2_t countDebris, const ::gpk::n3f2_t & position, ::gpk::f2_t speedDebris, ::gpk::f2_t brightness, ::gpk::f2_t offset)	{
			for(::gpk::u2_t iDebris = 0; iDebris < countDebris; ++iDebris) {
				::gpk::n3f2_t										direction				= {0, 1 * offset, 0};
				direction.RotateX(rand() * (::gpk::math_2pi / RAND_MAX));
				direction.RotateY(rand() * (::gpk::math_2pi / RAND_MAX));
				direction.RotateZ(rand() * (::gpk::math_2pi / RAND_MAX));
				const ::gpk::n3f2_t	newPosition		= position + direction;
				direction.Normalize();
				Create(newPosition, direction, speedDebris, brightness);
			}
			return 0;
		}
		::gpk::s2_t							Update				(::gpk::f3_t secondsLastFrame)	{
			Particles.IntegrateSpeed(secondsLastFrame);
			const ::gpk::f2_t											fLastFrame			= (::gpk::f2_t)secondsLastFrame;
			for(::gpk::u2_t iShot = 0; iShot < Particles.Position.size(); ++iShot) {
				::gpk::f2_t														& speed				= Particles.Speed		[iShot];
				::gpk::f2_t														& brightness 		= Brightness			[iShot];
				brightness												-= fLastFrame;
				speed													-= fLastFrame * (rand() % 16);
				if(brightness < 0) {
					Particles.Remove(iShot);
					Brightness.remove_unordered(iShot--);
				}
			}
			return 0;
		}
	};

	struct SSolarSystemGame : ::gpk::SPlanetarySystem {
		::gpk::SEngine							Engine;

		::ssg::SDebris							SunFire							= {};
		::ssg::SScene							Scene							= {};
		::gpk::aobj<::ssg::SEntity>				Entities						= {};
		::gpk::aobj<::gpk::gc8bgra>				Images							= {};
		::gpk::aobj<::gpk::SGeometryBuffers>	Geometries						= {};
	};

	::gpk::error_t		solarSystemSetup				(::ssg::SSolarSystemGame & sunsystem);
	::gpk::error_t		solarSystemUpdate				(::ssg::SSolarSystemGame & sunsystem, ::gpk::f3_t secondsLastFrame, ::gpk::pobj<::gpk::rtbgra8d32> & target);

} // namespace

#endif // SOLARSYSTEM_H_23627

// 08003451058 galicia