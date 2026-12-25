#include "Game.h"
#include "helper_projects.h"
#include "Enemy.h"

sttc	::gpk::err_t					eventProcessResearch		(cnst ::klib::SGameEvent & event, ::klib::SGamePlayer & player, ::klib::SGameMessages & messages, cnst ::klib::SEntityTables & entityTables) {
	cnst ::klib::SEntityResearch				& acknowladgedResearch		= player.ResearchablesValue[(::gpk::s2_t)event.Value];
	switch(event.Event) {
	dflt: break;
	case ::klib::GAME_EVENT_CONFIRM:
		::klib::acknowledgeResearch(acknowladgedResearch, player.Projects, messages.UserSuccess);
		messages.LogSuccess();
		::klib::playerUpdateResearchLists(entityTables, player);
		break;
	}
	rtrn 0;
}

sttc	::gpk::err_t					eventProcessFactory			(cnst ::klib::SGameEvent & event, ::klib::SGamePlayer & player, ::klib::SGameMessages & messages) {
	cnst ::klib::SEntityResearch				& acknowladgedResearch		= player.ResearchedValue[(::gpk::s2_t)event.Value];
	switch(event.Event) {
	dflt: break;
	case ::klib::GAME_EVENT_CONFIRM:
		::klib::acknowledgeProduction(acknowladgedResearch, player.Projects, messages.UserSuccess);
		messages.LogSuccess();
		break;
	}
	rtrn 0;
}

sttc ::gpk::s2_t							agentAssign					(cnst ::klib::SEntityTables & entityTables, ::klib::SGameMessages & messages, ::klib::STacticalPlayer& player, ::gpk::s2_t agent, ::gpk::s2_t squadSlot) {
	ree_if((::gpk::u2_t)squadSlot	>= player.Squad.Size, "Invalid squad slot: %i. Squad size: %u.", squadSlot, player.Squad.Size);
	ree_if((::gpk::u2_t)agent		>= player.Army.size(), "Invalid agent: %i. Army size: %i.", agent, player.Army.size());
	player.Squad.Agents[squadSlot]			= (::gpk::s1_t)agent;
	player.Army[agent]->Recalculate(entityTables);
	messages.UserSuccess					= ::gpk::view_const_string{"You assigned "};
	messages.UserSuccess.append(player.Army[agent]->Name);
	messages.UserSuccess.append_string(" as Agent #");
	::gpk::sc_t										playerUnitPlusOne [32];
	sprintf_s(playerUnitPlusOne, "%i", squadSlot + 1);
	messages.UserSuccess.append_string(playerUnitPlusOne);
	messages.LogSuccess();
	rtrn 0;
}

sttc	::gpk::err_t					eventProcessEquip			(cnst ::klib::SGameEvent & event, ::klib::SGamePlayer & player, ::klib::SGameMessages & messages, cnst ::klib::SEntityTables & entityTables) {
	cnst ::gpk::s2_t								iAgent						= (::gpk::s2_t) (((::gpk::u3_t)event.Value) & 0xFFFFFFFF);
	cnst ::gpk::s2_t								indexRow	 				= (::gpk::s2_t)((((::gpk::u3_t)event.Value) & (0xFFFFFFFFULL << 32)) >> 32);
	switch(event.GameState.Substate) {
	case ::klib::GAME_SUBSTATE_CHARACTER	: ::agentAssign(entityTables, messages, player.Tactical, indexRow, iAgent); break;
	case ::klib::GAME_SUBSTATE_PROFESSION	: if(event.Event == ::klib::GAME_EVENT_CONFIRM) ::klib::equipIfResearchedProfession	(messages, player, entityTables, iAgent, (::gpk::s1_t)indexRow); break;
	case ::klib::GAME_SUBSTATE_WEAPON		: if(event.Event == ::klib::GAME_EVENT_CONFIRM) ::klib::equipIfResearchedWeapon		(messages, player, entityTables, iAgent, (::gpk::s1_t)indexRow); break;
	case ::klib::GAME_SUBSTATE_ARMOR		: if(event.Event == ::klib::GAME_EVENT_CONFIRM) ::klib::equipIfResearchedArmor		(messages, player, entityTables, iAgent, (::gpk::s1_t)indexRow); break;
	case ::klib::GAME_SUBSTATE_ACCESSORY	: if(event.Event == ::klib::GAME_EVENT_CONFIRM) ::klib::equipIfResearchedAccessory	(messages, player, entityTables, iAgent, (::gpk::s1_t)indexRow); break;
	dflt:
		break;
	}
	rtrn 0;
}

