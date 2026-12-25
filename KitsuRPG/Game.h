#include "Character.h"
#include "Combat.h"
#include "Item.h"
#include "GameMenu.h"

#ifndef __GAME_H__99823740927349023649827346982734__
#define __GAME_H__99823740927349023649827346982734__

void																tavern										(cnst ::klib::SEntityTables & entityTables, ::klib::CCharacter				& adventurer);	// Main loop of the game. From there the player can choose to go shopping, fighting or take a nap to recover life points.
void																mercenaryJob								(cnst ::klib::SEntityTables & tables, ::klib::CCharacter				& adventurer);	// Displays the combat difficulty menu from where the player can start combat or go back to the tavern.
void																bar											(::klib::CCharacter				& adventurer);	// Displays the available items for buying along with the player money.
void																displayArmor								(cnst ::klib::SEntityTables & tables, cnst klib::CCharacter			& adventurer);	//
void																displayWeapon								(cnst ::klib::SEntityTables & tables, cnst klib::CCharacter			& adventurer);	//
void																displayAccessory							(cnst ::klib::SEntityTables & tables, cnst klib::CCharacter			& adventurer);	//
void																displayVehicle								(cnst ::klib::SEntityTables & tables, cnst klib::CCharacter			& adventurer);	//
void																displayProfession							(cnst ::klib::SEntityTables & tables, cnst klib::CCharacter			& adventurer);	//
void																displayFacility								(cnst ::klib::SEntityTables & tables, cnst klib::CCharacter			& adventurer);	//
void																displayScore								(cnst ::klib::SCharacterScore	& adventurer);	// Displays the player's character points and statistics.
void																displayInventory							(cnst ::klib::SEntityContainer<klib::SItem>& inventory, cnst ::gpk::vcc& characterName);
template <::gpk::uP_t _Size1, ::gpk::uP_t _Size2>
::gpk::s2_t																displayInventoryMenu						(klib::CCharacter& adventurer, cnst ::gpk::sc_t (&menuTitle)[_Size1], cnst ::gpk::sc_t (&exitOption)[_Size2], ::gpk::b8_t bPrintPrice=false, ::gpk::b8_t bSellPrice=true)			{
	::klib::SMenuItem<::gpk::s2_t>												itemOptions	[4096+1]						= {};
	::gpk::sc_t																	itemOption	[128]							= {};
	for(::gpk::u2_t i=0; i<adventurer.Goods.Inventory.Items.Slots.size(); ++i) {
		cnst ::klib::SItem														& itemEntity								= adventurer.Goods.Inventory.Items[i].Entity;
		cnst ::gpk::array_pod<::gpk::sc_t>											itemName									= ::klib::getItemName(itemEntity);
		::gpk::s2_t																	finalPrice									= ::klib::getItemPrice(itemEntity, bSellPrice);

		if(bPrintPrice)
			sprintf_s(itemOption, "%i coins each - x%.2u %s", finalPrice, adventurer.Goods.Inventory.Items[i].Count, itemName.begin());
		else
			sprintf_s(itemOption, "- x%.2u %s", adventurer.Goods.Inventory.Items[i].Count, itemName.begin());

		itemOptions[i].ReturnValue											= i;
 		itemOptions[i].Text													= itemOption;
	}
	itemOptions[adventurer.Goods.Inventory.Items.Slots.size()].ReturnValue	= adventurer.Goods.Inventory.Items.Slots.size();
	itemOptions[adventurer.Goods.Inventory.Items.Slots.size()].Text			= exitOption;

	rtrn displayMenu(adventurer.Goods.Inventory.Items.Slots.size() + 1, menuTitle, ::gpk::view<cnst ::klib::SMenuItem<::gpk::s2_t>>{itemOptions});
}

// Combat is executed from the mercenary job menu and executes the battle turns until one of the combatants is dead.
void																combat										(cnst ::klib::SEntityTables & tables, stct klib::SGameMessages & messages, klib::CCharacter& adventurer, ::gpk::s2_t enemyType);

#endif // __GAME_H__99823740927349023649827346982734__
