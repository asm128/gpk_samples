#include "Squad.h"
#include "Character.h"
#include "CharacterTile.h"
#include "PlayerControl.h"
#include "gpk_array_ptr.h"
#include "projects.h"


#ifndef __PLAYER_H__98213640926348273649827364987234698234__
#define __PLAYER_H__98213640926348273649827364987234698234__

namespace klib
{

#define DECLARE_EQUIP_TYPE(name)			\
	typedef SEquip<S##name> SEquip##name;	\
//	GDECLARE_POD(SEquip##name)

	DECLARE_EQUIP_TYPE(Profession	);
	DECLARE_EQUIP_TYPE(Weapon		);
	DECLARE_EQUIP_TYPE(Armor		);
	DECLARE_EQUIP_TYPE(Accessory	);
	DECLARE_EQUIP_TYPE(Vehicle		);
	DECLARE_EQUIP_TYPE(Facility		);
	DECLARE_EQUIP_TYPE(StageProp	);
	DECLARE_EQUIP_TYPE(Item			);
	DECLARE_EQUIP_TYPE(Tile			);

	struct STacticalPlayer { // can be AI or human.
		::gpk::s3_t													Money						= 2500000;
		::klib::SPlayerControl									Control						= {};
		::klib::SPlayerSelection								Selection					= {0, 0, -1, -1, -1};
		::klib::SSquad											Squad						= {};
		::klib::SCharacterResearch								Research					= {};
		::klib::SCharacterScore									Score						= {};
		::gpk::apod<::gpk::sc_t>								Name						= ::gpk::view_const_string{"Kasparov"};
		::gpk::array_obj<::gpk::pobj<::klib::CCharacter>>	Army						= {};
		//---------------
		::gpk::b8_t													SelectNextAgent				()													{
			::gpk::u2_t													count						= 0;
			const ::gpk::u2_t												maxCount					= Squad.Size;
			::gpk::s2_t														agent						= -1;
			do {
				Selection.PlayerUnit									= (Selection.PlayerUnit + 1) % maxCount;
				agent													= Squad.Agents[Selection.PlayerUnit];
			}
			while((count++) < maxCount
			  &&  (agent == -1 || 0 >= Army[agent]->Points.LifeCurrent.Health || Army[agent]->DidLoseTurn())
			);

			if(count >= maxCount
				&& (agent == -1 || 0 >= Army[agent]->Points.LifeCurrent.Health || Army[agent]->DidLoseTurn())
			)
				return false;

			Squad.TargetPositions[Selection.PlayerUnit] = Army[agent]->Position;
			return true;
		}
		::gpk::b8_t													SelectPreviousAgent			()													{
			::gpk::u2_t													count						= 0;
			const ::gpk::u2_t												maxCount					= Squad.Size;
			do {
				--Selection.PlayerUnit;
				if(Selection.PlayerUnit < 0)
					Selection.PlayerUnit							= ((::gpk::s1_t)maxCount-1);
			}
			while ((count++) < maxCount
				&& (Squad.Agents[Selection.PlayerUnit] == -1 || 0 >= Army[Squad.Agents[Selection.PlayerUnit]]->Points.LifeCurrent.Health || Army[Squad.Agents[Selection.PlayerUnit]]->DidLoseTurn())
			);

			if(count >= Squad.Size
				&& (Squad.Agents[Selection.PlayerUnit] == -1 || 0 >= Army[Squad.Agents[Selection.PlayerUnit]]->Points.LifeCurrent.Health || Army[Squad.Agents[Selection.PlayerUnit]]->DidLoseTurn())
			)
				return false;

			Squad.TargetPositions[Selection.PlayerUnit]		= Army[Squad.Agents[Selection.PlayerUnit]]->Position;
			return true;
		}
		::gpk::b8_t													IsAlive						()											const	{
			for(::gpk::u2_t iAgent = 0; iAgent < Squad.Size; iAgent++)
				if(Squad.Agents[iAgent] != -1 && Army[Squad.Agents[iAgent]]->IsAlive())
					return true;

			return false;
		}

