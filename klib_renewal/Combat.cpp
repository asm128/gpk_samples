#include "Combat.h"
#include "Item.h"

#include <algorithm>

::klib::SLifePoints		klib::applyShieldableDamage	(const ::klib::SEntityTables & tables, ::klib::SGameMessages & messages, CCharacter& target, ::gpk::s2_t damageDealt, const ::gpk::vcc& sourceName) {
	return applyShieldableDamage(tables, messages, target, damageDealt, getArmorAbsorption(tables.Armor, target.CurrentEquip.Armor), sourceName);
}

// Returns final passthrough damage (not blocked by shield) to use by vampire and reflect effects.
::klib::SLifePoints		klib::applyShieldableDamage	(const ::klib::SEntityTables & tables, ::klib::SGameMessages & messages, CCharacter& target, ::gpk::s2_t damageDealt, ::gpk::s2_t absorptionRate, const ::gpk::vcc& sourceName) {
	if(0 >= target.Points.LifeCurrent.Health)	// This character is already dead
		return {};

	const ::gpk::apod<::gpk::sc_t>		targetArmorName				= ::klib::getEntityName	(tables.Armor, target.CurrentEquip.Armor);
	const ::klib::SEntityPoints			& targetFinalPoints			= target.FinalPoints	;
	const ::klib::SEntityFlags			& targetFinalFlags			= target.FinalFlags		;
	const ::gpk::s2_t						targetArmorShield			= targetFinalPoints.LifeMax.Shield;

	// Impenetrable armors always have 60% extra absorption rate.
	if(targetFinalFlags.Effect.Defend & DEFEND_EFFECT_IMPENETRABLE) {
		if(target.Points.LifeCurrent.Shield) {
			absorptionRate += 60;
			sprintf_s(messages.Aux, "%s damage absorption rate for %s is raised to %%%u because of the impenetrable property.", targetArmorName.begin(), ::gpk::toString(sourceName).begin(), absorptionRate);
			messages.LogAuxMessage();
		}
	}
	else {
		// If the armor is not impenetrable, the absorption rate is affected by the shield damage.
		sprintf_s(messages.Aux, "%s damage absorption rate for %s is %%%u.", targetArmorName.begin(), ::gpk::toString(sourceName).begin(), absorptionRate);
		messages.LogAuxMessage();
		::gpk::f3_t								shieldDivisor				= (targetArmorShield > 1) ? targetArmorShield : 1;
		if(target.Points.LifeCurrent.Shield) {
			::gpk::f3_t possibleAbsorptionRate =  absorptionRate*(target.Points.LifeCurrent.Shield/shieldDivisor);
			absorptionRate	= absorptionRate ?
				((possibleAbsorptionRate > 1) ? (::gpk::s2_t)possibleAbsorptionRate : 1) : 0;
		}
		else
			absorptionRate = 0;

		sprintf_s(messages.Aux, "%s final damage absorption rate taking deterioration into account is %%%u.", targetArmorName.begin(), absorptionRate);
		messages.LogAuxMessage();
	}

	absorptionRate = (absorptionRate < 100) ? absorptionRate : 100;
	const ::gpk::f3_t	absorptionFraction	= 0.01*absorptionRate;
	::gpk::s2_t				shieldedDamage		= (::gpk::s2_t)(damageDealt * absorptionFraction);
	::gpk::s2_t				passthroughDamage	= (::gpk::s2_t)(damageDealt * ((0.0 > 1.0-absorptionFraction) ? 0.0 : 1.0 - absorptionFraction ));
	::gpk::s2_t				totalDamage			= shieldedDamage+passthroughDamage;

	sprintf_s(messages.Aux, "Shielded damage: %u. Passthrough damage: %u. Expected sum: %u. Actual sum: %u. Absorption ratio: %%%u.", shieldedDamage, passthroughDamage, damageDealt, totalDamage, absorptionRate);
	messages.LogAuxMessage();
	if( totalDamage < damageDealt )	{// because of the lack of rounding when casting to integer, a difference of one may be found after calculating the health-shield proportion.
		::gpk::s2_t errorDamage = damageDealt-totalDamage;

		// if we have no health or the absorption rate is disabled we apply that error to the health. Otherwise apply it to the shield
		if(0 == absorptionRate || 0 == target.Points.LifeCurrent.Shield) {
			sprintf_s(messages.Aux, "%u damage error will be applied to the health.", errorDamage);
			passthroughDamage += errorDamage;
		}
		else {
			sprintf_s(messages.Aux, "%u damage error will be applied to the shield.", errorDamage);
			shieldedDamage += errorDamage;
		}
		messages.LogAuxMessage();
	}

	::gpk::s2_t finalPassthroughDamage = 0;

	// if damage has been inflicted to the shield, apply the damage and redirect the difference to the health if the damage to the shield was higher than what it could resist.
	if(shieldedDamage) {
		::gpk::s2_t remainingShield = target.Points.LifeCurrent.Shield-shieldedDamage;
		if(target.Points.LifeCurrent.Shield) {
			::gpk::s2_t maxShieldedDamage = (target.Points.LifeCurrent.Shield < shieldedDamage) ? target.Points.LifeCurrent.Shield : shieldedDamage;
			sprintf_s(messages.Aux, "%s's shield absorbs %u damage from %s.", target.Name.begin(), maxShieldedDamage, ::gpk::toString(sourceName).begin());
			messages.LogAuxMessage();
			target.Points.LifeCurrent.Shield -= maxShieldedDamage;
			if(remainingShield < 0)
				sprintf_s(messages.Aux, "%s's shield ran out allowing some damage from %s to pass through.", target.Name.begin(), ::gpk::toString(sourceName).begin());
			else
				sprintf_s(messages.Aux, "%s's remaining shield is now %u.", target.Name.begin(), target.Points.LifeCurrent.Shield);
			messages.LogAuxMessage();
		}

		if(remainingShield < 0)	{// only apply damage to health if the shield didn't absorb all the damage.
			finalPassthroughDamage	= remainingShield*-1;
			sprintf_s(messages.Aux, "%s's was hurt by %u shieldable damage from %s for which there was no protection.", target.Name.begin(), finalPassthroughDamage, ::gpk::toString(sourceName).begin());
			messages.LogAuxMessage();
			target.Points.LifeCurrent.Health += remainingShield;
		}
	}

	if(passthroughDamage) {
		sprintf_s(messages.Aux, "%s receives %u passthrough damage from %s.", target.Name.begin(), passthroughDamage, ::gpk::toString(sourceName).begin());
		messages.LogAuxMessage();
	}
	finalPassthroughDamage	+= passthroughDamage;

	target.Points.LifeCurrent.Health -= passthroughDamage;

	target.Recalculate(tables);

	return { finalPassthroughDamage, 0, damageDealt-finalPassthroughDamage };
}


