#include <cstdint>
#include "../../gpk/llc/gpk_typeint.h"
#include <cstdio>

#ifndef __COMBATPOINTS_H__928374092873409238650160213__
#define __COMBATPOINTS_H__928374092873409238650160213__

namespace klib
{
#pragma pack(push, 1)

	struct SLifePointsMultiplier {
							::gpk::f3_t						Health	;
							::gpk::f3_t						Mana	;
							::gpk::f3_t						Shield	;

		inline constexpr	SLifePointsMultiplier		operator *				(const ::gpk::s2_t level)									const	noexcept	{ return { Health*level , Mana*level , Shield*level }; }
							void						Print					()														const	noexcept	{
			::printf("Health .....: %f.\n",	Health	);
			::printf("Mana -------: %f.\n",	Mana	);
			::printf("Shield .....: %f.\n",	Shield	);
		}
	};

	struct SLifePoints {
							::gpk::s2_t						Health	;
							::gpk::s2_t						Mana	;
							::gpk::s2_t						Shield	;

		inline constexpr	::gpk::b8_t						operator ==				(const SLifePoints& other)								const	noexcept	{ return Health == other.Health && Mana == other.Mana && Shield == other.Shield; }
		inline constexpr	SLifePoints					operator +				(const SLifePoints& other)								const	noexcept	{ return { Health+other.Health, Mana+other.Mana, Shield+other.Shield }; }
		inline constexpr	SLifePoints					operator -				(const SLifePoints& other)								const	noexcept	{ return { Health-other.Health, Mana-other.Mana, Shield-other.Shield }; }
		inline				SLifePoints					operator *				(const SLifePointsMultiplier& other)					const	noexcept	{ 
			::gpk::f3_t												health					= Health	*	other.Health	;
			::gpk::f3_t												mana					= Mana		*	other.Mana		;
			::gpk::f3_t												shield					= Shield	*	other.Shield	;

			health											= (	health	< 0 &&	health	> -1.0) ? -1.000000001 : (	health	> 0 &&	health	< 1.0) ?	health	= 1.000000001 : health	;
			mana											= (	mana	< 0 &&	mana	> -1.0) ? -1.000000001 : (	mana	> 0 &&	mana	< 1.0) ?	mana	= 1.000000001 : mana	;
			shield											= (	shield	< 0 &&	shield	> -1.0) ? -1.000000001 : (	shield	> 0 &&	shield	< 1.0) ?	shield	= 1.000000001 : shield	;

			return	{ (::gpk::s2_t)health	
					, (::gpk::s2_t)mana	
					, (::gpk::s2_t)shield	
					}; 
		}

							SLifePoints&				operator +=				(const SLifePoints& other)										noexcept	{ 
			Health											+= other.Health; 
			Mana											+= other.Mana; 
			Shield											+= other.Shield; 
			return *this; 
		}
			
							void						Print					()														const				{
			::printf("Health .....: %i.\n",	Health	);
			::printf("Mana -------: %i.\n",	Mana	);
			::printf("Shield .....: %i.\n",	Shield	);
		}
	};

	struct SFitnessPointsMultiplier {
		::gpk::f3_t											Attack					;
		::gpk::f3_t											Movement				;
		::gpk::f3_t											Reflexes				;
		::gpk::f3_t											Sight					;

		constexpr			SFitnessPointsMultiplier	operator *				(const ::gpk::s2_t level)									const	noexcept	{ return { Attack*level, Movement*level, Reflexes*level, Sight*level }; }

		void											Print					()														const				{
			::printf("Attack .....: %f.\n",	Attack		);
			::printf("Movement ---: %f.\n",	Movement	);
			::printf("Reflexes ...: %f.\n",	Reflexes	);
		}
	};

	struct SFitnessPoints {
		::gpk::s2_t											Attack		;
		::gpk::s2_t											Movement	;
		::gpk::s2_t											Reflexes	;
		::gpk::s2_t											Sight		;

		constexpr			SFitnessPoints				operator +				(const SFitnessPoints& other)							const	noexcept	{ return { Attack+other.Attack, Movement+other.Movement, Reflexes+other.Reflexes , Sight+other.Sight }; }
		constexpr			SFitnessPoints				operator -				(const SFitnessPoints& other)							const	noexcept	{ return { Attack-other.Attack, Movement-other.Movement, Reflexes-other.Reflexes , Sight-other.Sight }; }
							SFitnessPoints&				operator+=				(const SFitnessPoints& other)									noexcept	{ Attack += other.Attack; Movement += other.Movement; Reflexes += other.Reflexes; Sight += other.Sight; return *this; }
							SFitnessPoints				operator *				(const SFitnessPointsMultiplier& other)					const				{ 
			::gpk::f3_t												attack					= Attack	*	other.Attack	;
			::gpk::f3_t												movement				= Movement	*	other.Movement	;
			::gpk::f3_t												reflexes				= Reflexes	*	other.Reflexes	;
			::gpk::f3_t												sight					= Sight		*	other.Sight		;

			attack											= (	attack		< 0 &&	attack		> -1.0) ? -1.000000001 : (	attack		> 0 &&	attack		< 1.0) ?	attack		= 1.000000001 : attack		;
			movement										= (	movement	< 0 &&	movement	> -1.0) ? -1.000000001 : (	movement	> 0 &&	movement	< 1.0) ?	movement	= 1.000000001 : movement	;
			reflexes										= (	reflexes	< 0 &&	reflexes	> -1.0) ? -1.000000001 : (	reflexes	> 0 &&	reflexes	< 1.0) ?	reflexes	= 1.000000001 : reflexes	;
			sight											= (	sight		< 0 &&	sight		> -1.0) ? -1.000000001 : (	sight		> 0 &&	sight		< 1.0) ?	sight		= 1.000000001 : sight		;

			return	{ (::gpk::s2_t)attack		
					, (::gpk::s2_t)movement	
					, (::gpk::s2_t)reflexes	
					, (::gpk::s2_t)sight		
					}; 
		}

