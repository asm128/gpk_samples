#include "gpk_enum.h"

#ifndef __CHARACTER_TILE_H__2986498276489273469827346982734__
#define __CHARACTER_TILE_H__2986498276489273469827346982734__

namespace klib
{
#pragma pack(push, 1)

	GDEFINE_ENUM_TYPE(TEAM_TYPE, ::gpk::s0_t);
	GDEFINE_ENUM_VALUE(TEAM_TYPE, SPECTATOR	,  0);
	GDEFINE_ENUM_VALUE(TEAM_TYPE, CIVILIAN	,  1);
	GDEFINE_ENUM_VALUE(TEAM_TYPE, ENEMY		,  2);
	GDEFINE_ENUM_VALUE(TEAM_TYPE, ALLY		,  3);
	GDEFINE_ENUM_VALUE(TEAM_TYPE, CUSTOM_0	,  4);
	GDEFINE_ENUM_VALUE(TEAM_TYPE, CUSTOM_1	,  5);
	GDEFINE_ENUM_VALUE(TEAM_TYPE, CUSTOM_2	,  6);
	GDEFINE_ENUM_VALUE(TEAM_TYPE, CUSTOM_3	,  7);
	GDEFINE_ENUM_VALUE(TEAM_TYPE, CUSTOM_4	,  8);
	GDEFINE_ENUM_VALUE(TEAM_TYPE, CUSTOM_5	,  9);
	GDEFINE_ENUM_VALUE(TEAM_TYPE, CUSTOM_6	, 10);
	GDEFINE_ENUM_VALUE(TEAM_TYPE, CUSTOM_7	, 11);
	
						::gpk::b8_t				isRelevantTeam				(TEAM_TYPE teamId);

	// Stores team, player slot, squad and agent in squad.
	struct STileCharacter {
							TEAM_TYPE			TeamId		;
							::gpk::s0_t				PlayerIndex	;
							::gpk::s0_t				SquadIndex	;
							::gpk::s0_t				AgentIndex	;

		inline constexpr	::gpk::b8_t				operator ==				(const STileCharacter& other)	const	noexcept	{ return TeamId == other.TeamId && PlayerIndex == other.PlayerIndex && SquadIndex == other.SquadIndex && AgentIndex == other.AgentIndex; }
	};
#pragma pack(pop)
} // namespace

#endif // __CHARACTER_TILE_H__2986498276489273469827346982734__