::klib::COMBAT_STATUS			klib::applyAttackStatus			(const ::klib::SEntityTables & tables, ::klib::SGameMessages & messages, ::klib::CCharacter& target, COMBAT_STATUS weaponStatus, ::gpk::s2_t absorbChance, ::gpk::s2_t turnCount, const ::gpk::vcc & sourceName)		{
	if(::klib::COMBAT_STATUS_NONE == weaponStatus || 0 >= target.Points.LifeCurrent.Health)
		return ::klib::COMBAT_STATUS_NONE;

	const ::gpk::apod<::gpk::sc_t>		targetArmorName					= ::klib::getEntityName(tables.Armor, target.CurrentEquip.Armor);
	COMBAT_STATUS						appliedStatus					= ::klib::COMBAT_STATUS_NONE;

	//target.Recalculate();
	const SEntityFlags					& targetFinalFlags				= target.FinalFlags;
	if((targetFinalFlags.Effect.Defend & ::klib::DEFEND_EFFECT_IMPENETRABLE) && target.Points.LifeCurrent.Shield) {
		absorbChance					= (absorbChance > 30) ? absorbChance * 2 : 60;
		sprintf_s(messages.Aux, "%s absorb chance of status by %s is modified to %%%u because of the impenetrable property of %s.", target.Name.begin(), ::gpk::toString(sourceName).begin(), absorbChance, targetArmorName.begin());
		messages.LogAuxMessage();
	}

	for(::gpk::s2_t i = 0, statusCount = target.ActiveBonus.Status.MaxStatus; i < statusCount; ++i) {
		COMBAT_STATUS						bitStatus						= (COMBAT_STATUS)(1 << i);
		if(0 == (bitStatus & weaponStatus))
			continue;

		::gpk::vcc				statusLabel						= ::gpk::get_value_label(bitStatus);

		if(bitStatus & targetFinalFlags.Status.Immunity) {
			sprintf_s(messages.Aux, "%s is immune to %s!", target.Name.begin(), statusLabel.begin());
			messages.LogAuxMessage();
			continue;
		}

		if((rand()%100) < absorbChance) {
			sprintf_s(messages.Aux, "%s absorbs \"%s\" inflicted by %s with %%%u absorb chance.", targetArmorName.begin(), statusLabel.begin(), ::gpk::toString(sourceName).begin(), absorbChance);
			messages.LogAuxMessage();
			continue;
		}

		addStatus(target.ActiveBonus.Status, bitStatus, turnCount);
		target.Recalculate(tables);
		appliedStatus = (COMBAT_STATUS)(appliedStatus|bitStatus);

		sprintf_s(messages.Aux, "%s got inflicted \"%s\" status from %s that will last for the next %u turns.", target.Name.begin(), statusLabel.begin(), ::gpk::toString(sourceName).begin(), turnCount);
		messages.LogAuxMessage();
	}

	return appliedStatus;
}

::klib::COMBAT_STATUS		klib::applyAttackStatus			(const ::klib::SEntityTables & tables, ::klib::SGameMessages & messages, ::klib::CCharacter& target, COMBAT_STATUS weaponStatus, ::gpk::s2_t turnCount, const ::gpk::vcc & sourceName) {
	if(::klib::COMBAT_STATUS_NONE == weaponStatus || 0 >= target.Points.LifeCurrent.Health)
		return ::klib::COMBAT_STATUS_NONE;

	const ::gpk::s2_t					targetArmorAbsorption			= getArmorAbsorption(tables.Armor, target.CurrentEquip.Armor);
	const ::gpk::apod<::gpk::sc_t>	targetArmorName					= getEntityName(tables.Armor, target.CurrentEquip.Armor);
	//target.Recalculate();
	const SEntityPoints				& targetFinalPoints				= target.FinalPoints;
	const ::gpk::s2_t					targetArmorShield				= targetFinalPoints.LifeMax.Shield;

	const ::gpk::f3_t					absorptionRatio					= ::gpk::max(0.0, (target.Points.LifeCurrent.Shield/(::gpk::f3_t)targetArmorShield)) * .5;
	::gpk::s2_t							absorbChance					= 50 + (::gpk::s2_t)(absorptionRatio * targetArmorAbsorption);
	absorbChance				= ::gpk::min(absorbChance, 100);

	sprintf_s(messages.Aux, "%s status absorb chance after absorption calculation is %%%u.", target.Name.begin(), absorbChance);
	messages.LogAuxMessage();
	const COMBAT_STATUS				result							= applyAttackStatus(tables, messages, target, weaponStatus, absorbChance, turnCount, sourceName);
	return result;
}

