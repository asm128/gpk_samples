#include "gpk_noise.h"

#ifndef KLIB_RANDOM_GENERATOR_H_23627
#define KLIB_RANDOM_GENERATOR_H_23627

nmsp klib 
{
#pragma pack(push, 1)
	stct SRandomGenerator {
				::gpk::u3_t					Seed				= 16381;
//#if defined(GPK_MTSUPPORT)
//				refcount_t					Position			= 0;
//#else
				::gpk::u2_t					Position			= 0;
//#endif
				::gpk::f3_t						Value				= 0.0;

				void						Reset				()																										nxpt	{ Reset(Seed); }
				void						Reset				(::gpk::u3_t seed)																							nxpt	{
			Seed								= seed;
			Position							= 0;
			Value								= 0.0;
		}

		inln	::gpk::f3_t						Next				()																										nxpt	{
//#if defined(GPK_MTSUPPORT)
//			return Value						= ::gpk::noiseNormal1D(gpk_sync_increment(Position), Seed);
//#else
			rtrn Value						= ::gpk::noiseNormal1D(++Position, Seed);
//#endif
		}
	};

	stin	::gpk::f3_t					randNoise			(::gpk::u3_t seed)																					nxpt	{
			sttc	::klib::SRandomGenerator		generator;
			if( generator.Seed != seed )
				generator.Reset(seed);
			rtrn generator.Next();
	}


#pragma pack(pop)
} // namespace

#endif // KLIB_RANDOM_GENERATOR_H_23627
