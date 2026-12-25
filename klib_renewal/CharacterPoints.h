#include "EntityHelper.h"
#include "EntityImpl.h"

#ifndef __CHARACTERPOINTS_H__0298734092864380972346234__
#define __CHARACTERPOINTS_H__0298734092864380972346234__

namespace klib
{
#pragma pack(push, 1)
	// This struct holds a counter for every action that we want to record mostly for score purposes.
	struct SCharacterScore {
		::gpk::u3_t					MoneyEarned				= 0;
		::gpk::u3_t					MoneySpent				= 0;

		::gpk::u3_t					DamageDealt				= 0;
		::gpk::u3_t					DamageTaken				= 0;

		::gpk::u2_t					TurnsPlayed				= 0;

		::gpk::u2_t					BattlesWon				= 0;
		::gpk::u2_t					BattlesLost				= 0;

		::gpk::u2_t					EscapesSucceeded		= 0;
		::gpk::u2_t					EscapesFailed			= 0;

		::gpk::u2_t					EnemiesKilled			= 0;
		::gpk::u2_t					AttacksHit				= 0;
		::gpk::u2_t					AttacksMissed			= 0;
		::gpk::u2_t					AttacksReceived			= 0;
		::gpk::u2_t					AttacksAvoided			= 0;

		::gpk::u2_t					UsedPotions				= 0;
		::gpk::u2_t					UsedGrenades			= 0;

		::gpk::u2_t					CompletedResearch		= 0;
		::gpk::u2_t					CompletedProduction		= 0;
		::gpk::u2_t					CompletedUpgrade		= 0;
	};


	// This structure holds the max and current values for a given point gauge such as health or shield which can't reach either a lower level than 0 or a higher level than the max value
	struct SPointGauge {
		::gpk::s2_t						Max		;
		::gpk::s2_t						Current	;
		// -------------------------
		SPointGauge&				operator =				(::gpk::s2_t valueToClamp)								{ Current  = (valueToClamp < Max) ? valueToClamp : Max; Current = (Current < 0) ? 0 : Current; return *this; };
		SPointGauge&				operator-=				(::gpk::s2_t valueToClamp)								{ Current -= valueToClamp; operator=(Current);	return *this; };
		SPointGauge&				operator+=				(::gpk::s2_t valueToClamp)								{ Current += valueToClamp; operator=(Current);	return *this; };

		SPointGauge&				operator =				(const SPointGauge& other)				noexcept	{ Max  = other.Max; Current  = other.Current;	return *this; }
		SPointGauge&				operator-=				(const SPointGauge& other)				noexcept	{ Max -= other.Max; Current -= other.Current;	return *this; }
		SPointGauge&				operator+=				(const SPointGauge& other)				noexcept	{ Max += other.Max; Current += other.Current;	return *this; }
	};

	struct SEntityGauges {
		SPointGauge					Health	;
		SPointGauge					Mana	;
		SPointGauge					Shield	;

		void						Print					()								const				{
			::gpk::sc_t							formatted[64]			= {};
			::sprintf_s(formatted, "%i/%i", Health	.Current, Health	.Max); ::printf("Health .....: %s.\n", formatted);
			::sprintf_s(formatted, "%i/%i", Mana	.Current, Mana		.Max); ::printf("Mana -------: %s.\n", formatted);
			::sprintf_s(formatted, "%i/%i", Shield	.Current, Shield	.Max); ::printf("Shield .....: %s.\n", formatted);
		}
	};

#pragma pack(pop)
}

#endif __CHARACTERPOINTS_H__0298734092864380972346234__