::gpk::s2_t						klib::applyArmorReflect			(const ::klib::SEntityTables & tables, ::klib::SGameMessages & messages, ::klib::CCharacter& attacker, CCharacter& targetReflecting, ::gpk::s2_t damageDealt, const ::gpk::vcc & sourceName) {
	const ::klib::SEntityFlags		& targetFinalFlags				= targetReflecting.FinalFlags	;
	if( 0 == damageDealt
	 ||	0 == (targetFinalFlags.Effect.Defend & DEFEND_EFFECT_REFLECT)
	 ||	0 >= targetReflecting.Points.LifeCurrent.Shield
	 ||	0 >= attacker.Points.LifeCurrent.Health
	 ||	0 >= targetReflecting.Points.LifeCurrent.Health
	 )
		return 0;

	const ::gpk::apod<::gpk::sc_t>			targetArmorName			= getEntityName(tables.Armor, targetReflecting.CurrentEquip.Armor);

	if(damageDealt > 0)
		sprintf_s(messages.Aux, "%s reflects %i damage from %s with %s.", targetReflecting.Name.begin(), damageDealt, ::gpk::toString(sourceName).begin(), targetArmorName.begin());
	else if(damageDealt < 0)
		sprintf_s(messages.Aux, "%s reflects %i health from %s with %s.", targetReflecting.Name.begin(), damageDealt, ::gpk::toString(sourceName).begin(), targetArmorName.begin());
	messages.LogAuxMessage();

	::klib::SLifePoints						finalDamage				= applyShieldableDamage(tables, messages, attacker, damageDealt, {targetArmorName.begin(), (::gpk::u2_t)targetArmorName.size()});
	// If the attacker was killed by the reflect we need to avoid reflecting from her armor.
	if(finalDamage.Shield && 0 < attacker.Points.LifeCurrent.Health) {
		//attacker.Recalculate();
		const SEntityFlags&						attackerFinalFlags		= attacker.FinalFlags;
		DEFEND_EFFECT							attackerArmorEffect		= attackerFinalFlags.Effect.Defend;
		if((attackerArmorEffect & ::klib::DEFEND_EFFECT_REFLECT) && attacker.Points.LifeCurrent.Shield) {
			const ::gpk::apod<::gpk::sc_t>			attackerArmorName		= getEntityName(tables.Armor, attacker.CurrentEquip.Armor);
			sprintf_s(messages.Aux, "%s causes a recursive reflection with %s dealing %u damage.", attackerArmorName.begin(), targetArmorName.begin(), damageDealt);
			messages.LogAuxMessage();
			::klib::applyArmorReflect(tables, messages, targetReflecting, attacker, finalDamage.Shield, targetArmorName);
		}
	}
	return finalDamage.Health;
}

static	_Check_return_ ::gpk::s3_t				applyWeaponLeech			(::klib::SGameMessages & messages, ::klib::ATTACK_EFFECT testEffectBit, ::klib::ATTACK_EFFECT attackerWeaponEffect, ::gpk::s2_t finalPassthroughDamage, ::gpk::s2_t maxPoints, ::gpk::s3_t currentPoints, const ::gpk::vcc& attackerName, const ::gpk::vcc& targetName, const ::gpk::vcc& attackerWeaponName, const ::gpk::vcc& pointName, const ::gpk::vcc& gainVerb, const ::gpk::vcc& loseVerb ) {
	if(attackerWeaponEffect & testEffectBit) {
		::gpk::s3_t						actualHPGained				= ::gpk::min((::gpk::s3_t)finalPassthroughDamage, ::gpk::max(0LL, maxPoints - ::gpk::max(0LL, currentPoints)));
		if(actualHPGained > 0)
			sprintf_s(messages.Aux, "%s %s %lli %s from %s with %s.", attackerName.begin(), gainVerb.begin(), actualHPGained, pointName.begin(), targetName.begin(), attackerWeaponName.begin());
		else if(actualHPGained < 0)
			sprintf_s(messages.Aux, "%s %s %lli %s to %s with %s.", attackerName.begin(), loseVerb.begin(),   actualHPGained, pointName.begin(), targetName.begin(), attackerWeaponName.begin());
		messages.LogAuxMessage();
		currentPoints			+= actualHPGained;
	}
	return currentPoints;
}

static	_Check_return_ ::klib::SLifePoints	applyUnshieldableDamage		(const ::klib::SEntityTables & tables, ::klib::SGameMessages & messages, ::klib::CCharacter& attacker, ::klib::CCharacter& target, const ::klib::SLifePoints& damageDealt) {
	const ::klib::SLifePoints						maxPossibleDamage			=
		{	(0 > target.Points.LifeCurrent.Health	) ? 0 : target.Points.LifeCurrent.Health
		,	(0 > target.Points.LifeCurrent.Mana		) ? 0 : target.Points.LifeCurrent.Mana
		,	(0 > target.Points.LifeCurrent.Shield	) ? 0 : target.Points.LifeCurrent.Shield
		};

	const ::klib::SLifePoints						finalDamage =
		{	(	maxPossibleDamage.Health	< damageDealt.Health	) ? maxPossibleDamage.Health	: damageDealt.Health
		,	(	maxPossibleDamage.Mana		< damageDealt.Mana		) ? maxPossibleDamage.Mana		: damageDealt.Mana
		,	(	maxPossibleDamage.Shield	< damageDealt.Shield	) ? maxPossibleDamage.Shield	: damageDealt.Shield
		};

	if( finalDamage.Health	) { sprintf_s(messages.Aux, "%s does %i direct damage to %s's %s.", attacker.Name.begin(), finalDamage.Health	, target.Name.begin(), "Health"	); messages.LogAuxMessage(); }
	if( finalDamage.Mana	) { sprintf_s(messages.Aux, "%s does %i direct damage to %s's %s.", attacker.Name.begin(), finalDamage.Mana		, target.Name.begin(), "Mana"	); messages.LogAuxMessage(); }
	if( finalDamage.Shield	) { sprintf_s(messages.Aux, "%s does %i direct damage to %s's %s.", attacker.Name.begin(), finalDamage.Shield	, target.Name.begin(), "Shield"	); messages.LogAuxMessage(); }

	target.Points.LifeCurrent.Health			-= finalDamage.Health	;
	target.Points.LifeCurrent.Mana				-= finalDamage.Mana		;
	target.Points.LifeCurrent.Shield			-= finalDamage.Shield	;
	//attacker	.Recalculate();
	target		.Recalculate(tables);
	return finalDamage;
}

