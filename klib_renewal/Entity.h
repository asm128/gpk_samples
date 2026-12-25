#include "EntityPoints.h"

#include "klib_draw_misc.h"
#include <cstring>

#ifndef KLIB_ENTITY_H__38924092634721346098170219783096__
#define KLIB_ENTITY_H__38924092634721346098170219783096__

namespace klib
{
#pragma pack(push, 1)
	struct SEntity {
							::gpk::s1_t							Definition			=  0;
							::gpk::s1_t							Modifier			=  0;
							::gpk::s1_t							Level				=  1;
							::gpk::s0_t							Owner				= -1;
							//ENTITY_TYPE						Type				= ENTITY_TYPE_INVALID;

		inline constexpr									SEntity				(const SEntity& other)									= default;
		inline constexpr									SEntity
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

		inline				operator						SEntity				()														{ return *this; }

		inline				SEntity&						operator=			(const SEntity& other)						noexcept	= default;
		inline constexpr	::gpk::b8_t							operator==			(const SEntity& other)				const	noexcept	{ return Definition == other.Definition && Modifier == other.Modifier && Level == other.Level && Owner == other.Owner;  }

							void							Print				() const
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
	struct SEntitySlot {
							::gpk::u2_t									Count				= 0;
							_EntityType									Entity				= {};
	};

	template<typename _EntityType>
	struct SEntityContainer {
							::gpk::array_pod<SEntitySlot<_EntityType>>	Slots;

		inline constexpr												SEntityContainer	()														= default;
		inline constexpr												SEntityContainer	(const SEntityContainer& other)							= default;

		template<::gpk::uP_t _tSize>
		inline															SEntityContainer
			(	::gpk::u2_t			slotCount
			,	const _EntityType	(&entitySlots)[_tSize]
			) {
			slotCount														= (_tSize < slotCount) ? _tSize : slotCount;
			Slots.resize(slotCount);
			for(::gpk::u2_t iSlot = 0; iSlot < slotCount; ++iSlot)
				Slots[iSlot]													= entitySlots[iSlot];
		}

							const ::gpk::u2_t					size				()									const	noexcept	{ return Slots.size(); }

		inline				const SEntitySlot<_EntityType>&	operator[]			(::gpk::u2_t index)					const				{ return Slots[index]; }
		inline				SEntitySlot<_EntityType>&		operator[]			(::gpk::u2_t index)										{ return Slots[index]; }

		inline	operator ::gpk::view_array<const SEntitySlot<_EntityType>	>	()									const	noexcept	{ return Slots; }
		inline	operator ::gpk::view_array<SEntitySlot<_EntityType>			>&	()											noexcept	{ return Slots; }

		// Returns false if the container is full
		inline				::gpk::b8_t							AddElement			(const _EntityType& element)							{
			// look in the inventory for the name so we just increment the counter instead of adding the item
			for(::gpk::u2_t iSlot = 0, count = Slots.size(); iSlot < count; ++iSlot) {
				if(element == Slots[iSlot].Entity) {
					++Slots[iSlot].Count;
					return true;
				}
			}
			return Slots.push_back({1, element}) >= 0;
		}

		// Returns the amount of remaining items of the type pointed by the provided index
		inline				::gpk::u2_t						DecreaseEntity		(::gpk::u2_t index)										{
			if(index < 0 || index >= Slots.size()) {
				error_printf("Invalid index! Index: %i.", (::gpk::s2_t)index);
				return (::gpk::u2_t)-1;
			}
			if( --Slots[index].Count )
				return Slots[index].Count;

			Slots.remove_unordered(index);
			return 0;
		}
		// Returns the index of the provided type if found or -1 if not found.
		inline				::gpk::s2_t							FindElement			(const _EntityType& element)		const	noexcept	{
			for(::gpk::u2_t i=0, count= Slots.size(); i < count; ++i)
				if(Slots[i].Entity == element)
					return i;
			return -1;
		}
	};


	template<typename _TEntity>
	struct SEntityRecord {
		typedef				_TEntity						TEntity				;

							SEntityPoints					Points				;
							SEntityFlags					Flags				;
							::gpk::view_const_string		Name				;
	};

	template <typename _tEntity>
	struct SEntityTable {
		::gpk::view_array<const SEntityRecord<_tEntity>>	Definitions	;
		::gpk::view_array<const SEntityRecord<_tEntity>>	Modifiers	;
	};

	template<typename _EntityType>
	SEntityPoints						getEntityPoints					(const SEntityTable<_EntityType> & table, const SEntity & entity) { return (table.Definitions[entity.Definition].Points + table.Modifiers[entity.Modifier].Points) * (_EntityType::getMultipliers() * entity.Level); }
	template<typename _EntityType>
	SEntityFlags						getEntityFlags					(const SEntityTable<_EntityType> & table, const SEntity & entity) { return (table.Definitions[entity.Definition].Flags | table.Modifiers[entity.Modifier].Flags); }
	// Combines two record tables to get the names and combine them as one for display purposes.
	template<typename _EntityType>
	::gpk::apod<::gpk::sc_t>			getEntityName					(const SEntityTable<_EntityType> & table, const SEntity & entity) {
		::gpk::sc_t									formattedName	[128]			= {};
		sprintf_s(formattedName, table.Modifiers[entity.Modifier].Name.begin(), table.Definitions[entity.Definition].Name.begin());
		return ::gpk::view_const_string{formattedName};
	}
};

#endif // KLIB_ENTITY_H__38924092634721346098170219783096__
