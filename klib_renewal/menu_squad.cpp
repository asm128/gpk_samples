#include "Agent_helper.h"
#include "draw.h"

::klib::SGameState												drawSquadSetupMenu									(::klib::SGame& instanceGame)												{
	::klib::drawSquadSlots(instanceGame);
	::klib::SGamePlayer													& player											= instanceGame.Players[::klib::PLAYER_INDEX_USER];

	::gpk::array_obj<::gpk::array_pod<::gpk::sc_t>>							menuItems											= {};
	::gpk::array_obj<::gpk::vcc>							menuItemsView										= {};
	menuItems		.resize(player.Tactical.Squad.Size);
	menuItemsView	.resize(menuItems.size());
	static ::gpk::s2_t														maxNameLen											= 0;
	for(::gpk::u2_t i = 0, count = player.Tactical.Squad.Size; i < count; ++i) {
		::gpk::sc_t																buffer[128];
		if(player.Tactical.Squad.Agents[i] != -1)  {
			const ::klib::CCharacter											& playerAgent										= *player.Tactical.Army[player.Tactical.Squad.Agents[i]];
			maxNameLen														= ::gpk::max(maxNameLen, sprintf_s(buffer, "Agent #%u: %s", i + 1, playerAgent.Name.begin()));
			menuItems[i]													= ::gpk::view_const_string{buffer};
		}
		else {
			maxNameLen														= ::gpk::max(maxNameLen, sprintf_s(buffer, "Agent #%u: Empty slot", i + 1));
			menuItems[i]													= ::gpk::view_const_string{buffer};
		}
		menuItemsView[i]												= menuItems[i];
	}

	static ::klib::SDrawMenuState										menuState;
	::gpk::s2_t																result												= ::klib::drawMenu
		( menuState
		, instanceGame.GlobalDisplay.Screen.Color.View
		, instanceGame.GlobalDisplay.Screen.DepthStencil.begin()
		, ::gpk::view_const_string{"Squad setup"}
		, ::gpk::view<const ::gpk::vcc>{menuItemsView.begin(), menuItemsView.size()}
		, instanceGame.FrameInput
		, -1
		, ::gpk::max(24, maxNameLen+4)
		);
	if(menuItems.size() == (::gpk::u2_t)result)
		return {::klib::GAME_STATE_WELCOME_COMMANDER};

	if( result < 0 || result >= (::gpk::s2_t)player.Tactical.Squad.Agents.size() )
		return {::klib::GAME_STATE_MENU_SQUAD_SETUP};

	player.Tactical.Selection.PlayerUnit										= (::gpk::s1_t)result;

	if( player.Tactical.Squad.Agents[result] != -1 && 0 == instanceGame.FrameInput.Keys[VK_LSHIFT] )
		return {::klib::GAME_STATE_MENU_EQUIPMENT};

	return {::klib::GAME_STATE_MENU_EQUIPMENT, ::klib::GAME_SUBSTATE_CHARACTER};
}