::klib::SLifePoints						klib::applySuccessfulHit			(const ::klib::SEntityTables & tables, ::klib::SGameMessages & messages, ::klib::CCharacter& attacker, ::klib::CCharacter& target, ::gpk::s2_t damage, ::gpk::b8_t bAddStatus, ::klib::COMBAT_STATUS grenadeStatus, ::gpk::s2_t statusTurns, const ::gpk::vcc& sourceName) {
	SLifePoints									finalDamage							= ::klib::applyShieldableDamage(tables, messages, target, damage, sourceName);
	::klib::applyArmorReflect(tables, messages, attacker, target, finalDamage.Shield, sourceName);

	attacker.Recalculate(tables);
	const SLifePoints							& directDamage						= attacker.FinalPoints.Attack.DirectDamage;
	::applyUnshieldableDamage(tables, messages, attacker, target, directDamage);

	// Clear sleep on successful hit.
	if(finalDamage.Health || finalDamage.Shield || finalDamage.Mana) {
		for(::gpk::u2_t i=0, statusCount = attacker.ActiveBonus.Status.MaxStatus; i < statusCount; ++i) {
			COMBAT_STATUS								statusBit							= (COMBAT_STATUS)(1<<i);
			if( target.ActiveBonus.Status.Status & statusBit & COMBAT_STATUS_SLEEP ) {
				if(target.Points.LifeCurrent.Health < 0)
					sprintf_s(messages.Aux, "Sweet Dreams, %s!", target.Name.begin());
				else
					sprintf_s(messages.Aux, "%s awakes from his induced nap!", target.Name.begin());
				messages.LogAuxMessage();
				target.ActiveBonus.Status.Status		= (COMBAT_STATUS)(target.ActiveBonus.Status.Status & ~statusBit);
				target.ActiveBonus.Status.TurnsLeft[i]	= 0;
				target.Recalculate(tables);

			}
		}
	}

	if(bAddStatus)
		::klib::applyAttackStatus(tables, messages, target, grenadeStatus, statusTurns, sourceName);

	return finalDamage;
}

void								klib::applyWeaponLeechEffects	(const ::klib::SEntityTables & tables, ::klib::SGameMessages & messages, ::klib::CCharacter& attacker, ::klib::CCharacter& targetReflecting, const SLifePoints& finalDamage, const ::gpk::vcc& sourceName) {
	::klib::SEntityPoints					& attackerPoints				= attacker.FinalPoints;
	::klib::SEntityFlags					& attackerFlags					= attacker.FinalFlags;
	attacker.Points.LifeCurrent.Health	= (::gpk::s2_t)::applyWeaponLeech(messages, ::klib::ATTACK_EFFECT_LEECH_HEALTH	, attackerFlags.Effect.Attack, finalDamage.Health	, attackerPoints.LifeMax.Health	, attacker.Points.LifeCurrent.Health	, attacker.Name, targetReflecting.Name, sourceName, ::gpk::view_const_string{"Health"	}, ::gpk::view_const_string{"drains"}, ::gpk::view_const_string{"loses"});
	attacker.Points.LifeCurrent.Mana	= (::gpk::s2_t)::applyWeaponLeech(messages, ::klib::ATTACK_EFFECT_LEECH_MANA	, attackerFlags.Effect.Attack, finalDamage.Mana		, attackerPoints.LifeMax.Mana	, attacker.Points.LifeCurrent.Mana		, attacker.Name, targetReflecting.Name, sourceName, ::gpk::view_const_string{"Mana"		}, ::gpk::view_const_string{"drains"}, ::gpk::view_const_string{"loses"});
	attacker.Points.LifeCurrent.Shield	= (::gpk::s2_t)::applyWeaponLeech(messages, ::klib::ATTACK_EFFECT_LEECH_SHIELD	, attackerFlags.Effect.Attack, finalDamage.Shield	, attackerPoints.LifeMax.Shield	, attacker.Points.LifeCurrent.Shield	, attacker.Name, targetReflecting.Name, sourceName, ::gpk::view_const_string{"Shield"	}, ::gpk::view_const_string{"steals"}, ::gpk::view_const_string{"gives"});
	attacker.Points.Coins				= ::applyWeaponLeech(messages, ::klib::ATTACK_EFFECT_STEAL					, attackerFlags.Effect.Attack, finalDamage.Health+finalDamage.Shield+finalDamage.Mana, 0x7FFFFFFF, attacker.Points.Coins	, attacker.Name, targetReflecting.Name, sourceName, ::gpk::view_const_string{"Coins"	}, ::gpk::view_const_string{"steals"}, ::gpk::view_const_string{"drops"});
	attacker			.Recalculate(tables);
	targetReflecting	.Recalculate(tables);
}

