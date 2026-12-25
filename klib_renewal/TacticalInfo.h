#include "Squad.h"
#include "EntityImpl.h"
#include "PlayerControl.h"
#include "TacticalTile.h"

#include "gpk_n3.h"

#ifndef __TACTICALINFO_H__9238640297346098273469823746982__
#define __TACTICALINFO_H__9238640297346098273469823746982__

namespace klib
{
#pragma pack(push, 1)

	// This struct holds both the tile coordinate as integers and the floating point vector indicating the position inside the tile.
	// This is done this way for simplifying a bunch of operations for which we only need the integer part
	// while improving the precision of the floating point values by only requiring them to represent a value between 0 and 1 for a very small distance.
	struct STacticalCoord {
		::gpk::n3<::gpk::s2_t>									Cell											;	// Position in tile map.
		::gpk::n3f2_t									Offset											;	// Position between 0 and 1 relative to the tile.

		::gpk::b8_t													operator==										(const STacticalCoord& other)			const	noexcept	{
			return	(Cell.x		== other.Cell.x	)
				 && (Cell.y		== other.Cell.y	)
				 && (Cell.z		== other.Cell.z	)
				 && (Offset.x	== Offset.x		)
				 && (Offset.y	== Offset.y		)
				 && (Offset.z	== Offset.z		);
		}
	};

	struct SBulletPoints {
		SEntityGrade											Tech											;
		ATTACK_EFFECT											Effect											;
		COMBAT_STATUS											StatusInflict									;
		::gpk::s2_t													Damage											;
		SLifePoints												DirectDamage									;
		::gpk::s2_t													Level											;

		constexpr ::gpk::b8_t											operator==										(const SBulletPoints& other)			const	noexcept	{
			return Tech					== other.Tech
				&& Effect				== other.Effect
				&& StatusInflict		== other.StatusInflict
				&& Damage				== other.Damage
				&& DirectDamage			== other.DirectDamage
				&& Level				== other.Level
			;
		}
	};

	struct SBullet {
		STacticalCoord											Position										;
		::gpk::n3f2_t									Direction										;
		STileCharacter											Shooter											;
		SBulletPoints											Points											;

		::gpk::b8_t													operator==										(const SBullet& other)					const	noexcept	{
			const ::gpk::b8_t													bResult											=
				(Position			== other.Position		)
			 && (Direction.x		== other.Direction.x	)
			 && (Direction.y		== other.Direction.y	)
			 && (Direction.z		== other.Direction.z	)
			 && (Shooter			== other.Shooter		)
			 && (Points				== other.Points)
			;

			return bResult;
		}
	};

	struct SAOE {
		STacticalCoord											Position										;	// AOE Center
		::gpk::f3_t													RadiusOrHalfSize								;	// For both radial AOE and square/cube AOE.
		STileCharacter											Caster											;	// We need to keep track of the one who spanwed this AOE in order to enable a variety of operations such as creating AOE that affect only a given character or team.
		SEntityFlags											Flags											;	// Can be status immunity, status inflict, attack effect, defend effect or passive effect and the allowance of tech, attack types and entity grades.
		COMBAT_STATUS											StatusInflict									;
		::gpk::u0_t													Level											;
		::gpk::u0_t													TurnsLeft										;

		::gpk::b8_t													operator==										(const SAOE& other)						const	noexcept	{
			const ::gpk::b8_t													bResult											=
				(Position			== other.Position)
			 && (RadiusOrHalfSize	== other.RadiusOrHalfSize)
			 && (Caster				== other.Caster)
			 && (Flags				== other.Flags)
			 && (StatusInflict		== other.StatusInflict)
			 && (Level				== other.Level)
			 && (TurnsLeft			== other.TurnsLeft)
			;

			return bResult;
		}
	};
#pragma pack(pop)
	struct SMapShots {
		::gpk::array_pod<::klib::SBullet>					Bullet											= {};
		::gpk::array_pod<::gpk::n3<::gpk::s2_t>>			Coords											= {};
	};

	struct SMapInventory {
		::gpk::array_pod<::klib::SProfession>				Profession										= {};
		::gpk::array_pod<::klib::SAccessory	>				Accessory										= {};
		::gpk::array_pod<::klib::SArmor		>				Armor											= {};
		::gpk::array_pod<::klib::SWeapon	>				Weapon											= {};
		::gpk::array_pod<::klib::SVehicle	>				Vehicle											= {};
		::gpk::array_pod<::klib::SFacility	>				Facility										= {};
		::gpk::array_pod<::klib::SStageProp	>				StageProp										= {};
		::gpk::array_pod<::klib::SItem		>				Items											= {};

		::gpk::array_pod<::gpk::n3<::gpk::s2_t>>			CoordsProfession								= {};
		::gpk::array_pod<::gpk::n3<::gpk::s2_t>>			CoordsAccessory									= {};
		::gpk::array_pod<::gpk::n3<::gpk::s2_t>>			CoordsArmor										= {};
		::gpk::array_pod<::gpk::n3<::gpk::s2_t>>			CoordsWeapon									= {};
		::gpk::array_pod<::gpk::n3<::gpk::s2_t>>			CoordsVehicle									= {};
		::gpk::array_pod<::gpk::n3<::gpk::s2_t>>			CoordsFacility									= {};
		::gpk::array_pod<::gpk::n3<::gpk::s2_t>>			CoordsStageProp									= {};
		::gpk::array_pod<::gpk::n3<::gpk::s2_t>>			CoordsItems										= {};
	};