		::gpk::b8_t													CanMove						()											const	{
			for(::gpk::u2_t iAgent = 0; iAgent < Squad.Size; iAgent++)
				if(Squad.Agents[iAgent] != -1 && Army[Squad.Agents[iAgent]]->CanMove())
					return true;

			return false;
		}
	};

	struct SGamePlayer { // can be AI or human.
		::klib::STacticalPlayer									Tactical					= {};
		::klib::SCharacterInventory								Inventory					= {};
		::klib::SPlayerProjects									Projects					= {};


		::gpk::array_obj<::klib::SEntityResearch>				ResearchablesValue			= {};	// These allow menus to select researchables by index. They're dynamically built every time a research is completed or a new item is acquired.
		::gpk::array_obj<::gpk::apod<::gpk::sc_t>>				ResearchablesText			= {};	// These allow menus to select researchables by index. They're dynamically built every time a research is completed or a new item is acquired.
		::gpk::array_obj<::klib::SEntityResearch>				ResearchedValue				= {};	// These allow menus to select researchables by index. They're dynamically built every time a research is completed or a new item is acquired.
		::gpk::array_obj<::gpk::apod<::gpk::sc_t>>				ResearchedText				= {};	// These allow menus to select researchables by index. They're dynamically built every time a research is completed or a new item is acquired.

		::gpk::array_obj<::klib::CDeadCharacter>				Memorial					= {};	// The memorial doesn't have any use during gameplay so I've left it as part of the player.
	};

	void											playerUpdateResearchLists			(const ::klib::SEntityTables & entityTables, ::klib::SGamePlayer & player);

	::gpk::b8_t											equipIfResearchedProfession			(::klib::SGameMessages& messages, ::klib::SGamePlayer& player, const ::klib::SEntityTables & entityTables, ::gpk::s2_t indexAgent, ::gpk::s1_t selectedChoice);
	::gpk::b8_t											equipIfResearchedWeapon				(::klib::SGameMessages& messages, ::klib::SGamePlayer& player, const ::klib::SEntityTables & entityTables, ::gpk::s2_t indexAgent, ::gpk::s1_t selectedChoice);
	::gpk::b8_t											equipIfResearchedArmor				(::klib::SGameMessages& messages, ::klib::SGamePlayer& player, const ::klib::SEntityTables & entityTables, ::gpk::s2_t indexAgent, ::gpk::s1_t selectedChoice);
	::gpk::b8_t											equipIfResearchedAccessory			(::klib::SGameMessages& messages, ::klib::SGamePlayer& player, const ::klib::SEntityTables & entityTables, ::gpk::s2_t indexAgent, ::gpk::s1_t selectedChoice);

	::gpk::b8_t											restrictedProfession				(::klib::SGameMessages& messages, ::klib::SGamePlayer& player, const ::klib::SEntityTables & tables, ::gpk::s2_t indexAgent, ::gpk::s1_t selectedChoice);
	::gpk::b8_t											restrictedWeapon					(::klib::SGameMessages& messages, ::klib::SGamePlayer& player, const ::klib::SEntityTables & tables, ::gpk::s2_t indexAgent, ::gpk::s1_t selectedChoice);
	::gpk::b8_t											restrictedArmor						(::klib::SGameMessages& messages, ::klib::SGamePlayer& player, const ::klib::SEntityTables & tables, ::gpk::s2_t indexAgent, ::gpk::s1_t selectedChoice);
	::gpk::b8_t											restrictedAccessory					(::klib::SGameMessages& messages, ::klib::SGamePlayer& player, const ::klib::SEntityTables & tables, ::gpk::s2_t indexAgent, ::gpk::s1_t selectedChoice);
} // namespace

#endif // __PLAYER_H__98213640926348273649827364987234698234__
