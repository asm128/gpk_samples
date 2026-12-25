#include "player.h"

void											klib::playerUpdateResearchLists		(cnst ::klib::SEntityTables & entityTables, ::klib::SGamePlayer & player)	{
	cnst ::klib::SCharacterInventory					& playerInventory					= player.Inventory;
	cnst ::klib::SCharacterResearch					& researchCompleted					= player.Tactical.Research;
	cnst ::gpk::array_obj<::klib::SEntityResearch>		& queuedResearch					= player.Projects.QueuedResearch;

	::gpk::array_pod<cnst ::klib::CCharacter*>			playerArmy					= {};
	for(::gpk::u2_t iAgent = 0; iAgent < player.Tactical.Army.size(); ++iAgent)
		playerArmy.push_back(player.Tactical.Army[iAgent]);

	::gpk::array_obj<::klib::SEntityResearch>			& researchablesValue				= player.ResearchablesValue	= {};
	::gpk::array_obj<::gpk::apod<::gpk::sc_t>>			& researchablesText					= player.ResearchablesText	= {};

	::klib::getResearchableItems	(entityTables, playerInventory, researchCompleted, queuedResearch, playerArmy, researchablesValue, researchablesText);

	::gpk::array_obj<::klib::SEntityResearch>			& researchedValue					= player.ResearchedValue	= {};
	::gpk::array_obj<::gpk::apod<::gpk::sc_t>>			& researchedText					= player.ResearchedText		= {};
	::klib::getResearchedItems		(entityTables, playerInventory, researchCompleted, playerArmy, researchedValue, researchedText);
}