void								klib::applySuccessfulWeaponHit	(const ::klib::SEntityTables & tables, ::klib::SGameMessages & messages, ::klib::CCharacter& attacker, ::klib::CCharacter& targetReflecting, ::gpk::s2_t damageDealt, const ::gpk::vcc& sourceName) {
	if(targetReflecting.FinalFlags.Effect.Defend & ::klib::DEFEND_EFFECT_BLIND)	{
		const ::gpk::apod<::gpk::sc_t>			armorName						= getEntityName(tables.Armor, targetReflecting.CurrentEquip.Armor);
		applyAttackStatus(tables, messages, attacker, ::klib::COMBAT_STATUS_BLIND, 1, {armorName.begin(), (::gpk::u2_t)armorName.size()});
	}

	if( 0 == damageDealt )
		return;

	const ::klib::SEntityFlags				& attackerFlags					= attacker.FinalFlags	;
	const ::klib::SLifePoints				finalDamage 					= ::klib::applySuccessfulHit(tables, messages, attacker, targetReflecting, damageDealt, attackerFlags.Status.Inflict != COMBAT_STATUS_NONE, attackerFlags.Status.Inflict, 1, sourceName);

	// Apply combat bonuses from weapon for successful hits.
	const ::klib::SEntityPoints				attackerWeaponPoints			= ::klib::getEntityPoints(tables.Weapon, attacker.CurrentEquip.Weapon);
	::klib::applyCombatBonus(tables, messages, attacker, attackerWeaponPoints, sourceName);

	// Apply weapon effects for successful hits.
	::klib::applyWeaponLeechEffects(tables, messages, attacker, targetReflecting, finalDamage, sourceName);
}

// This function returns the damage dealt to the target
::gpk::b8_t								klib::attack					(const ::klib::SEntityTables & tables, ::klib::SGameMessages & messages, ::klib::CCharacter& attacker, ::klib::CCharacter& target) {
	// Calculate success from the hit chance and apply damage to target or just print the miss message.
	::gpk::s2_t									damageDealt						= 0;

	const ::gpk::apod<::gpk::sc_t>			attackerWeaponName				= ::klib::getEntityName(tables.Weapon, attacker.CurrentEquip.Weapon);
	::klib::SEntityPoints					& attackerPoints				= attacker.FinalPoints;

	::gpk::b8_t									bIsBlind						= true_if(attacker.ActiveBonus.Status.Status & COMBAT_STATUS_BLIND);

	if(true_if(attacker.ActiveBonus.Status.Status & COMBAT_STATUS_BLACKOUT) && (::klib::getEntityFlags(tables.Weapon, attacker.CurrentEquip.Weapon).Tech.Tech & ENTITY_TECHNOLOGY_DIGITAL)) {
		sprintf_s(messages.Aux, "This weapon was disabled by an electromagnetic pulse.");
		messages.LogAuxMessage();
		return false;
	}

	::gpk::s2_t										finalChance						= attackerPoints.Attack.Hit;
	if(bIsBlind) {
		sprintf_s(messages.Aux, "Blindness causes %s to have %u hit chance for this turn.", attacker.Name.begin(), attackerPoints.Attack.Hit >>= 1);
		messages.LogAuxMessage();
	}
	if(true_if(target.ActiveBonus.Status.Status & COMBAT_STATUS_STUN)) {
		sprintf_s(messages.Aux, "As %s is stunned, %s gains %u hit chance for this turn.", target.Name.begin(), attacker.Name.begin(), attackerPoints.Attack.Hit >> 1);
		messages.LogAuxMessage();
		finalChance							+= attackerPoints.Attack.Hit >> 1;
	}
	else if(true_if(target.ActiveBonus.Status.Status & COMBAT_STATUS_SLEEP)) {
		sprintf_s(messages.Aux, "As %s is asleep, %s gains %u hit chance for this turn.", target.Name.begin(), attacker.Name.begin(), attackerPoints.Attack.Hit / 3);
		messages.LogAuxMessage();
		finalChance							+= attackerPoints.Attack.Hit / 3;
	}
	else if(true_if(target.ActiveBonus.Status.Status & COMBAT_STATUS_BLIND)) {
		sprintf_s(messages.Aux, "As %s is blind, %s gains %u hit chance for this turn.", target.Name.begin(), attacker.Name.begin(), attackerPoints.Attack.Hit >> 2);
		messages.LogAuxMessage();
		finalChance							+= attackerPoints.Attack.Hit >> 2;
	}

	if ((rand() % 100) < finalChance ) {
		damageDealt			= attackerPoints.Attack.Damage+(rand()%(attackerPoints.Attack.Damage/10+1));
		sprintf_s(messages.Aux, "%s hits %s for: %u.", attacker.Name.begin(), target.Name.begin(), damageDealt);
		::klib::applySuccessfulWeaponHit(tables, messages, attacker, target, damageDealt, attackerWeaponName);
	}
	else {
		sprintf_s(messages.Aux, "%s misses the attack!", attacker.Name.begin());
	}
	messages.LogAuxMessage();

	if(damageDealt) {
		attacker	.Score.DamageDealt	+= damageDealt; ++attacker	.Score.AttacksHit;
		target		.Score.DamageTaken	+= damageDealt; ++target	.Score.AttacksReceived;
		attacker	.Recalculate(tables);
		target		.Recalculate(tables);
	}
	else  {
		attacker	.Score.AttacksMissed++;
		target		.Score.AttacksAvoided++;
	}
	return true;
};

