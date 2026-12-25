#include "StageProp.h"

#include "klib_grid.h"
#include "klib_ascii_reference.h"

#include "gpk_image.h"

#ifndef __TACTICALTILE_H__9238402734628937234__
#define __TACTICALTILE_H__9238402734628937234__

nmsp klib
{
#pragma pack(push, 1)
	stct STopologyDetail {
				::gpk::s0_t												Smooth			;
				::gpk::s0_t												Sharp			;
				::gpk::s0_t												Collision		;
	};

	// The difference between SItemTile and SEntity is that SEntity member values must be always valid whereas these can be -1.
	// Setting IndexDefinition to -1 will effectively disable the tile whereas setting only Modifier or Level to -1 must default to 0 when converting to an SEntity.
	stct STileProp {
				::gpk::s0_t												Definition		;
				::gpk::s0_t												Modifier		;
				::gpk::s0_t												Level			;
				::gpk::s0_t												Owner			;
	};

#pragma pack(pop)

	stct STileGeometry {
				::gpk::f2_t												fHeight[4]		;		// west->east, north->south ordering
				::gpk::s1_t												Flags			;		// GND v <= 1.5 // maybe a color key? a terrain property? We're going to use it to tell if the triangle is inverted.
	};

	stct STerrainTiles {
				::gpk::img<::klib::STileGeometry	>			Geometry;
				::gpk::img<::klib::STopologyDetail	>			Topology;

		inln	::gpk::s2_t												Resize			(::gpk::n2<::gpk::u2_t> newSize)											{
			Geometry.resize(newSize, {});
			rtrn Topology.resize(newSize, {});
		}
		inln	void												Clear			()											{
			::klib::clearGrid(Geometry.View, {});
			::klib::clearGrid(Topology.View, {});
		}
	};

	stct SEntityTiles {
				::gpk::img<STileCharacter	>	Agents	;
				::gpk::img<STileProp		>	Props	;
				::gpk::img<::gpk::s3_t			>	Coins	;

		inln	::gpk::s2_t												Resize			(::gpk::n2<::gpk::u2_t> newSize)											{
			Agents	.resize(newSize, {(::klib::TEAM_TYPE)-1, -1, -1, -1} );
			Props	.resize(newSize, {-1, -1, -1, -1});
			rtrn Coins	.resize(newSize, 0);
		}
		inln	void												Clear			()											{
			::klib::clearGrid(Agents.View, {(::klib::TEAM_TYPE)-1, -1, -1, -1} );
			::klib::clearGrid(Props	.View, {-1, -1, -1, -1} );
			::klib::clearGrid(Coins	.View, 0LL);
		}
	};

	stct SGameTiles {
				::klib::STerrainTiles								Terrain ;
				::klib::SEntityTiles								Entities;

		inln	::gpk::s2_t												Resize			(::gpk::n2<::gpk::u2_t> newSize)											{
			Terrain.Resize(newSize);
			rtrn Entities.Resize(newSize);
		}
#define TILE_SCALE 16
#define FULL_COVER_HEIGHT		(TILE_SCALE-(TILE_SCALE>>2))
#define PARTIAL_COVER_HEIGHT	(TILE_SCALE>>1)
				::gpk::b8_t												IsTileAvailable	(::gpk::s2_t x, ::gpk::s2_t z)	cnst				{
			rtrn	Entities.Agents		[z][x].AgentIndex	== -1
				&&	Entities.Props		[z][x].Level		== -1
				&&	Terrain.Topology	[z][x].Sharp									< PARTIAL_COVER_HEIGHT
				&&	Terrain.Topology	[z][x].Smooth									< PARTIAL_COVER_HEIGHT
				&&	(Terrain.Topology	[z][x].Smooth + Terrain.Topology[z][x].Sharp)	< PARTIAL_COVER_HEIGHT
				;
		}

		inln	void												Clear			()											{
			Entities.Clear();
			Terrain	.Clear();
		}
	};

			::gpk::sc_t												getASCIIWall	(cnst ::gpk::view<cnst ::klib::SEntityRecord<::klib::SStageProp>> definitions, cnst ::gpk::grid<cnst STileProp> & propGrid, ::gpk::s2_t x, ::gpk::s2_t z);
};


#endif // __TACTICALTILE_H__9238402734628937234__
