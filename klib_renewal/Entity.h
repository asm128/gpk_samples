#include "EntityPoints.h"

#include "klib_draw_misc.h"
#include <cstring>

#ifndef KLIB_ENTITY_H__38924092634721346098170219783096__
#define KLIB_ENTITY_H__38924092634721346098170219783096__

nmsp klib
{
#pragma pack(push, 1)
	stct SEntity {
							::gpk::s1_t							Definition			=  0;
							::gpk::s1_t							Modifier			=  0;
							::gpk::s1_t							Level				=  1;
							::gpk::s0_t							Owner				= -1;
							//ENTITY_TYPE						Type				= ENTITY_TYPE_INVALID;

		inxp									SEntity				(cnst SEntity& other)									= dflt;
		inxp									SEntity
			(	::gpk::s1_t		index		=  0
			,	::gpk::s1_t		modifier	=  0
			,	::gpk::s1_t		level		=  1
			,	::gpk::s0_t		owner		= -1
			//,	ENTITY_TYPE type		= ENTITY_TYPE_INVALID
			)
			: Definition	(index		)
			, Modifier		(modifier	)
			, Level			(level		)
			, Owner			(owner		)
			//, Type			(type		)
		{}

		inln				oper						SEntity				()														{ rtrn *this; }

		inln				SEntity&						oper=			(cnst SEntity& other)						nxpt	= dflt;
		inxp	::gpk::b8_t							oper==			(cnst SEntity& other)				csnx	{ rtrn Definition == other.Definition && Modifier == other.Modifier && Level == other.Level && Owner == other.Owner;  }

							void							Print				() cnst
		{
			printf("Index ......: %i.\n",	Definition	);
			printf("Modifier ---: %i.\n",	Modifier	);
			printf("Level ......: %i.\n",	Level		);
			printf("Owner ------: %i.\n",	Owner		);
			//printf("Type ------: %i.\n",	::gpk::get_value_label(Type).begin());
		}
	};

#pragma pack(pop)
	template<typename _EntityType>
	stct SEntitySlot {
							::gpk::u2_t									Count				= 0;
							_EntityType									Entity				= {};
	};

	template<typename _EntityType>
	stct SEntityContainer {
							::gpk::array_pod<SEntitySlot<_EntityType>>	Slots;

		inxp												SEntityContainer	()														= dflt;
		inxp												SEntityContainer	(cnst SEntityContainer& other)							= dflt;

		template<::gpk::uP_t _tSize>
		inln															SEntityContainer
			(	::gpk::u2_t			slotCount
			,	cnst _EntityType	(&entitySlots)[_tSize]
			) {
			slotCount														= (_tSize < slotCount) ? _tSize : slotCount;
			Slots.resize(slotCount);
			for(::gpk::u2_t iSlot = 0; iSlot < slotCount; ++iSlot)
				Slots[iSlot]													= entitySlots[iSlot];
		}

							cnst ::gpk::u2_t					size				()									csnx	{ rtrn Slots.size(); }

		inln				cnst SEntitySlot<_EntityType>&	oper[]			(::gpk::u2_t index)					cnst				{ rtrn Slots[index]; }
		inln				SEntitySlot<_EntityType>&		oper[]			(::gpk::u2_t index)										{ rtrn Slots[index]; }

		inln	oper ::gpk::view_array<cnst SEntitySlot<_EntityType>	>	()									csnx	{ rtrn Slots; }
		inln	oper ::gpk::view_array<SEntitySlot<_EntityType>			>&	()											nxpt	{ rtrn Slots; }

		// Returns false if the container is full
		inln				::gpk::b8_t							AddElement			(cnst _EntityType& element)							{
			// look in the inventory for the name so we just increment the counter instead of adding the item
			for(::gpk::u2_t iSlot = 0, count = Slots.size(); iSlot < count; ++iSlot) {
				if(element == Slots[iSlot].Entity) {
					++Slots[iSlot].Count;
					rtrn true;
				}
			}
			rtrn Slots.push_back({1, element}) >= 0;
		}

		// Returns the amount of remaining items of the type pointed by the provided index
		inln				::gpk::u2_t						DecreaseEntity		(::gpk::u2_t index)										{
			if(index < 0 || index >= Slots.size()) {
				error_printf("Invalid index! Index: %i.", (::gpk::s2_t)index);
				rtrn (::gpk::u2_t)-1;
			}
			if( --Slots[index].Count )
				rtrn Slots[index].Count;

			Slots.remove_unordered(index);
			rtrn 0;
		}
		// Returns the index of the provided type if found or -1 if not found.
		inln				::gpk::s2_t							FindElement			(cnst _EntityType& element)		csnx	{
			for(::gpk::u2_t i=0, count= Slots.size(); i < count; ++i)
				if(Slots[i].Entity == element)
					rtrn i;
			rtrn -1;
		}
	};


	template<typename _TEntity>
	stct SEntityRecord {
		tydf				_TEntity						TEntity				;

							SEntityPoints					Points				;
							SEntityFlags					Flags				;
							::gpk::view_const_string		Name				;
	};

	template <typename _tEntity>
	stct SEntityTable {
		::gpk::view_array<cnst SEntityRecord<_tEntity>>	Definitions	;
		::gpk::view_array<cnst SEntityRecord<_tEntity>>	Modifiers	;
	};

	template<typename _EntityType>
	SEntityPoints						getEntityPoints					(cnst SEntityTable<_EntityType> & table, cnst SEntity & entity) { rtrn (table.Definitions[entity.Definition].Points + table.Modifiers[entity.Modifier].Points) * (_EntityType::getMultipliers() * entity.Level); }
	template<typename _EntityType>
	SEntityFlags						getEntityFlags					(cnst SEntityTable<_EntityType> & table, cnst SEntity & entity) { rtrn (table.Definitions[entity.Definition].Flags | table.Modifiers[entity.Modifier].Flags); }
	// Combines two record tables to get the names and combine them as one for display purposes.
	template<typename _EntityType>
	::gpk::apod<::gpk::sc_t>			getEntityName					(cnst SEntityTable<_EntityType> & table, cnst SEntity & entity) {
		::gpk::sc_t									formattedName	[128]			= {};
		sprintf_s(formattedName, table.Modifiers[entity.Modifier].Name.begin(), table.Definitions[entity.Definition].Name.begin());
		rtrn ::gpk::view_const_string{formattedName};
	}
};

#endif // KLIB_ENTITY_H__38924092634721346098170219783096__
