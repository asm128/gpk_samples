#include "CombatPoints.h"
#include "CombatStatus.h"

#ifndef KLIB_ENTITYPOINTS_H__9238409723640921876409234__
#define KLIB_ENTITYPOINTS_H__9238409723640921876409234__

namespace klib
{
#pragma pack(push, 1)

	struct SEntityPointsMultiplier {
							SLifePointsMultiplier		LifeMax										= {};
							SLifePointsMultiplier		LifeCurrent									= {};
							SAttackPointsMultiplier		Attack										= {};
							SFitnessPointsMultiplier	Fitness										= {};
							::gpk::f3_t						Coins										= 1.0;
							::gpk::f3_t						PriceBuy									= 1.0;
							::gpk::f3_t						CostMaintenance								= 1.0;

		constexpr										SEntityPointsMultiplier						()															= default;
		constexpr										SEntityPointsMultiplier
			(	const SLifePointsMultiplier			& lifeMax
			,	const SLifePointsMultiplier			& lifeCurrent
			,	const SAttackPointsMultiplier		& attack
			,	const SFitnessPointsMultiplier		& fitness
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

		inline constexpr	SEntityPointsMultiplier		operator *									(const ::gpk::s2_t level)					const				{ return { LifeMax*level, LifeCurrent*level, Attack*level, Fitness*level, Coins*level, PriceBuy*level, CostMaintenance*level }; }
							void						Print										()										const				{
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
	struct SEntityPoints {
							SLifePoints					LifeMax			;
							SLifePoints					LifeCurrent		;
							SAttackPoints				Attack			;
							SFitnessPoints				Fitness			;

							::gpk::s3_t						Coins			;
							::gpk::s3_t						PriceBuy		;
							::gpk::s3_t						CostMaintenance	;

							void						Print										()										const				{
			printf("- Max Life:\n");			LifeMax		.Print();
			printf("- Current Life:\n");		LifeCurrent	.Print();
			//printf("- Life Gauges:\n");		LifeGauges	.Print();
			printf("- Attack Points:\n");		Attack		.Print();
			printf("- Fitness Points:\n");		Fitness		.Print();

			printf("- Coins.............: %i.\n", (::gpk::s2_t)Coins);
			printf("- Buy Price.........: %i.\n", (::gpk::s2_t)PriceBuy);
			printf("- Maintenance Cost..: %i.\n", (::gpk::s2_t)CostMaintenance);
		}

		inline constexpr	SEntityPoints				operator+									(const SEntityPoints& other)			const	noexcept	{ return { LifeMax + other.LifeMax, LifeCurrent + other.LifeCurrent, Attack + other.Attack, Fitness + other.Fitness, Coins + other.Coins, PriceBuy + other.PriceBuy, CostMaintenance + other.CostMaintenance }; }
		inline constexpr	SEntityPoints				operator-									(const SEntityPoints& other)			const	noexcept	{ return { LifeMax - other.LifeMax, LifeCurrent - other.LifeCurrent, Attack - other.Attack, Fitness - other.Fitness, Coins - other.Coins, PriceBuy - other.PriceBuy, CostMaintenance - other.CostMaintenance }; }

		inline				SEntityPoints				operator*									(const SEntityPointsMultiplier& other)	const	noexcept	{
			::gpk::f3_t												coins										= Coins				*	other.Coins				;
			::gpk::f3_t												priceBuy									= PriceBuy			*	other.PriceBuy			;
			::gpk::f3_t												costMaintenance								= CostMaintenance	*	other.CostMaintenance	;

			coins											= (	coins			< 0 &&	coins			> -1.0) ? -1.000000001 : (	coins			> 0 &&	coins			< 1.0) ?	coins			= 1.000000001 : coins			;
			priceBuy										= (	priceBuy		< 0 &&	priceBuy		> -1.0) ? -1.000000001 : (	priceBuy		> 0 &&	priceBuy		< 1.0) ?	priceBuy		= 1.000000001 : priceBuy		;
			costMaintenance									= (	costMaintenance	< 0 &&	costMaintenance	> -1.0) ? -1.000000001 : (	costMaintenance	> 0 &&	costMaintenance	< 1.0) ?	costMaintenance	= 1.000000001 : costMaintenance	;

			return	{ LifeMax					*	other.LifeMax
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
	struct SEntityFlags {
							SEntityEffect				Effect			;
							SEntityStatus				Status			;
							SEntityGrade				Tech			;

		inline constexpr	::gpk::b8_t						operator==		(const SEntityFlags& other)											const	noexcept	{ return Effect == other.Effect && Status == other.Status && Tech == other.Tech;	}
		inline constexpr	SEntityFlags				operator|		(const SEntityFlags& other)											const	noexcept	{ return { Effect | other.Effect, Status | other.Status, Tech | other.Tech };		}

							void						Print			()																	const				{
			Effect	.Print();
			Status	.Print();
			Tech	.Print();
		}
	};

	struct SEntityCombo {
							SEntityPoints				Points	;
							SEntityFlags				Flags	;

		inline				SEntityCombo				operator*		(const SEntityPointsMultiplier& other)								const	noexcept	{ return { Points * other, Flags };													}
		inline constexpr	SEntityCombo				operator+		(const SEntityCombo& other)											const	noexcept	{ return { Points + other.Points,  Flags | other.Flags };							}

							void						Print			()																	const				{
			printf("- Status Points:\n"	); Points	.Print();
			printf("- Status Flags:\n"	); Flags	.Print();
		}
	};

#pragma pack(pop)
} // klib

#endif // KLIB_ENTITYPOINTS_H__9238409723640921876409234__