	// We need a way to identify the local player type in the player array. Other types don't really matter because they are used depending on the user's choice.
	GDEFINE_ENUM_TYPE(PLAYER_INDEX, ::gpk::s0_t);
	GDEFINE_ENUM_VALUE(PLAYER_INDEX, USER, 0);
#pragma pack(push, 1)
	struct STacticalSetup {
		::gpk::u3_t													Seed				;//= 15731;
		::gpk::u2_t													TotalPlayers		;//= 0;
		::gpk::u2_t													TotalTeams			;//= 0;
		::gpk::array_static<PLAYER_INDEX	, MAX_TACTICAL_PLAYERS>	Players				;//= {};
		::gpk::array_static<SPlayerControl	, MAX_TACTICAL_PLAYERS>	Controls			;//= {};
		::gpk::array_static<TEAM_TYPE		, MAX_TACTICAL_PLAYERS>	TeamPerPlayer		;//= {};
		::gpk::array_static<::gpk::s0_t			, MAX_TACTICAL_PLAYERS>	PlayerCountPerTeam	;//= {};
		::gpk::array_static<::gpk::u0_t			, MAX_TACTICAL_PLAYERS>	SquadSize			;//= {};
		::gpk::s0_t														PlayersPerTeam		[MAX_TACTICAL_PLAYERS][MAX_TACTICAL_PLAYERS];//= {};

		void														Clear											()															{
			Seed														= 15731;
			TotalPlayers												= 0;
			TotalTeams													= 0;
			memset(PlayersPerTeam, -1, sizeof(::gpk::s0_t) * MAX_TACTICAL_PLAYERS * MAX_TACTICAL_PLAYERS);

			memset(Players				.begin(), -1, sizeof(PLAYER_INDEX	) * Players				.size());
			memset(Controls				.begin(),  0, sizeof(SPlayerControl	) * Controls			.size());
			memset(TeamPerPlayer		.begin(), -1, sizeof(TEAM_TYPE		) * TeamPerPlayer		.size());
			memset(PlayerCountPerTeam	.begin(),  0, sizeof(::gpk::s0_t			) * PlayerCountPerTeam	.size());
			memset(SquadSize			.begin(),  0, sizeof(::gpk::u0_t		) * SquadSize			.size());
		};
	};
#pragma pack(pop)

	struct SMapAOE {
		::gpk::apod<SAOE>			AOE						= {};
		::gpk::apod<::gpk::n3s2_t>	Coords					= {};
	};

	struct STacticalBoard {
		::klib::SMapShots			Shots				= {};
		::klib::SMapAOE				AreaOfEffect		= {};
		::klib::SGameTiles			Tiles				= {};

		inline	::gpk::s2_t				Resize				(::gpk::n2<::gpk::u2_t> newSize)	{ return Tiles.Resize(newSize); }
		void						Clear				()								{
			Tiles.Clear();
			Shots						= {};
			AreaOfEffect				= {};
		};
	};

	stacxpr	::gpk::u2_t		GAME_MAP_DEPTH		= 36;
	stacxpr	::gpk::u2_t		GAME_MAP_WIDTH		= GAME_MAP_DEPTH * 2;

	// This structure holds all the data that is only valid once we enter the tactical mode and that is of no use outside of it.
	struct STacticalInfo {
		STacticalSetup			Setup											= {};
		::gpk::s0_t					CurrentPlayer									= -1;	// this is an index to the local "Players" member (not SGame::Players!)
		::gpk::s0_t					CurrentTeam										= -1;	// this is an index to the local "Players" member (not SGame::Players!)
		::gpk::s0_t					CurrentPlayerPerTeam	[MAX_TACTICAL_PLAYERS]	= {};
		SAgentsReference		AgentsInTeamSight		[MAX_TACTICAL_PLAYERS]	= {};
		STacticalBoard			Board											= {};
		SMapInventory			Drops											= {};

		inline	::gpk::s2_t			ResizeBoard		(::gpk::n2u2_t newSize)							{ Board.Resize(newSize); }
		::gpk::b8_t					AddBullet		(const SBullet & newBullet)									{
			Board.Shots.Bullet.push_back(newBullet);
			Board.Shots.Coords.push_back(newBullet.Position.Cell);
			return true;
		}

		::gpk::b8_t					AddAOE			(const SAOE & newAOE)										{
			Board.AreaOfEffect.AOE		.push_back(newAOE);
			Board.AreaOfEffect.Coords	.push_back(newAOE.Position.Cell);
			return true;
		}

		void					Clear			()															{
			Setup.Clear();
			CurrentPlayer			= -1;
			CurrentTeam				= -1;
			Drops					= SMapInventory();
			memset(CurrentPlayerPerTeam	, -1, sizeof(::gpk::s0_t				) * ::gpk::size(CurrentPlayerPerTeam	));
			memset(AgentsInTeamSight	,  0, sizeof(SAgentsReference	) * ::gpk::size(AgentsInTeamSight		));
			Board.Clear();
		}

		::gpk::b8_t					HasDrops		(const ::gpk::n3s2_t & coord)	const	noexcept	{
			return ( (Board.Tiles.Entities.Coins[coord.z][coord.x] != 0)
				|| (-1) != Drops.CoordsProfession	.find(coord)
				|| (-1) != Drops.CoordsWeapon		.find(coord)
				|| (-1) != Drops.CoordsArmor		.find(coord)
				|| (-1) != Drops.CoordsAccessory	.find(coord)
				|| (-1) != Drops.CoordsVehicle		.find(coord)
				|| (-1) != Drops.CoordsFacility		.find(coord)
				|| (-1) != Drops.CoordsStageProp	.find(coord)
				|| (-1) != Drops.CoordsItems		.find(coord)
				);
		}
	};

};

#endif // __TACTICALINFO_H__9238640297346098273469823746982__
