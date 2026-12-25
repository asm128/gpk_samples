#include "Entity.h"
#include "EntityPoints.h"

#include "CharacterPoints.h"

#include "gpk_n3.h"

#ifndef __GAMEBASE_H__98236498027346892734689273__
#define __GAMEBASE_H__98236498027346892734689273__

nmsp klib
{
#pragma pack(push, 1)
	stct SCharacterEquip {
		::klib::SWeapon									Weapon					= {0,0,1,-1};	// Index, ModifierIndex, Level
		::klib::SAccessory								Accessory				= {0,0,1,-1};	// Index, ModifierIndex, Level
		::klib::SProfession								Profession				= {0,0,1,-1};	// Index, ModifierIndex, Level
		::klib::SArmor									Armor					= {0,0,1,-1};	// Index, ModifierIndex, Level
		::klib::SVehicle								Vehicle					= {0,0,1,-1};	// Index, ModifierIndex, Level
		::klib::SFacility								Facility				= {0,0,1,-1};	// Index, ModifierIndex, Level
		::klib::SStageProp								StageProp				= {0,0,1,-1};	// Index, ModifierIndex, Level
	};
#pragma pack(pop)

	stct SCharacterResearch {
		::klib::SResearchGroup<::klib::SWeapon		>	Weapon					= {};
		::klib::SResearchGroup<::klib::SAccessory	>	Accessory				= {};
		::klib::SResearchGroup<::klib::SProfession	>	Profession				= {};
		::klib::SResearchGroup<::klib::SArmor		>	Armor					= {};
		::klib::SResearchGroup<::klib::SVehicle		>	Vehicle					= {};
		::klib::SResearchGroup<::klib::SFacility	>	Facility				= {};
		::klib::SResearchGroup<::klib::SStageProp	>	StageProp				= {};
	};

	stct SCharacterInventory {
		::klib::SEntityContainer<::klib::SProfession>	Profession;
		::klib::SEntityContainer<::klib::SWeapon	>	Weapon;
		::klib::SEntityContainer<::klib::SArmor		>	Armor;
		::klib::SEntityContainer<::klib::SAccessory	>	Accessory;
		::klib::SEntityContainer<::klib::SVehicle	>	Vehicle;
		::klib::SEntityContainer<::klib::SFacility	>	Facility;
		::klib::SEntityContainer<::klib::SStageProp	>	StageProp;
		::klib::SEntityContainer<::klib::SItem		>	Items;

		::gpk::s2_t											GetCount				(ENTITY_TYPE entityType) cnst	{
			::gpk::s2_t result = 0;
			switch(entityType) {
			//case ::klib::ENTITY_TYPE_CHARACTER	:	return
			case ::klib::ENTITY_TYPE_PROFESSION	: result = Profession	.Slots.size(); break;
			case ::klib::ENTITY_TYPE_WEAPON		: result = Weapon		.Slots.size(); break;
			case ::klib::ENTITY_TYPE_ARMOR		: result = Armor		.Slots.size(); break;
			case ::klib::ENTITY_TYPE_ACCESSORY	: result = Accessory	.Slots.size(); break;
			case ::klib::ENTITY_TYPE_VEHICLE	: result = Vehicle		.Slots.size(); break;
			case ::klib::ENTITY_TYPE_FACILITY	: result = Facility		.Slots.size(); break;
			case ::klib::ENTITY_TYPE_STAGE_PROP	: result = StageProp	.Slots.size(); break;
			case ::klib::ENTITY_TYPE_ITEM		: result = Items		.Slots.size(); break;
			dflt:
				break;
			}
			rtrn result;
		}
	};

	stct SCharacterGoods {
		SCharacterResearch								CompletedResearch		= {};
		SCharacterInventory								Inventory				= {};
	};

	stct SCharacter {
							SEntityPoints				Points					= {};
							SEntityFlags				Flags					= {};

							SEntityPoints				FinalPoints				= {};
							SEntityFlags				FinalFlags				= {};
							SEntityGauges				Gauges					= {};

							SCharacterTurnBonus			ActiveBonus				= {};
							SCharacterScore				Score					= {};
							SCharacterEquip				CurrentEquip			= {};
							SCharacterGoods				Goods					= {};

														SCharacter				()													= dflt;
														SCharacter				(::gpk::s2_t maxHP, ::gpk::s2_t hitChance, ::gpk::s2_t attack, ::gpk::s2_t coins, SFitnessPoints speed, SEntityEffect characterEffect, SEntityStatus characterStatus )
			: Points	({{maxHP}, {maxHP}, {hitChance, attack, {}, 0, 0}, speed, coins, coins, coins / 10})
			, Flags		({characterEffect, characterStatus})
			, Gauges	({{maxHP, maxHP}, {0, 0}, {0, 0}})
		{}

							void						RecalculateFinalPoints	(cnst ::klib::SEntityTables & tables);
							void						RecalculateFinalFlags	(cnst ::klib::SEntityTables & tables);
							void						Recalculate				(cnst ::klib::SEntityTables & tables)				{ RecalculateFinalPoints(tables); RecalculateFinalFlags(tables);	}

		inln				::gpk::b8_t						CanMove					()								csnx	{ rtrn IsAlive() && !DidLoseTurn();					}
		inln				::gpk::b8_t						IsAlive					()								csnx	{ rtrn Points.LifeCurrent.Health > 0;					}
							::gpk::b8_t						DidLoseTurn				()								csnx	{
			rtrn ::gpk::bit_true(ActiveBonus.Status.Status, COMBAT_STATUS_SLEEP		)
				|| ::gpk::bit_true(ActiveBonus.Status.Status, COMBAT_STATUS_STUN		)
				|| ::gpk::bit_true(ActiveBonus.Status.Status, COMBAT_STATUS_SHOCK		)
				|| ::gpk::bit_true(ActiveBonus.Status.Status, COMBAT_STATUS_PANIC		)
				|| ::gpk::bit_true(ActiveBonus.Status.Status, COMBAT_STATUS_PETRIFY	)
				|| ::gpk::bit_true(ActiveBonus.Status.Status, COMBAT_STATUS_FROZEN		)
				;
		}
	};

	//SEntityPoints				calculateFinalPoints			(const SCharacter& character);
	//SEntityFlags				calculateFinalFlags				(const SCharacter& character);
	stin		void						rest					(cnst ::klib::SEntityTables & tables, SCharacter& character)		{
		character.Recalculate(tables);
		character.Points.LifeCurrent					= character.FinalPoints.LifeMax;
	}
	clss CCharacter : pblc SCharacter {
	pblc:
						::gpk::n3<::gpk::s2_t>			Position				= {};
						::gpk::apod<::gpk::sc_t>		Name					= ::gpk::view_const_string{"Unnamed"};

														CCharacter				()						= dflt;
														CCharacter				(::gpk::s2_t maxHP, ::gpk::s2_t hitChance, ::gpk::s2_t attack, ::gpk::s2_t coins, SFitnessPoints speed, SEntityEffect characterEffect, SEntityStatus characterStatus, cnst ::gpk::vcc& name)
		: SCharacter	(maxHP, hitChance, attack, coins, speed, characterEffect, characterStatus)
		, Position		({})
		, Name			(name)
		{}
	};
	clss CDeadCharacter {
	pblc:
						::klib::SCharacterScore			Score					= {};
						::gpk::apod<::gpk::sc_t>		Name					= "Unnamed";

		inln											CDeadCharacter			()									= dflt;
		inln											CDeadCharacter			(cnst CCharacter& deadCharacter)
			:	Score	(deadCharacter.Score)
			,	Name	(deadCharacter.Name)
		{}
	};
	template<typename _TEntity>
	void											completeAgentResearch	(klib::SResearchGroup<_TEntity>& agentCompletedResearch, cnst _TEntity& itemToResearch)	{
		agentCompletedResearch.Definitions	.AddElement(itemToResearch.Definition	);
		agentCompletedResearch.Modifiers	.AddElement(itemToResearch.Modifier		);
		agentCompletedResearch.MaxResearch.Definition	= (agentCompletedResearch.MaxResearch.Definition	> itemToResearch.Definition	) ? agentCompletedResearch.MaxResearch.Definition	: itemToResearch.Definition	;
		agentCompletedResearch.MaxResearch.Modifier		= (agentCompletedResearch.MaxResearch.Modifier		> itemToResearch.Modifier	) ? agentCompletedResearch.MaxResearch.Modifier		: itemToResearch.Modifier	;
	}
	template <typename _EntityType>
	::gpk::s2_t											equipRestriction
		( cnst _EntityType								& entity
		, cnst ::klib::SResearchGroup<_EntityType>		& playerCompletedResearch
		, cnst ::klib::SResearchGroup<_EntityType>		& agentCompletedResearch
		) {
		if (entity.Definition && playerCompletedResearch.Definitions.FindElement(entity.Definition) == -1 && agentCompletedResearch.Definitions.FindElement(entity.Definition) == -1)
			rtrn 1;
		else if (entity.Modifier && playerCompletedResearch.Modifiers.FindElement(entity.Modifier) == -1 && agentCompletedResearch.Modifiers.FindElement(entity.Modifier) == -1)
			rtrn 2;
		rtrn 0;
	}
	template <typename _EntityType>
	::gpk::s2_t											equipRestriction
		( ::klib::SGameMessages							& messages
		, ::klib::SEntityContainer<_EntityType>			& playerInventory
		, ::gpk::s2_t										selectedChoice
		, cnst ::klib::SEntityTable<_EntityType>		& table
		, cnst ::klib::SResearchGroup<_EntityType>		& playerCompletedResearch
		, cnst ::klib::SResearchGroup<_EntityType>		& agentCompletedResearch
		, cnst ::gpk::vcc					& modifierTypeName
		) {
		cnst _EntityType									& selectedItem	= playerInventory[selectedChoice].Entity;
		::gpk::err_t										restriction		= ::klib::equipRestriction(selectedItem, playerCompletedResearch, agentCompletedResearch);
		if(restriction) {
			messages.UserError								= ::gpk::view_const_string{"You can't use "};
			switch(restriction) {
			case 1:
				messages.UserError.append(table.Definitions[selectedItem.Definition].Name);
				break;
			case 2:
				::gpk::sc_t												modifierName[72]	= {};
				sprintf_s(modifierName, table.Modifiers[selectedItem.Modifier].Name.begin(), modifierTypeName.begin());
				messages.UserError.append_string(modifierName);
				break;
			}
			messages.UserError.append_string(" without researching it first!");
			messages.LogError();
		}
		rtrn restriction;
	}
	template <typename _EntityType>
	::gpk::err_t									equipForced
		( cnst ::klib::SEntityTables					& tables
		, ::gpk::s2_t										selectedChoice
		, ::klib::SEntityContainer<_EntityType>			& playerInventory
		, SEntity										& agentEquippedEntity
		, ::klib::CCharacter							& playerAgent
		, cnst ::klib::SEntityTable<_EntityType>		& table
		, ::klib::SGameMessages							& messages
		) {
		_EntityType											selectedItem	= playerInventory[selectedChoice].Entity;
		playerInventory.AddElement(agentEquippedEntity);
		agentEquippedEntity								= selectedItem;
		playerInventory.DecreaseEntity(selectedChoice);
		messages.UserSuccess		= ::gpk::view_const_string{"You equipped "};
		messages.UserSuccess.append(::klib::getEntityName(table, selectedItem));
		messages.UserSuccess.append_string(" Lv. ");
		::gpk::sc_t												level	[32]	= {};
		sprintf_s(level, "%i", (::gpk::s2_t)selectedItem.Level);
		messages.UserSuccess.append_string(level);
		messages.UserSuccess.append_string(" to ");
		messages.UserSuccess.append(playerAgent.Name);
		messages.LogSuccess();
		playerAgent.Recalculate(tables);
		rtrn true;
	}

	template <typename _EntityType>
	::gpk::b8_t														equipIfResearched
		( cnst ::klib::SEntityTables					& tables
		, ::gpk::s2_t										selectedChoice
		, CCharacter									& playerAgent
		, ::klib::SEntityContainer<_EntityType>			& playerInventory
		, _EntityType									& agentEquippedEntity
		, cnst ::klib::SResearchGroup<_EntityType>		& playerCompletedResearch
		, cnst ::klib::SResearchGroup<_EntityType>		& agentCompletedResearch
		, cnst ::klib::SEntityTable<_EntityType>		& table
		, cnst ::gpk::vcc					& modifierTypeName
		, ::klib::SGameMessages							& messages
		) {
		if(::klib::equipRestriction(messages, playerInventory, selectedChoice, table, playerCompletedResearch, agentCompletedResearch, modifierTypeName))
			rtrn false;
		rtrn ::klib::equipForced(tables, selectedChoice, playerInventory, agentEquippedEntity, playerAgent, table, messages);
	}

} // namespace

#endif // __GAMEBASE_H__98236498027346892734689273__
