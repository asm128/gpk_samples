#include "Game.h"
#include "StageProp.h"

#include "klib_ascii_reference.h"

#ifndef __TACTICAL_DRAW_H__2309748209346029374609821764__
#define __TACTICAL_DRAW_H__2309748209346029374609821764__

namespace klib
{
	GDEFINE_ENUM_TYPE (TILE_SIDE, ::gpk::u0_t)
	GDEFINE_ENUM_VALUE(TILE_SIDE, LEFT	, 0x01);
	GDEFINE_ENUM_VALUE(TILE_SIDE, RIGHT	, 0x02);
	GDEFINE_ENUM_VALUE(TILE_SIDE, BACK	, 0x04);
	GDEFINE_ENUM_VALUE(TILE_SIDE, FRONT	, 0x08);
	GDEFINE_ENUM_VALUE(TILE_SIDE, DOWN	, 0x10);
	GDEFINE_ENUM_VALUE(TILE_SIDE, UP	, 0x20);

#define TILE_SIDE_BOTTOM				TILE_SIDE_DOWN
#define TILE_SIDE_TOP					TILE_SIDE_UP

	struct STileASCIIWalls {
		::gpk::sc_t								Vertical					;
		::gpk::sc_t								Horizontal					;
		::gpk::sc_t								CornerTopLeft				;
		::gpk::sc_t								CornerTopRight				;
		::gpk::sc_t								CornerBottomLeft			;
		::gpk::sc_t								CornerBottomRight			;
		::gpk::sc_t								ConnectionVerticalLeft		;
		::gpk::sc_t								ConnectionVerticalRight		;
		::gpk::sc_t								ConnectionHorizontalUp		;
		::gpk::sc_t								ConnectionHorizontalDown	;
		::gpk::sc_t								ConnectionCross				;
	};

	struct STileASCIITopology {
		::gpk::sc_t								HeightNonBlockingSmooth		;
		::gpk::sc_t								HeightNonBlockingSharp		;
		::gpk::sc_t								HeightNonBlockingCombined	;
		::gpk::sc_t								HeightPartialSmooth			;
		::gpk::sc_t								HeightPartialSharp			;
		::gpk::sc_t								HeightPartialCombined		;
		::gpk::sc_t								HeightFullSmooth			;
		::gpk::sc_t								HeightFullSharp 			;
		::gpk::sc_t								HeightFullCombined 			;
	};

	struct STileASCIIGender {
		::gpk::sc_t								Male						;
		::gpk::sc_t								Female						;
		::gpk::sc_t								Hermaphrodite				;
	};

	struct STileASCII {
		::gpk::sc_t								Unexplored					;
		::gpk::sc_t								Ally						;
		::gpk::sc_t								Enemy						;
		::gpk::sc_t								Chest						;
		::gpk::sc_t								Coins						;
		::klib::STileASCIIGender			Gender						;
		::klib::STileASCIIWalls				WallsThin					;
		::klib::STileASCIIWalls				WallsThick					;
		::klib::STileASCIITopology			Topology					;
	};

	::gpk::u1_t							getPlayerColor				( const ::klib::STacticalInfo& tacticalInfo, const ::klib::STacticalPlayer& boardPlayer, ::gpk::s0_t indexBoardPlayer, ::gpk::s0_t indexPlayerViewer, ::gpk::b8_t bIsSelected );

	struct SStatusColor {
		::gpk::s0_t								Bright	;//: 4;
		::gpk::s0_t								Dark	;//: 4;

											SStatusColor
			(	::gpk::s0_t			bright	= ::klib::ASCII_COLOR_INDEX_WHITE
			,	::gpk::s0_t			dark	= ::klib::ASCII_COLOR_INDEX_BLACK
			)
			: Bright	(bright	)
			, Dark		(dark	)
		{}
	};