static	void						applyTurnBonus					(const ::klib::SEntityTables & tables, ::klib::SGameMessages & messages, ::klib::CCharacter& character, ::gpk::s2_t& characterCurrentPoint, const ::gpk::s2_t characterMaxPoint, const ::gpk::s2_t combatBonus, const ::gpk::vcc& characterName, const ::gpk::vcc& pointName, const ::gpk::vcc & sourceName) {
	if(combatBonus > 0 && characterCurrentPoint < characterMaxPoint) {
		sprintf_s(messages.Aux, "%s gains %u %s from %s.", characterName.begin(), combatBonus, pointName.begin(), ::gpk::toString(sourceName).begin());
		messages.LogAuxMessage();
		characterCurrentPoint				+= combatBonus;
		character.Recalculate(tables);
	}
	else if(combatBonus < 0 && characterCurrentPoint) {
		sprintf_s(messages.Aux, "%s loses %u %s from %s.", characterName.begin(), combatBonus, pointName.begin(), ::gpk::toString(sourceName).begin());
		messages.LogAuxMessage();
		characterCurrentPoint				-= combatBonus;
		character.Recalculate(tables);
	}
}

void								klib::applyCombatBonus		(const ::klib::SEntityTables & tables, ::klib::SGameMessages & messages, ::klib::CCharacter& character, const ::klib::SEntityPoints& combatBonus, const ::gpk::vcc& sourceName) {
	if(0 >= character.Points.LifeCurrent.Health)	// This character is already dead
		return;

	const ::klib::SEntityPoints				& characterPoints			= character.FinalPoints;
	const ::klib::SLifePoints				& lifeMax					= characterPoints.LifeMax;
	::klib::SLifePoints						& lifeCurrent				= character.Points.LifeCurrent;

	::gpk::s2_t										finalHPAdded				= 0;

	finalHPAdded	= ::gpk::min(combatBonus.LifeCurrent.Health	, ::gpk::max(0, lifeMax.Health	- lifeCurrent.Health));	::applyTurnBonus(tables, messages, character, lifeCurrent.Health, lifeMax.Health, finalHPAdded, character.Name, ::gpk::view_const_string{"Health"}, sourceName);
	finalHPAdded	= ::gpk::min(combatBonus.LifeCurrent.Mana	, ::gpk::max(0, lifeMax.Mana	- lifeCurrent.Mana	));	::applyTurnBonus(tables, messages, character, lifeCurrent.Mana	, lifeMax.Mana	, finalHPAdded, character.Name, ::gpk::view_const_string{"Mana"  }, sourceName);
	finalHPAdded	= ::gpk::min(combatBonus.LifeCurrent.Shield	, ::gpk::max(0, lifeMax.Shield	- lifeCurrent.Shield));	::applyTurnBonus(tables, messages, character, lifeCurrent.Shield, lifeMax.Shield, finalHPAdded, character.Name, ::gpk::view_const_string{"Shield"}, sourceName);
	if(combatBonus.Coins) {
		if(combatBonus.Coins > 0) {
			sprintf_s(messages.Aux, "%s gains %llu Coins from %s.", character.Name.begin(), combatBonus.Coins, ::gpk::toString(sourceName).begin());
			messages.LogAuxMessage();
		}
		else if(combatBonus.Coins < 0 && character.Points.Coins) {
			sprintf_s(messages.Aux, "%s loses %llu Coins from %s.", character.Name.begin(), combatBonus.Coins*-1, ::gpk::toString(sourceName).begin());
			messages.LogAuxMessage();
		}
		character.Points.Coins	+= combatBonus.Coins;

		character.Recalculate(tables);
	}
};

static	void				applyRegenBonus					(::klib::SGameMessages & messages, ::klib::PASSIVE_EFFECT testEffectBit, ::klib::PASSIVE_EFFECT characterActiveEffects, ::gpk::s2_t maxPoints, ::gpk::s2_t& characterCurrentPoints, const ::gpk::vcc& pointName, const ::gpk::vcc& armorName) {
	if((testEffectBit & characterActiveEffects) && (characterCurrentPoints < maxPoints)) {
		::gpk::s2_t						pointsToAdd						= maxPoints / 20;
		pointsToAdd				= ::gpk::max(1, ::gpk::min(pointsToAdd, maxPoints-characterCurrentPoints));
		characterCurrentPoints	+= pointsToAdd;
		sprintf_s(messages.Aux, "%s regenerates %s by %i.", armorName.begin(), pointName.begin(), pointsToAdd);
		messages.LogAuxMessage();
		//getchar();
	}
}


static	void				applyPassive					(const ::klib::SEntityTables & tables, ::klib::SGameMessages & messages, ::klib::CCharacter& character, ::klib::PASSIVE_EFFECT equipmentEffects, const ::gpk::vcc& sourceName) {
	const ::klib::SEntityPoints				& characterFinalPoints			= character.FinalPoints;

	::applyRegenBonus(messages, ::klib::PASSIVE_EFFECT_LIFE_REGEN		,	equipmentEffects,	characterFinalPoints.LifeMax.Health	,	character.Points.LifeCurrent.Health	, ::gpk::view_const_string{"Health"	}, sourceName);
	::applyRegenBonus(messages, ::klib::PASSIVE_EFFECT_MANA_REGEN		,	equipmentEffects,	characterFinalPoints.LifeMax.Mana	,	character.Points.LifeCurrent.Mana	, ::gpk::view_const_string{"Mana"	}, sourceName);
	::applyRegenBonus(messages, ::klib::PASSIVE_EFFECT_SHIELD_REPAIR	,	equipmentEffects,	characterFinalPoints.LifeMax.Shield	,	character.Points.LifeCurrent.Shield	, ::gpk::view_const_string{"Shield"	}, sourceName);
	character.Recalculate(tables);
}

