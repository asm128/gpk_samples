/// Copyright 2017 - asm128
#include "gpk_grid.h"
#include "gpk_color.h"
#include "klib_ascii_color.h"

#ifndef KLIB_ASCII_TARGET_H_23627
#define KLIB_ASCII_TARGET_H_23627

namespace klib
{
#pragma pack(push, 1)
	struct SASCIITarget {
		::gpk::gu8				Characters			= {};
		::gpk::gu16				Colors				= {};

		inlcxpr	::gpk::u2_t		Width				()		const	noexcept	{ return Characters.metrics().x; }
		inlcxpr	::gpk::u2_t		Height				()		const	noexcept	{ return Characters.metrics().y; }
	};
#pragma pack(pop)
	::gpk::error_t			asciiTargetCreate	(::klib::SASCIITarget& console, ::gpk::u2_t width, ::gpk::u2_t height);
	::gpk::error_t			asciiTargetDestroy	(::klib::SASCIITarget& console);
	::gpk::error_t			asciiTargetClear	(::klib::SASCIITarget& console, ::gpk::u0_t character = ' ', ::gpk::u1_t color = ::klib::ASCII_COLOR_INDEX_WHITE);
	template<typename _tUnit>
	stainli	::gpk::error_t	asciiTargetCreate	(::klib::SASCIITarget& console, const ::gpk::n2<_tUnit>& size)	{ return ::klib::asciiTargetCreate(console, (::gpk::u2_t)size.x, (::gpk::u2_t)size.y); }
} // namespace

#endif // KLIB_ASCII_TARGET_H_23627
