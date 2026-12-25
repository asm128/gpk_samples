#include "StageProp.h"

#include "klib_grid.h"
#include "klib_ascii_reference.h"

#include "gpk_image.h"

#ifndef __TACTICALTILE_H__9238402734628937234__
#define __TACTICALTILE_H__9238402734628937234__

namespace klib
{
#pragma pack(push, 1)
	struct STopologyDetail {
				::gpk::s0_t												Smooth			;
				::gpk::s0_t												Sharp			;
				::gpk::s0_t												Collision		;
	};

	// The difference between SItemTile and SEntity is that SEntity member values must be always valid whereas these can be -1.
	// Setting IndexDefinition to -1 will effectively disable the tile whereas setting only Modifier or Level to -1 must default to 0 when converting to an SEntity.
	struct STileProp {
				::gpk::s0_t												Definition		;
				::gpk::s0_t												Modifier		;
				::gpk::s0_t												Level			;
				::gpk::s0_t												Owner			;
	};

#pragma pack(pop)

	struct STileGeometry {
				::gpk::f2_t												fHeight[4]		;		// west->east, north->south ordering
				::gpk::s1_t												Flags			;		// GND v <= 1.5 // maybe a color key? a terrain property? We're going to use it to tell if the triangle is inverted.
	};

	struct STerrainTiles {
				::gpk::img<::klib::STileGeometry	>			Geometry;
				::gpk::img<::klib::STopologyDetail	>			Topology;

		inline	::gpk::s2_t												Resize			(::gpk::n2<::gpk::u2_t> newSize)											{
			Geometry.resize(newSize, {});
			return Topology.resize(newSize, {});
		}
		inline	void												Clear			()											{
			::klib::clearGrid(Geometry.View, {});
			::klib::clearGrid(Topology.View, {});
		}
	};

	struct SEntityTiles {
				::gpk::img<STileCharacter	>	Agents	;
				::gpk::img<STileProp		>	Props	;
				::gpk::img<::gpk::s3_t			>	Coins	;

		inline	::gpk::s2_t												Resize			(::gpk::n2<::gpk::u2_t> newSize)											{
			Agents	.resize(newSize, {(::klib::TEAM_TYPE)-1, -1, -1, -1} );
			Props	.resize(newSize, {-1, -1, -1, -1});
			return Coins	.resize(newSize, 0);
		}
		inline	void												Clear			()											{
			::klib::clearGrid(Agents.View, {(::klib::TEAM_TYPE)-1, -1, -1, -1} );
			::klib::clearGrid(Props	.View, {-1, -1, -1, -1} );
			::klib::clearGrid(Coins	.View, 0LL);
		}
	};

	struct SGameTiles {
				::klib::STerrainTiles								Terrain ;
				::klib::SEntityTiles								Entities;

		inline	::gpk::s2_t												Resize			(::gpk::n2<::gpk::u2_t> newSize)											{
			Terrain.Resize(newSize);
			return Entities.Resize(newSize);
		}
#define TILE_SCALE 16
#define FULL_COVER_HEIGHT		(TILE_SCALE-(TILE_SCALE>>2))
#define PARTIAL_COVER_HEIGHT	(TILE_SCALE>>1)
				::gpk::b8_t												IsTileAvailable	(::gpk::s2_t x, ::gpk::s2_t z)	const				{
			return	Entities.Agents		[z][x].AgentIndex	== -1
				&&	Entities.Props		[z][x].Level		== -1
				&&	Terrain.Topology	[z][x].Sharp									< PARTIAL_COVER_HEIGHT
				&&	Terrain.Topology	[z][x].Smooth									< PARTIAL_COVER_HEIGHT
				&&	(Terrain.Topology	[z][x].Smooth + Terrain.Topology[z][x].Sharp)	< PARTIAL_COVER_HEIGHT
				;
		}

		inline	void												Clear			()											{
			Entities.Clear();
			Terrain	.Clear();
		}
	};

			::gpk::sc_t												getASCIIWall	(const ::gpk::view<const ::klib::SEntityRecord<::klib::SStageProp>> definitions, const ::gpk::grid<const STileProp> & propGrid, ::gpk::s2_t x, ::gpk::s2_t z);
};


#endif // __TACTICALTILE_H__9238402734628937234__
