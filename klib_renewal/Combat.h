#include "Character.h"

#ifndef __COMBAT_H__923409826342897346920__
#define __COMBAT_H__923409826342897346920__

nmsp klib
{
#pragma pack(push, 1)
	::klib::SLifePoints		applyShieldableDamage						(cnst ::klib::SEntityTables & tables, ::klib::SGameMessages & messages, ::klib::CCharacter& target		, ::gpk::s2_t						damageDealt			, ::gpk::s2_t absorptionRate																					, cnst ::gpk::vcc& sourceName);
	::klib::SLifePoints		applyShieldableDamage						(cnst ::klib::SEntityTables & tables, ::klib::SGameMessages & messages, ::klib::CCharacter& target		, ::gpk::s2_t						damageDealt			, cnst ::gpk::vcc	& sourceName);
	::klib::COMBAT_STATUS	applyAttackStatus							(cnst ::klib::SEntityTables & tables, ::klib::SGameMessages & messages, ::klib::CCharacter& target		, ::klib::COMBAT_STATUS			weaponStatus		, ::gpk::s2_t absorbChance			, ::gpk::s2_t turnCount															, cnst ::gpk::vcc& sourceName);
	::klib::COMBAT_STATUS	applyAttackStatus							(cnst ::klib::SEntityTables & tables, ::klib::SGameMessages & messages, ::klib::CCharacter& target		, ::klib::COMBAT_STATUS			weaponStatus		, ::gpk::s2_t turnCount																							, cnst ::gpk::vcc& sourceName);
	::gpk::s2_t					applyArmorReflect							(cnst ::klib::SEntityTables & tables, ::klib::SGameMessages & messages, ::klib::CCharacter& attacker		, ::klib::CCharacter			& targetReflecting	, ::gpk::s2_t damageDealt																						, cnst ::gpk::vcc& sourceName);
	void					applyCombatBonus							(cnst ::klib::SEntityTables & tables, ::klib::SGameMessages & messages, ::klib::CCharacter& character	, cnst ::klib::SEntityPoints	& combatBonus																													, cnst ::gpk::vcc& sourceName);
	void					applyWeaponLeechEffects						(cnst ::klib::SEntityTables & tables, ::klib::SGameMessages & messages, ::klib::CCharacter& attacker		, ::klib::CCharacter			& targetReflecting	, cnst ::klib::SLifePoints		& finalDamage																, cnst ::gpk::vcc& sourceName);
	::klib::SLifePoints		applySuccessfulHit							(cnst ::klib::SEntityTables & tables, ::klib::SGameMessages & messages, ::klib::CCharacter& thrower		, ::klib::CCharacter			& target			, ::gpk::s2_t damage				, ::gpk::b8_t bAddStatus, ::klib::COMBAT_STATUS grenadeStatus, ::gpk::s2_t statusTurns	, cnst ::gpk::vcc& sourceName);
	void					applySuccessfulWeaponHit					(cnst ::klib::SEntityTables & tables, ::klib::SGameMessages & messages, ::klib::CCharacter& attacker		, ::klib::CCharacter			& targetReflecting	, ::gpk::s2_t damageDealt																						, cnst ::gpk::vcc& sourceName);
	::gpk::b8_t					attack										(cnst ::klib::SEntityTables & tables, ::klib::SGameMessages & messages, ::klib::CCharacter& attacker		, ::klib::CCharacter			& target);
	void					applyTurnStatus								(cnst ::klib::SEntityTables & tables, ::klib::SGameMessages & messages, ::klib::CCharacter& character);
	void					applyTurnStatusAndBonusesAndSkipTurn		(cnst ::klib::SEntityTables & tables, ::klib::SGameMessages & messages, ::klib::CCharacter& character);
	void					applyEnemyTurnStatus						(cnst ::klib::SEntityTables & tables, ::klib::SGameMessages & messages, ::klib::CCharacter& character);
	void					applyEnemyTurnStatusAndBonusesAndSkipTurn	(cnst ::klib::SEntityTables & tables, ::klib::SGameMessages & messages, ::klib::CCharacter& character);
	void					applyRoundStatusAndBonusesAndSkipRound		(cnst ::klib::SEntityTables & tables, ::klib::SGameMessages & messages, ::klib::CCharacter& character);
	::gpk::b8_t					useGrenade									(cnst ::klib::SEntityTables & tables, ::klib::SGameMessages & messages, cnst ::klib::SItem& itemGrenade		, ::klib::CCharacter& thrower, ::klib::CCharacter& target);
	::gpk::b8_t					usePotion									(cnst ::klib::SEntityTables & tables, ::klib::SGameMessages & messages, cnst ::klib::SItem& itemPotion		, ::klib::CCharacter& potionDrinker);
	::gpk::b8_t					executeItem									(cnst ::klib::SEntityTables & tables, ::klib::SGameMessages & messages, ::gpk::s2_t				indexInventory	, ::klib::CCharacter& user, ::klib::CCharacter& target);
#pragma pack(pop)
} // namespace


#endif // __COMBAT_H__923409826342897346920__
