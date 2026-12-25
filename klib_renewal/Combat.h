#include "Character.h"

#ifndef __COMBAT_H__923409826342897346920__
#define __COMBAT_H__923409826342897346920__

namespace klib
{
#pragma pack(push, 1)
	::klib::SLifePoints		applyShieldableDamage						(const ::klib::SEntityTables & tables, ::klib::SGameMessages & messages, ::klib::CCharacter& target		, ::gpk::s2_t						damageDealt			, ::gpk::s2_t absorptionRate																					, const ::gpk::vcc& sourceName);
	::klib::SLifePoints		applyShieldableDamage						(const ::klib::SEntityTables & tables, ::klib::SGameMessages & messages, ::klib::CCharacter& target		, ::gpk::s2_t						damageDealt			, const ::gpk::vcc	& sourceName);
	::klib::COMBAT_STATUS	applyAttackStatus							(const ::klib::SEntityTables & tables, ::klib::SGameMessages & messages, ::klib::CCharacter& target		, ::klib::COMBAT_STATUS			weaponStatus		, ::gpk::s2_t absorbChance			, ::gpk::s2_t turnCount															, const ::gpk::vcc& sourceName);
	::klib::COMBAT_STATUS	applyAttackStatus							(const ::klib::SEntityTables & tables, ::klib::SGameMessages & messages, ::klib::CCharacter& target		, ::klib::COMBAT_STATUS			weaponStatus		, ::gpk::s2_t turnCount																							, const ::gpk::vcc& sourceName);
	::gpk::s2_t					applyArmorReflect							(const ::klib::SEntityTables & tables, ::klib::SGameMessages & messages, ::klib::CCharacter& attacker		, ::klib::CCharacter			& targetReflecting	, ::gpk::s2_t damageDealt																						, const ::gpk::vcc& sourceName);
	void					applyCombatBonus							(const ::klib::SEntityTables & tables, ::klib::SGameMessages & messages, ::klib::CCharacter& character	, const ::klib::SEntityPoints	& combatBonus																													, const ::gpk::vcc& sourceName);
	void					applyWeaponLeechEffects						(const ::klib::SEntityTables & tables, ::klib::SGameMessages & messages, ::klib::CCharacter& attacker		, ::klib::CCharacter			& targetReflecting	, const ::klib::SLifePoints		& finalDamage																, const ::gpk::vcc& sourceName);
	::klib::SLifePoints		applySuccessfulHit							(const ::klib::SEntityTables & tables, ::klib::SGameMessages & messages, ::klib::CCharacter& thrower		, ::klib::CCharacter			& target			, ::gpk::s2_t damage				, ::gpk::b8_t bAddStatus, ::klib::COMBAT_STATUS grenadeStatus, ::gpk::s2_t statusTurns	, const ::gpk::vcc& sourceName);
	void					applySuccessfulWeaponHit					(const ::klib::SEntityTables & tables, ::klib::SGameMessages & messages, ::klib::CCharacter& attacker		, ::klib::CCharacter			& targetReflecting	, ::gpk::s2_t damageDealt																						, const ::gpk::vcc& sourceName);
	::gpk::b8_t					attack										(const ::klib::SEntityTables & tables, ::klib::SGameMessages & messages, ::klib::CCharacter& attacker		, ::klib::CCharacter			& target);
	void					applyTurnStatus								(const ::klib::SEntityTables & tables, ::klib::SGameMessages & messages, ::klib::CCharacter& character);
	void					applyTurnStatusAndBonusesAndSkipTurn		(const ::klib::SEntityTables & tables, ::klib::SGameMessages & messages, ::klib::CCharacter& character);
	void					applyEnemyTurnStatus						(const ::klib::SEntityTables & tables, ::klib::SGameMessages & messages, ::klib::CCharacter& character);
	void					applyEnemyTurnStatusAndBonusesAndSkipTurn	(const ::klib::SEntityTables & tables, ::klib::SGameMessages & messages, ::klib::CCharacter& character);
	void					applyRoundStatusAndBonusesAndSkipRound		(const ::klib::SEntityTables & tables, ::klib::SGameMessages & messages, ::klib::CCharacter& character);
	::gpk::b8_t					useGrenade									(const ::klib::SEntityTables & tables, ::klib::SGameMessages & messages, const ::klib::SItem& itemGrenade		, ::klib::CCharacter& thrower, ::klib::CCharacter& target);
	::gpk::b8_t					usePotion									(const ::klib::SEntityTables & tables, ::klib::SGameMessages & messages, const ::klib::SItem& itemPotion		, ::klib::CCharacter& potionDrinker);
	::gpk::b8_t					executeItem									(const ::klib::SEntityTables & tables, ::klib::SGameMessages & messages, ::gpk::s2_t				indexInventory	, ::klib::CCharacter& user, ::klib::CCharacter& target);
#pragma pack(pop)
} // namespace


#endif // __COMBAT_H__923409826342897346920__