template<typename _tEntity>
sttc	::gpk::err_t					buyEntity					(cnst ::klib::SBuyable & buyable, ::klib::SGamePlayer & player, ::klib::SEntityContainer<_tEntity> & inventory, ::klib::SGameMessages & messages) {
	if(buyable.Price > player.Tactical.Money) {
		messages.UserError						= ::gpk::view_const_string{"You don't have enough money for "};
		messages.UserError.append(buyable.Name);
		messages.UserError.append_string("!!");
		messages.LogError();
		rtrn 1;
	}
	if(inventory.AddElement({buyable.Definition, 0, buyable.Grade, -1})) {
		messages.UserSuccess					= ::gpk::view_const_string{"You have successfully bought "};
		messages.UserSuccess.append(buyable.Name);
		messages.UserSuccess.append_string(" for ");
		::gpk::sc_t										strPrice [64];
		sprintf_s(strPrice, "%lli", buyable.Price);
		messages.UserSuccess.append_string(strPrice);
		messages.UserSuccess.append_string(" Coins.");
		rtrn 0;
	}
	rtrn 2;
}

sttc	::gpk::err_t					eventProcessBuy				(cnst ::klib::SGameEvent & event, ::klib::SShopMenus & shopMenus, ::klib::SGamePlayer & player, ::klib::SGameMessages & messages, cnst ::klib::SEntityTables & entityTables) {
	cnst ::gpk::s2_t								item						= (::gpk::s2_t) (((::gpk::u3_t)event.Value) & 0x7FFFFFFF);
	::gpk::b8_t										sold						= false;
	::klib::SBuyable							buyable						= {-1, -1, LLONG_MAX, LLONG_MAX, "Invalid item"};
	::gpk::view<cnst ::klib::SMenuItem<::klib::SBuyable>>	menuItems					= {};
	::gpk::view<cnst ::klib::CCharacter>	menuCharacters				= {};
	switch(event.GameState.Substate) {
	case ::klib::GAME_SUBSTATE_ACCESSORY	: { menuItems = shopMenus.MenuItemsAccessory	; buyable = menuItems[item].ReturnValue; sold = 0 == buyEntity(buyable, player, player.Inventory.Accessory	, messages); break; }
	case ::klib::GAME_SUBSTATE_STAGEPROP	: { menuItems = shopMenus.MenuItemsStageProp	; buyable = menuItems[item].ReturnValue; sold = 0 == buyEntity(buyable, player, player.Inventory.StageProp	, messages); break; }
	case ::klib::GAME_SUBSTATE_FACILITY		: { menuItems = shopMenus.MenuItemsFacility		; buyable = menuItems[item].ReturnValue; sold = 0 == buyEntity(buyable, player, player.Inventory.Facility	, messages); break; }
	case ::klib::GAME_SUBSTATE_VEHICLE		: { menuItems = shopMenus.MenuItemsVehicle		; buyable = menuItems[item].ReturnValue; sold = 0 == buyEntity(buyable, player, player.Inventory.Vehicle	, messages); break; }
	case ::klib::GAME_SUBSTATE_PROFESSION	: { menuItems = shopMenus.MenuItemsProfession	; buyable = menuItems[item].ReturnValue; sold = 0 == buyEntity(buyable, player, player.Inventory.Profession	, messages); break; }
	case ::klib::GAME_SUBSTATE_WEAPON		: { menuItems = shopMenus.MenuItemsWeapon		; buyable = menuItems[item].ReturnValue; sold = 0 == buyEntity(buyable, player, player.Inventory.Weapon		, messages); break; }
	case ::klib::GAME_SUBSTATE_ARMOR		: { menuItems = shopMenus.MenuItemsArmor		; buyable = menuItems[item].ReturnValue; sold = 0 == buyEntity(buyable, player, player.Inventory.Armor		, messages); break; }
	case ::klib::GAME_SUBSTATE_ITEM			: { menuItems = shopMenus.MenuItemsItem			; buyable = menuItems[item].ReturnValue; sold = 0 == buyEntity(buyable, player, player.Inventory.Items		, messages); break; }
	case ::klib::GAME_SUBSTATE_CHARACTER	: {
		menuItems								= shopMenus.MenuItemsAgent;
		buyable									= menuItems[item].ReturnValue;
		::gpk::pobj<::klib::CCharacter>			newCharacter;
		menuCharacters							= {::klib::enemyDefinitions, 4};
		newCharacter.create(menuCharacters[item]);
		::gpk::b8_t										bFoundFreeCharacterSlot		= false;
		for(::gpk::u2_t iAgent = 0, countAgents = player.Tactical.Army.size(); iAgent < countAgents; ++iAgent) {
			if(0 == player.Tactical.Army[iAgent].get_ref()) {
				player.Tactical.Army[iAgent]		= newCharacter;
				bFoundFreeCharacterSlot				= true;
				break;
			}
		}
		if(!bFoundFreeCharacterSlot)
			player.Tactical.Army.push_back(newCharacter);
		::klib::setupAgent(entityTables, *newCharacter, *newCharacter);
		messages.UserSuccess = ::gpk::view_const_string{"You have successfully hired "};
		messages.UserSuccess.append(buyable.Name);
		messages.UserSuccess.append_string(" for ");
		::gpk::sc_t										maintCost [64];
		sprintf_s(maintCost, "%lli", buyable.MaintenanceCost);
		messages.UserSuccess.append_string(maintCost);
		messages.UserSuccess.append_string(" Coins/Mission.");
		sold									= true;
		}
		break;
	}
	if(sold) {
		messages.LogSuccess();
		player.Tactical.Money					-= buyable.Price;
		player.Tactical.Score.MoneySpent		+= buyable.Price;
		::klib::reinitBuyMenus(entityTables, player.Inventory, shopMenus);
	}
	else {
		messages.UserError						= "There is not enough space in your inventory!";
		messages.LogError();
	}
	rtrn 0;
}
::gpk::err_t							klib::eventProcess			(::klib::SGame& instanceGame)	{
	::klib::SGamePlayer							& player					= instanceGame.Players[::klib::PLAYER_INDEX_USER];
	instanceGame.Messages.UserSuccess.clear();
	for(::gpk::u2_t iEvent = 0; iEvent < instanceGame.Events.size(); ++iEvent) {
		cnst ::klib::SGameEvent					& event						= instanceGame.Events[iEvent];
		switch(event.GameState.State) {
		dflt: break;
		case ::klib::GAME_STATE_MENU_RESEARCH	: ::eventProcessResearch(event, player, instanceGame.Messages, instanceGame.EntityTables);	break;
		case ::klib::GAME_STATE_MENU_FACTORY	: ::eventProcessFactory	(event, player, instanceGame.Messages);								break;
		case ::klib::GAME_STATE_MENU_EQUIPMENT	: ::eventProcessEquip	(event, player, instanceGame.Messages, instanceGame.EntityTables);	break;
		case ::klib::GAME_STATE_MENU_BUY		: ::eventProcessBuy		(event, instanceGame.ShopMenus, player, instanceGame.Messages, instanceGame.EntityTables);	break;
		}
	}
	instanceGame.Events.clear();
	rtrn 0;
}
