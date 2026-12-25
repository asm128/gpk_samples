#include "CombatPoints.h"
#include "CombatStatus.h"

#ifndef KLIB_ENTITYPOINTS_H__9238409723640921876409234__
#define KLIB_ENTITYPOINTS_H__9238409723640921876409234__

nmsp klib
{
#pragma pack(push, 1)

	stct SEntityPointsMultiplier {
							SLifePointsMultiplier		LifeMax										= {};
							SLifePointsMultiplier		LifeCurrent									= {};
							SAttackPointsMultiplier		Attack										= {};
							SFitnessPointsMultiplier	Fitness										= {};
							::gpk::f3_t						Coins										= 1.0;
							::gpk::f3_t						PriceBuy									= 1.0;
							::gpk::f3_t						CostMaintenance								= 1.0;

		cxpr										SEntityPointsMultiplier						()															= dflt;
		cxpr										SEntityPointsMultiplier
			(	cnst SLifePointsMultiplier			& lifeMax
			,	cnst SLifePointsMultiplier			& lifeCurrent
			,	cnst SAttackPointsMultiplier		& attack
			,	cnst SFitnessPointsMultiplier		& fitness
			,	::gpk::f3_t								coins
			,	::gpk::f3_t								priceBuy
			,	::gpk::f3_t								costMaintenance
			)
				: LifeMax				(lifeMax				)
				, LifeCurrent			(lifeCurrent			)
				, Attack				(attack					)
				, Fitness				(fitness				)
				, Coins					(coins					)
				, PriceBuy				(priceBuy				)
				, CostMaintenance		(costMaintenance		)
		{}

		inxp	SEntityPointsMultiplier		oper *									(cnst ::gpk::s2_t level)					cnst				{ rtrn { LifeMax*level, LifeCurrent*level, Attack*level, Fitness*level, Coins*level, PriceBuy*level, CostMaintenance*level }; }
							void						Print										()										cnst				{
			printf("- Max Life:\n");		LifeMax		.Print();
			printf("- Current Life:\n");	LifeCurrent	.Print();
			printf("- Attack Points:\n");	Attack		.Print();
			printf("- Fitness Points:\n");	Fitness		.Print();
			printf("- Coins...........: %f.\n", Coins);
			printf("- Buy Price.......: %f.\n", PriceBuy);
			printf("- Maintenace Cost.: %f.\n", CostMaintenance);
		}
	};

	//
	stct SEntityPoints {
							SLifePoints					LifeMax			;
							SLifePoints					LifeCurrent		;
							SAttackPoints				Attack			;
							SFitnessPoints				Fitness			;

							::gpk::s3_t						Coins			;
							::gpk::s3_t						PriceBuy		;
							::gpk::s3_t						CostMaintenance	;

							void						Print										()										cnst				{
			printf("- Max Life:\n");			LifeMax		.Print();
			printf("- Current Life:\n");		LifeCurrent	.Print();
			//printf("- Life Gauges:\n");		LifeGauges	.Print();
			printf("- Attack Points:\n");		Attack		.Print();
			printf("- Fitness Points:\n");		Fitness		.Print();

			printf("- Coins.............: %i.\n", (::gpk::s2_t)Coins);
			printf("- Buy Price.........: %i.\n", (::gpk::s2_t)PriceBuy);
			printf("- Maintenance Cost..: %i.\n", (::gpk::s2_t)CostMaintenance);
		}

		inxp	SEntityPoints				oper+									(cnst SEntityPoints& other)			csnx	{ rtrn { LifeMax + other.LifeMax, LifeCurrent + other.LifeCurrent, Attack + other.Attack, Fitness + other.Fitness, Coins + other.Coins, PriceBuy + other.PriceBuy, CostMaintenance + other.CostMaintenance }; }
		inxp	SEntityPoints				oper-									(cnst SEntityPoints& other)			csnx	{ rtrn { LifeMax - other.LifeMax, LifeCurrent - other.LifeCurrent, Attack - other.Attack, Fitness - other.Fitness, Coins - other.Coins, PriceBuy - other.PriceBuy, CostMaintenance - other.CostMaintenance }; }

		inln				SEntityPoints				oper*									(cnst SEntityPointsMultiplier& other)	csnx	{
			::gpk::f3_t												coins										= Coins				*	other.Coins				;
			::gpk::f3_t												priceBuy									= PriceBuy			*	other.PriceBuy			;
			::gpk::f3_t												costMaintenance								= CostMaintenance	*	other.CostMaintenance	;

			coins											= (	coins			< 0 &&	coins			> -1.0) ? -1.000000001 : (	coins			> 0 &&	coins			< 1.0) ?	coins			= 1.000000001 : coins			;
			priceBuy										= (	priceBuy		< 0 &&	priceBuy		> -1.0) ? -1.000000001 : (	priceBuy		> 0 &&	priceBuy		< 1.0) ?	priceBuy		= 1.000000001 : priceBuy		;
			costMaintenance									= (	costMaintenance	< 0 &&	costMaintenance	> -1.0) ? -1.000000001 : (	costMaintenance	> 0 &&	costMaintenance	< 1.0) ?	costMaintenance	= 1.000000001 : costMaintenance	;

			rtrn	{ LifeMax					*	other.LifeMax
					, LifeCurrent				*	other.LifeCurrent
					, Attack					*	other.Attack
					, Fitness					*	other.Fitness
					, (::gpk::s2_t)(coins			)
					, (::gpk::s2_t)(priceBuy		)
					, (::gpk::s2_t)(costMaintenance	)
					};
		}
	};

	// Can be status immunity, status inflict, attack effect, defend effect or passive effect and the allowance of tech, attack types and entity grades.
	stct SEntityFlags {
							SEntityEffect				Effect			;
							SEntityStatus				Status			;
							SEntityGrade				Tech			;

		inxp	::gpk::b8_t						oper==		(cnst SEntityFlags& other)											csnx	{ rtrn Effect == other.Effect && Status == other.Status && Tech == other.Tech;	}
		inxp	SEntityFlags				oper|		(cnst SEntityFlags& other)											csnx	{ rtrn { Effect | other.Effect, Status | other.Status, Tech | other.Tech };		}

							void						Print			()																	cnst				{
			Effect	.Print();
			Status	.Print();
			Tech	.Print();
		}
	};

	stct SEntityCombo {
							SEntityPoints				Points	;
							SEntityFlags				Flags	;

		inln				SEntityCombo				oper*		(cnst SEntityPointsMultiplier& other)								csnx	{ rtrn { Points * other, Flags };													}
		inxp	SEntityCombo				oper+		(cnst SEntityCombo& other)											csnx	{ rtrn { Points + other.Points,  Flags | other.Flags };							}

							void						Print			()																	cnst				{
			printf("- Status Points:\n"	); Points	.Print();
			printf("- Status Flags:\n"	); Flags	.Print();
		}
	};

#pragma pack(pop)
} // klib

#endif // KLIB_ENTITYPOINTS_H__9238409723640921876409234__