	template<typename _T>
	::gpk::s2_t									getBitIndex				(const _T& bitToFind, ::gpk::s2_t maxCount)																																						{
		static const ::gpk::s2_t						typeSizeInBits			= sizeof(_T)*8;
		maxCount = (maxCount > typeSizeInBits) ? typeSizeInBits : maxCount;
		for(::gpk::s2_t i = 0; i < maxCount; ++i)
			if( ::gpk::bit_true(bitToFind, (_T)(1ULL << i)) )
				return i;
		return -1;
	}

	template<::gpk::uP_t _StatusCount>
	::gpk::s2_t									initStatusColors		(::klib::SStatusColor (&statusColors)[_StatusCount])																																				{
		::gpk::s2_t										nBitIndex;
		// Stun
		nBitIndex			= ::klib::getBitIndex(COMBAT_STATUS_FROZEN		, MAX_COMBAT_STATUS_COUNT); statusColors[nBitIndex] = {::klib::ASCII_COLOR_INDEX_DARKGREY		, ::klib::ASCII_COLOR_INDEX_WHITE		};
		nBitIndex			= ::klib::getBitIndex(COMBAT_STATUS_PANIC		, MAX_COMBAT_STATUS_COUNT); statusColors[nBitIndex] = {::klib::ASCII_COLOR_INDEX_DARKGREY		, (::gpk::s0_t)::klib::ASCII_COLOR_INDEX_ORANGE		};
		nBitIndex			= ::klib::getBitIndex(COMBAT_STATUS_SLEEP		, MAX_COMBAT_STATUS_COUNT); statusColors[nBitIndex] = {::klib::ASCII_COLOR_INDEX_DARKGREY		, ::klib::ASCII_COLOR_INDEX_BLACK		};
		nBitIndex			= ::klib::getBitIndex(COMBAT_STATUS_STUN		, MAX_COMBAT_STATUS_COUNT); statusColors[nBitIndex] = {::klib::ASCII_COLOR_INDEX_DARKGREY		, ::klib::ASCII_COLOR_INDEX_DARKRED		};
		nBitIndex			= ::klib::getBitIndex(COMBAT_STATUS_SHOCK		, MAX_COMBAT_STATUS_COUNT); statusColors[nBitIndex] = {::klib::ASCII_COLOR_INDEX_DARKGREY		, ::klib::ASCII_COLOR_INDEX_CYAN		};
		nBitIndex			= ::klib::getBitIndex(COMBAT_STATUS_PETRIFY		, MAX_COMBAT_STATUS_COUNT); statusColors[nBitIndex] = {::klib::ASCII_COLOR_INDEX_DARKGREY		, ::klib::ASCII_COLOR_INDEX_GREEN		};
		nBitIndex			= ::klib::getBitIndex(COMBAT_STATUS_CHARMED		, MAX_COMBAT_STATUS_COUNT); statusColors[nBitIndex] = {::klib::ASCII_COLOR_INDEX_DARKGREY		, ::klib::ASCII_COLOR_INDEX_MAGENTA		};
		nBitIndex			= ::klib::getBitIndex(COMBAT_STATUS_BERSERK		, MAX_COMBAT_STATUS_COUNT); statusColors[nBitIndex] = {::klib::ASCII_COLOR_INDEX_DARKGREY		, ::klib::ASCII_COLOR_INDEX_YELLOW		};
		// Poison damage
		nBitIndex			= ::klib::getBitIndex(COMBAT_STATUS_BLEEDING	, MAX_COMBAT_STATUS_COUNT); statusColors[nBitIndex] = {::klib::ASCII_COLOR_INDEX_GREEN			, ::klib::ASCII_COLOR_INDEX_RED			};
		nBitIndex			= ::klib::getBitIndex(COMBAT_STATUS_POISON		, MAX_COMBAT_STATUS_COUNT); statusColors[nBitIndex] = {::klib::ASCII_COLOR_INDEX_GREEN			, ::klib::ASCII_COLOR_INDEX_DARKGREEN	};
		// Shieldable damage
		nBitIndex			= ::klib::getBitIndex(COMBAT_STATUS_BURN		, MAX_COMBAT_STATUS_COUNT); statusColors[nBitIndex] = {::klib::ASCII_COLOR_INDEX_RED			, ::klib::ASCII_COLOR_INDEX_DARKRED		};
		nBitIndex			= ::klib::getBitIndex(COMBAT_STATUS_FREEZING	, MAX_COMBAT_STATUS_COUNT); statusColors[nBitIndex] = {::klib::ASCII_COLOR_INDEX_RED			, ::klib::ASCII_COLOR_INDEX_WHITE		};
		// Debuff
		nBitIndex			= ::klib::getBitIndex(COMBAT_STATUS_WEAKNESS	, MAX_COMBAT_STATUS_COUNT); statusColors[nBitIndex] = {::klib::ASCII_COLOR_INDEX_BLUE			, ::klib::ASCII_COLOR_INDEX_BLACK		};
		nBitIndex			= ::klib::getBitIndex(COMBAT_STATUS_SLOW		, MAX_COMBAT_STATUS_COUNT); statusColors[nBitIndex] = {::klib::ASCII_COLOR_INDEX_BLUE			, ::klib::ASCII_COLOR_INDEX_DARKRED		};
		nBitIndex			= ::klib::getBitIndex(COMBAT_STATUS_BULLIED		, MAX_COMBAT_STATUS_COUNT); statusColors[nBitIndex] = {::klib::ASCII_COLOR_INDEX_BLUE			, ::klib::ASCII_COLOR_INDEX_DARKMAGENTA	};
		nBitIndex			= ::klib::getBitIndex(COMBAT_STATUS_DRUNK		, MAX_COMBAT_STATUS_COUNT); statusColors[nBitIndex] = {::klib::ASCII_COLOR_INDEX_BLUE			, ::klib::ASCII_COLOR_INDEX_GREEN		};
		nBitIndex			= ::klib::getBitIndex(COMBAT_STATUS_BLIND		, MAX_COMBAT_STATUS_COUNT); statusColors[nBitIndex] = {::klib::ASCII_COLOR_INDEX_BLUE			, ::klib::ASCII_COLOR_INDEX_WHITE		};
		//
		nBitIndex			= ::klib::getBitIndex(COMBAT_STATUS_RAGE		, MAX_COMBAT_STATUS_COUNT); statusColors[nBitIndex] = {(::gpk::s0_t)::klib::ASCII_COLOR_INDEX_ORANGE			, ::klib::ASCII_COLOR_INDEX_GREEN		};
		nBitIndex			= ::klib::getBitIndex(COMBAT_STATUS_INVISIBLE	, MAX_COMBAT_STATUS_COUNT); statusColors[nBitIndex] = {(::gpk::s0_t)::klib::ASCII_COLOR_INDEX_ORANGE			, ::klib::ASCII_COLOR_INDEX_WHITE		};

		nBitIndex			= ::klib::getBitIndex(COMBAT_STATUS_BLACKOUT	, MAX_COMBAT_STATUS_COUNT); statusColors[nBitIndex] = {::klib::ASCII_COLOR_INDEX_WHITE			, ::klib::ASCII_COLOR_INDEX_BLACK		};
		return 0;
	}

	::gpk::u1_t								getStatusColor			(::klib::COMBAT_STATUS status, ::gpk::b8_t bSwap, ::gpk::u1_t defaultColor);
	void									boardToDisplay			(::klib::SGame& instanceGame, const STacticalBoard& board, ::gpk::gchar display, ::gpk::gu16 textAttributes, ::gpk::s0_t indexBoardPlayer	, TEAM_TYPE teamId, const SPlayerSelection & selection, ::gpk::b8_t bFogOfWar);
	void									drawTacticalBoard		(::klib::SGame& instanceGame, STacticalInfo& tacticalInfo, ::gpk::gchar display, ::gpk::gu16 textAttributes, ::gpk::s0_t playerIndex		, TEAM_TYPE teamId, const SPlayerSelection & selection, ::gpk::b8_t bFogOfWar);
}

#endif // __TACTICAL_DRAW_H__2309748209346029374609821764__
