#include "gpk_noise.h"

#ifndef KLIB_RANDOM_GENERATOR_H_23627
#define KLIB_RANDOM_GENERATOR_H_23627

namespace klib 
{
#pragma pack(push, 1)
	struct SRandomGenerator {
				::gpk::u3_t					Seed				= 16381;
//#if defined(GPK_MTSUPPORT)
//				refcount_t					Position			= 0;
//#else
				::gpk::u2_t					Position			= 0;
//#endif
				::gpk::f3_t						Value				= 0.0;

				void						Reset				()																										noexcept	{ Reset(Seed); }
				void						Reset				(::gpk::u3_t seed)																							noexcept	{
			Seed								= seed;
			Position							= 0;
			Value								= 0.0;
		}

		inline	::gpk::f3_t						Next				()																										noexcept	{
//#if defined(GPK_MTSUPPORT)
//			return Value						= ::gpk::noiseNormal1D(gpk_sync_increment(Position), Seed);
//#else
			return Value						= ::gpk::noiseNormal1D(++Position, Seed);
//#endif
		}
	};

	static inline	::gpk::f3_t					randNoise			(::gpk::u3_t seed)																					noexcept	{
			static	::klib::SRandomGenerator		generator;
			if( generator.Seed != seed )
				generator.Reset(seed);
			return generator.Next();
	}


#pragma pack(pop)
} // namespace

#endif // KLIB_RANDOM_GENERATOR_H_23627