void						klib::applyTurnStatus			(const ::klib::SEntityTables & tables, ::klib::SGameMessages & messages, ::klib::CCharacter& character) {
	if(0 >= character.Points.LifeCurrent.Health)	// This character is already dead
		return;

	::gpk::s2_t								amount							= 0;
	const SEntityPoints&	finalPoints	= character.FinalPoints;
	for(::gpk::u2_t i=0, statusCount = character.ActiveBonus.Status.MaxStatus; i<statusCount; ++i) {
		COMBAT_STATUS statusBit = (COMBAT_STATUS)(1 << i);
		if(0 == (statusBit & character.ActiveBonus.Status.Status))
			continue;

		switch(statusBit) {
		case COMBAT_STATUS_BLEEDING	:	amount = ::gpk::max(1, finalPoints.LifeMax.Health/20); if( amount > 0 ) character.Score.DamageTaken += amount; applyShieldableDamage(tables, messages, character, amount, 0, ::gpk::view_const_string{"bleeding" });																; break;	//getchar(); break;
		case COMBAT_STATUS_POISON	:	amount = ::gpk::max(1, finalPoints.LifeMax.Health/20); if( amount > 0 ) character.Score.DamageTaken += amount; applyShieldableDamage(tables, messages, character, amount, 0, ::gpk::view_const_string{"poisoning"});																; break;	//getchar(); break;
		case COMBAT_STATUS_BURN		:	amount = ::gpk::max(1, finalPoints.LifeMax.Health/20); if( amount > 0 ) character.Score.DamageTaken += amount; applyShieldableDamage(tables, messages, character, amount, getArmorAbsorption(tables.Armor, character.CurrentEquip.Armor), ::gpk::view_const_string{"burning"	});	; break;	//getchar(); break;
		case COMBAT_STATUS_FREEZING	:	amount = ::gpk::max(1, finalPoints.LifeMax.Health/20); if( amount > 0 ) character.Score.DamageTaken += amount; applyShieldableDamage(tables, messages, character, amount, getArmorAbsorption(tables.Armor, character.CurrentEquip.Armor), ::gpk::view_const_string{"freezing"	});	; break;	//getchar(); break;
		case COMBAT_STATUS_SHOCK	:	amount = ::gpk::max(1, finalPoints.LifeMax.Health/20); if( amount > 0 ) character.Score.DamageTaken += amount; applyShieldableDamage(tables, messages, character, amount, getArmorAbsorption(tables.Armor, character.CurrentEquip.Armor), ::gpk::view_const_string{"shocked"	});	; break;	//getchar(); break;
		//case COMBAT_STATUS_STUN	:		break;
		//case COMBAT_STATUS_BLIND	:	break;
		}
	}
}

void						klib::applyTurnStatusAndBonusesAndSkipTurn(const ::klib::SEntityTables & tables, ::klib::SGameMessages & messages, ::klib::CCharacter& character) {
	if(0 >= character.Points.LifeCurrent.Health)	// This character is already dead
		return;

	//printf("");
	applyTurnStatus		(tables, messages, character);																																		if(0 >= character.Points.LifeCurrent.Health) return;
	applyCombatBonus	(tables, messages, character, character.ActiveBonus.Points.Points, "Turn Combat Bonus");																				if(0 >= character.Points.LifeCurrent.Health) return;
	::gpk::apod<::gpk::sc_t>		nameProfession			= ::klib::getEntityName		(tables.Profession, character.CurrentEquip.Profession)	; ::klib::applyCombatBonus(tables, messages, character, ::klib::getEntityPoints(tables.Profession	, character.CurrentEquip.Profession	), {nameProfession	.begin(), (::gpk::u2_t)nameProfession.size()});	if(0 >= character.Points.LifeCurrent.Health) return;
	::gpk::apod<::gpk::sc_t>		nameArmor				= ::klib::getEntityName		(tables.Armor, character.CurrentEquip.Armor)			; ::klib::applyCombatBonus(tables, messages, character, ::klib::getEntityPoints(tables.Armor		, character.CurrentEquip.Armor		), {nameArmor		.begin(), (::gpk::u2_t)nameArmor		.size()});	if(0 >= character.Points.LifeCurrent.Health) return;
	::gpk::apod<::gpk::sc_t>		nameAccessory			= ::klib::getEntityName		(tables.Accessory, character.CurrentEquip.Accessory)	; ::klib::applyCombatBonus(tables, messages, character, ::klib::getEntityPoints(tables.Accessory	, character.CurrentEquip.Accessory	), {nameAccessory	.begin(), (::gpk::u2_t)nameAccessory	.size()});	if(0 >= character.Points.LifeCurrent.Health) return;
	//::applyCombatBonus	(tables, character, getEntityPoints(tables.Vehicle	, character.CurrentEquip.Vehicle), getVehicleName	(character.CurrentEquip.Vehicle));							if(0 >= character.Points.LifeCurrent.Health) return;
	::gpk::apod<::gpk::sc_t>
	nameWeapon					= ::klib::getEntityName(tables.Weapon		, character.CurrentEquip.Weapon		); ::applyPassive(tables, messages, character, ::klib::getEntityFlags(tables.Weapon		, character.CurrentEquip.Weapon		).Effect.Passive, nameWeapon		); if(0 >= character.Points.LifeCurrent.Health) return;
	nameProfession				= ::klib::getEntityName(tables.Profession	, character.CurrentEquip.Profession	); ::applyPassive(tables, messages, character, ::klib::getEntityFlags(tables.Profession	, character.CurrentEquip.Profession	).Effect.Passive, nameProfession	); if(0 >= character.Points.LifeCurrent.Health) return;
	nameArmor					= ::klib::getEntityName(tables.Armor		, character.CurrentEquip.Armor		); ::applyPassive(tables, messages, character, ::klib::getEntityFlags(tables.Armor		, character.CurrentEquip.Armor		).Effect.Passive, nameArmor			); if(0 >= character.Points.LifeCurrent.Health) return;
	nameAccessory				= ::klib::getEntityName(tables.Accessory	, character.CurrentEquip.Accessory	); ::applyPassive(tables, messages, character, ::klib::getEntityFlags(tables.Accessory	, character.CurrentEquip.Accessory	).Effect.Passive, nameAccessory		); if(0 >= character.Points.LifeCurrent.Health) return;
	//applyPassive		(tables, character, getFlagsVehicle		(tables, character.CurrentEquip.Vehicle		).Effect.Passive, ::klib::getEntityName(tables.Vehicle		, character.CurrentEquip.Vehicle	)); if(0 >= character.Points.LifeCurrent.Health) return;

	character.ActiveBonus.Points.NextTurn(); character.Recalculate(tables);
	character.ActiveBonus.Status.NextTurn(); character.Recalculate(tables);
	//printf("");
}