							void						Print					()														const				{
			::printf("Attack .....: %i.\n",	Attack		);
			::printf("Movement ---: %i.\n",	Movement	);
			::printf("Reflexes ...: %i.\n",	Reflexes	);
			::printf("Sight ------: %i.\n",	Sight		);
		}
	};

	struct SAttackPointsMultiplier {
							::gpk::f3_t						Hit						;
							::gpk::f3_t						Damage					;
							SLifePointsMultiplier		DirectDamage			;
							::gpk::f3_t						Absorption				;
							::gpk::f3_t						Range					;

		constexpr			SAttackPointsMultiplier		operator *				(const ::gpk::s2_t level)									const	noexcept	{ return { Hit*level, Damage*level, DirectDamage*level, Absorption*level, Range*level }; }

							void						Print					()														const				{
			::printf("Hit ........: %f.\n",	Hit			);
			::printf("Damage .....: %f.\n",	Damage		);
			::printf("- Extra Point Damage:\n");
			DirectDamage.Print();
			::printf("Absorption -: %f.\n",	Absorption	);
			::printf("Range ......: %f.\n",	Range		);
		}
	};

	struct SAttackPoints {
							::gpk::s2_t						Hit						;
							::gpk::s2_t						Damage					;
							SLifePoints					DirectDamage			;
							::gpk::s2_t						Absorption				;
							::gpk::s2_t						Range					;

		constexpr			SAttackPoints				operator +				(const SAttackPoints& other)							const	noexcept	{ return { Hit+other.Hit, Damage+other.Damage, DirectDamage+other.DirectDamage, Absorption+other.Absorption, Range+other.Range }; }
		constexpr			SAttackPoints				operator -				(const SAttackPoints& other)							const	noexcept	{ return { Hit-other.Hit, Damage-other.Damage, DirectDamage-other.DirectDamage, Absorption-other.Absorption, Range-other.Range }; }
							SAttackPoints				operator *				(const SAttackPointsMultiplier& other)					const				{ 
			::gpk::f3_t												hit						= Hit			*	other.Hit			;
			::gpk::f3_t												damage					= Damage		*	other.Damage		;
			::gpk::f3_t												absorption				= Absorption	*	other.Absorption	;
			::gpk::f3_t												range					= Range			*	other.Range			;

			hit												= (	hit			< 0 &&	hit			> -1.0) ? -1.000000001 : (	hit			> 0 &&	hit			< 1.0) ?	hit			= 1.000000001 : hit			;
			damage											= (	damage		< 0 &&	damage		> -1.0) ? -1.000000001 : (	damage		> 0 &&	damage		< 1.0) ?	damage		= 1.000000001 : damage		;
			absorption										= (	absorption	< 0 &&	absorption	> -1.0) ? -1.000000001 : (	absorption	> 0 &&	absorption	< 1.0) ?	absorption	= 1.000000001 : absorption	;
			range											= (	range		< 0 &&	range		> -1.0) ? -1.000000001 : (	range		> 0 &&	range		< 1.0) ?	range		= 1.000000001 : range		;

			return	{ (::gpk::s2_t)hit			
					, (::gpk::s2_t)damage		
					, DirectDamage * other.DirectDamage
					, (::gpk::s2_t)absorption	
					, (::gpk::s2_t)range		
				}; 
		}

							SAttackPoints&				operator +=				(const SAttackPoints& other)									noexcept	{ 
			Hit												+= other.Hit; 
			Damage											+= other.Damage; 
			DirectDamage									+= other.DirectDamage; 
			Absorption										+= other.Absorption; 
			Range											+= other.Range; 
			return *this; 
		}

							void						Print					()														const				{
			::printf("Hit ........: %i.\n",	Hit			);
			::printf("Damage .....: %i.\n",	Damage		);
			::printf("- Extra Point Damage:\n");
			DirectDamage.Print();
			::printf("Absorption -: %%%i.\n",	Absorption	);
			::printf("Range ......: %%%i.\n",	Range		);
		}
	};

#pragma pack(pop)
} //namespace

#endif // __COMBATPOINTS_H__928374092873409238650160213__
