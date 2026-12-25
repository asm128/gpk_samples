#include <cstdint>
#include "../../gpk/llc/gpk_typeint.h"
#include <cstdio>

#ifndef __COMBATPOINTS_H__928374092873409238650160213__
#define __COMBATPOINTS_H__928374092873409238650160213__

nmsp klib
{
#pragma pack(push, 1)

	stct SLifePointsMultiplier {
							::gpk::f3_t						Health	;
							::gpk::f3_t						Mana	;
							::gpk::f3_t						Shield	;

		inxp	SLifePointsMultiplier		oper *				(cnst ::gpk::s2_t level)									csnx	{ rtrn { Health*level , Mana*level , Shield*level }; }
							void						Print					()														csnx	{
			::printf("Health .....: %f.\n",	Health	);
			::printf("Mana -------: %f.\n",	Mana	);
			::printf("Shield .....: %f.\n",	Shield	);
		}
	};

	stct SLifePoints {
							::gpk::s2_t						Health	;
							::gpk::s2_t						Mana	;
							::gpk::s2_t						Shield	;

		inxp	::gpk::b8_t						oper ==				(cnst SLifePoints& other)								csnx	{ rtrn Health == other.Health && Mana == other.Mana && Shield == other.Shield; }
		inxp	SLifePoints					oper +				(cnst SLifePoints& other)								csnx	{ rtrn { Health+other.Health, Mana+other.Mana, Shield+other.Shield }; }
		inxp	SLifePoints					oper -				(cnst SLifePoints& other)								csnx	{ rtrn { Health-other.Health, Mana-other.Mana, Shield-other.Shield }; }
		inln				SLifePoints					oper *				(cnst SLifePointsMultiplier& other)					csnx	{ 
			::gpk::f3_t												health					= Health	*	other.Health	;
			::gpk::f3_t												mana					= Mana		*	other.Mana		;
			::gpk::f3_t												shield					= Shield	*	other.Shield	;

			health											= (	health	< 0 &&	health	> -1.0) ? -1.000000001 : (	health	> 0 &&	health	< 1.0) ?	health	= 1.000000001 : health	;
			mana											= (	mana	< 0 &&	mana	> -1.0) ? -1.000000001 : (	mana	> 0 &&	mana	< 1.0) ?	mana	= 1.000000001 : mana	;
			shield											= (	shield	< 0 &&	shield	> -1.0) ? -1.000000001 : (	shield	> 0 &&	shield	< 1.0) ?	shield	= 1.000000001 : shield	;

			rtrn	{ (::gpk::s2_t)health	
					, (::gpk::s2_t)mana	
					, (::gpk::s2_t)shield	
					}; 
		}

							SLifePoints&				oper +=				(cnst SLifePoints& other)										nxpt	{ 
			Health											+= other.Health; 
			Mana											+= other.Mana; 
			Shield											+= other.Shield; 
			rtrn *this; 
		}
			
							void						Print					()														cnst				{
			::printf("Health .....: %i.\n",	Health	);
			::printf("Mana -------: %i.\n",	Mana	);
			::printf("Shield .....: %i.\n",	Shield	);
		}
	};

	stct SFitnessPointsMultiplier {
		::gpk::f3_t											Attack					;
		::gpk::f3_t											Movement				;
		::gpk::f3_t											Reflexes				;
		::gpk::f3_t											Sight					;

		cxpr			SFitnessPointsMultiplier	oper *				(cnst ::gpk::s2_t level)									csnx	{ rtrn { Attack*level, Movement*level, Reflexes*level, Sight*level }; }

		void											Print					()														cnst				{
			::printf("Attack .....: %f.\n",	Attack		);
			::printf("Movement ---: %f.\n",	Movement	);
			::printf("Reflexes ...: %f.\n",	Reflexes	);
		}
	};

	stct SFitnessPoints {
		::gpk::s2_t											Attack		;
		::gpk::s2_t											Movement	;
		::gpk::s2_t											Reflexes	;
		::gpk::s2_t											Sight		;

		cxpr			SFitnessPoints				oper +				(cnst SFitnessPoints& other)							csnx	{ rtrn { Attack+other.Attack, Movement+other.Movement, Reflexes+other.Reflexes , Sight+other.Sight }; }
		cxpr			SFitnessPoints				oper -				(cnst SFitnessPoints& other)							csnx	{ rtrn { Attack-other.Attack, Movement-other.Movement, Reflexes-other.Reflexes , Sight-other.Sight }; }
							SFitnessPoints&				oper+=				(cnst SFitnessPoints& other)									nxpt	{ Attack += other.Attack; Movement += other.Movement; Reflexes += other.Reflexes; Sight += other.Sight; rtrn *this; }
							SFitnessPoints				oper *				(cnst SFitnessPointsMultiplier& other)					cnst				{ 
			::gpk::f3_t												attack					= Attack	*	other.Attack	;
			::gpk::f3_t												movement				= Movement	*	other.Movement	;
			::gpk::f3_t												reflexes				= Reflexes	*	other.Reflexes	;
			::gpk::f3_t												sight					= Sight		*	other.Sight		;

			attack											= (	attack		< 0 &&	attack		> -1.0) ? -1.000000001 : (	attack		> 0 &&	attack		< 1.0) ?	attack		= 1.000000001 : attack		;
			movement										= (	movement	< 0 &&	movement	> -1.0) ? -1.000000001 : (	movement	> 0 &&	movement	< 1.0) ?	movement	= 1.000000001 : movement	;
			reflexes										= (	reflexes	< 0 &&	reflexes	> -1.0) ? -1.000000001 : (	reflexes	> 0 &&	reflexes	< 1.0) ?	reflexes	= 1.000000001 : reflexes	;
			sight											= (	sight		< 0 &&	sight		> -1.0) ? -1.000000001 : (	sight		> 0 &&	sight		< 1.0) ?	sight		= 1.000000001 : sight		;

			rtrn	{ (::gpk::s2_t)attack		
					, (::gpk::s2_t)movement	
					, (::gpk::s2_t)reflexes	
					, (::gpk::s2_t)sight		
					}; 
		}

							void						Print					()														cnst				{
			::printf("Attack .....: %i.\n",	Attack		);
			::printf("Movement ---: %i.\n",	Movement	);
			::printf("Reflexes ...: %i.\n",	Reflexes	);
			::printf("Sight ------: %i.\n",	Sight		);
		}
	};

	stct SAttackPointsMultiplier {
							::gpk::f3_t						Hit						;
							::gpk::f3_t						Damage					;
							SLifePointsMultiplier		DirectDamage			;
							::gpk::f3_t						Absorption				;
							::gpk::f3_t						Range					;

		cxpr			SAttackPointsMultiplier		oper *				(cnst ::gpk::s2_t level)									csnx	{ rtrn { Hit*level, Damage*level, DirectDamage*level, Absorption*level, Range*level }; }

							void						Print					()														cnst				{
			::printf("Hit ........: %f.\n",	Hit			);
			::printf("Damage .....: %f.\n",	Damage		);
			::printf("- Extra Point Damage:\n");
			DirectDamage.Print();
			::printf("Absorption -: %f.\n",	Absorption	);
			::printf("Range ......: %f.\n",	Range		);
		}
	};

	stct SAttackPoints {
							::gpk::s2_t						Hit						;
							::gpk::s2_t						Damage					;
							SLifePoints					DirectDamage			;
							::gpk::s2_t						Absorption				;
							::gpk::s2_t						Range					;

		cxpr			SAttackPoints				oper +				(cnst SAttackPoints& other)							csnx	{ rtrn { Hit+other.Hit, Damage+other.Damage, DirectDamage+other.DirectDamage, Absorption+other.Absorption, Range+other.Range }; }
		cxpr			SAttackPoints				oper -				(cnst SAttackPoints& other)							csnx	{ rtrn { Hit-other.Hit, Damage-other.Damage, DirectDamage-other.DirectDamage, Absorption-other.Absorption, Range-other.Range }; }
							SAttackPoints				oper *				(cnst SAttackPointsMultiplier& other)					cnst				{ 
			::gpk::f3_t												hit						= Hit			*	other.Hit			;
			::gpk::f3_t												damage					= Damage		*	other.Damage		;
			::gpk::f3_t												absorption				= Absorption	*	other.Absorption	;
			::gpk::f3_t												range					= Range			*	other.Range			;

			hit												= (	hit			< 0 &&	hit			> -1.0) ? -1.000000001 : (	hit			> 0 &&	hit			< 1.0) ?	hit			= 1.000000001 : hit			;
			damage											= (	damage		< 0 &&	damage		> -1.0) ? -1.000000001 : (	damage		> 0 &&	damage		< 1.0) ?	damage		= 1.000000001 : damage		;
			absorption										= (	absorption	< 0 &&	absorption	> -1.0) ? -1.000000001 : (	absorption	> 0 &&	absorption	< 1.0) ?	absorption	= 1.000000001 : absorption	;
			range											= (	range		< 0 &&	range		> -1.0) ? -1.000000001 : (	range		> 0 &&	range		< 1.0) ?	range		= 1.000000001 : range		;

			rtrn	{ (::gpk::s2_t)hit			
					, (::gpk::s2_t)damage		
					, DirectDamage * other.DirectDamage
					, (::gpk::s2_t)absorption	
					, (::gpk::s2_t)range		
				}; 
		}

							SAttackPoints&				oper +=				(cnst SAttackPoints& other)									nxpt	{ 
			Hit												+= other.Hit; 
			Damage											+= other.Damage; 
			DirectDamage									+= other.DirectDamage; 
			Absorption										+= other.Absorption; 
			Range											+= other.Range; 
			rtrn *this; 
		}

							void						Print					()														cnst				{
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