void					klib::applyEnemyTurnStatus(const ::klib::SEntityTables & tables, ::klib::SGameMessages & messages, ::klib::CCharacter& character) {
	if(0 >= character.Points.LifeCurrent.Health)	// This character is already dead
		return;

	::gpk::s2_t							amount				= 0;
	const SEntityPoints			& finalPoints		= character.FinalPoints;
	for(::gpk::u2_t i = 0, statusCount = character.ActiveBonus.Status.MaxStatus; i<statusCount; ++i) {
		COMBAT_STATUS statusBit = (COMBAT_STATUS)(1 << i);
		if(0 == (statusBit & character.ActiveBonus.Status.Status))
			continue;

		switch(statusBit) {
		case COMBAT_STATUS_BLEEDING	:	amount = ::gpk::max(1, finalPoints.LifeMax.Health / 20); if(amount > 0) character.Score.DamageTaken += amount; ::klib::applyShieldableDamage(tables, messages, character, amount, 0, ::gpk::view_const_string{"bleeding" });													; break;
		case COMBAT_STATUS_POISON	:	amount = ::gpk::max(1, finalPoints.LifeMax.Health / 20); if(amount > 0) character.Score.DamageTaken += amount; ::klib::applyShieldableDamage(tables, messages, character, amount, 0, ::gpk::view_const_string{"poisoning"});													; break;
		case COMBAT_STATUS_BURN		:	amount = ::gpk::max(1, finalPoints.LifeMax.Health / 20); if(amount > 0) character.Score.DamageTaken += amount; ::klib::applyShieldableDamage(tables, messages, character, amount, ::klib::getArmorAbsorption(tables.Armor, character.CurrentEquip.Armor), ::gpk::view_const_string{"burning"	});	; break;
		case COMBAT_STATUS_FREEZING	:	amount = ::gpk::max(1, finalPoints.LifeMax.Health / 20); if(amount > 0) character.Score.DamageTaken += amount; ::klib::applyShieldableDamage(tables, messages, character, amount, ::klib::getArmorAbsorption(tables.Armor, character.CurrentEquip.Armor), ::gpk::view_const_string{"freezing"	});	; break;
		case COMBAT_STATUS_SHOCK	:	amount = ::gpk::max(1, finalPoints.LifeMax.Health / 20); if(amount > 0) character.Score.DamageTaken += amount; ::klib::applyShieldableDamage(tables, messages, character, amount, ::klib::getArmorAbsorption(tables.Armor, character.CurrentEquip.Armor), ::gpk::view_const_string{"shocked"	});	; break;
		//case COMBAT_STATUS_STUN	:		break;
		//case COMBAT_STATUS_BLIND	:	break;
		}
	}
}

void					klib::applyEnemyTurnStatusAndBonusesAndSkipTurn			(const ::klib::SEntityTables & tables, ::klib::SGameMessages & messages, ::klib::CCharacter& character) {
	(void)messages;
	if(0 >= character.Points.LifeCurrent.Health)	// This character is already dead
		return;

	character.ActiveBonus.Points.NextEnemyTurn();
	character.Recalculate(tables);
	character.ActiveBonus.Status.NextEnemyTurn();
	character.Recalculate(tables);
	//printf("");
}

void							klib::applyRoundStatusAndBonusesAndSkipRound	(const ::klib::SEntityTables & tables, ::klib::SGameMessages & messages, ::klib::CCharacter& character) {
	if(0 >= character.Points.LifeCurrent.Health)	// This character is already dead
		return;
	(void)tables, (void)messages;

	character.ActiveBonus.Points.NextRound();
	character.ActiveBonus.Status.NextRound();

	//printf("");
}

::gpk::b8_t							klib::executeItem			(const ::klib::SEntityTables & tables, ::klib::SGameMessages & messages, ::gpk::s2_t indexInventory, CCharacter& user, CCharacter& target) {

	const SItem							& item						= user.Goods.Inventory.Items[indexInventory].Entity;
	::gpk::apod<::gpk::sc_t>			itemName					= ::klib::getItemName(item);
	::gpk::b8_t								bUsedItem					= false;

	sprintf_s(messages.Aux, "%s uses: %s.", user.Name.begin(), itemName.begin());
	messages.LogAuxMessage();
	switch(itemDescriptions[item.Definition].Type ) {
	case ITEM_TYPE_POTION:
		bUsedItem						= ::klib::usePotion(tables, messages, item, user);
		break;
	case ITEM_TYPE_GRENADE:
		bUsedItem						= ::klib::useGrenade(tables, messages, item, user, target);
		break;
	default:
		sprintf_s(messages.Aux, "This item type does nothing yet... But we still remove it from your inventory!");
		messages.LogAuxMessage();
	}

	if(bUsedItem)
		user.Goods.Inventory.Items.DecreaseEntity(indexInventory);

	return bUsedItem;
}
