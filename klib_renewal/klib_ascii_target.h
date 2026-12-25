/// Copyright 2017 - asm128
#include "gpk_grid.h"
#include "gpk_color.h"
#include "klib_ascii_color.h"

#ifndef KLIB_ASCII_TARGET_H_23627
#define KLIB_ASCII_TARGET_H_23627

nmsp klib
{
#pragma pack(push, 1)
	stct SASCIITarget {
		::gpk::gu8				Characters			= {};
		::gpk::gu16				Colors				= {};

		inxp	::gpk::u2_t		Width				()		csnx	{ rtrn Characters.metrics().x; }
		inxp	::gpk::u2_t		Height				()		csnx	{ rtrn Characters.metrics().y; }
	};
#pragma pack(pop)
	::gpk::err_t			asciiTargetCreate	(::klib::SASCIITarget& console, ::gpk::u2_t width, ::gpk::u2_t height);
	::gpk::err_t			asciiTargetDestroy	(::klib::SASCIITarget& console);
	::gpk::err_t			asciiTargetClear	(::klib::SASCIITarget& console, ::gpk::u0_t character = ' ', ::gpk::u1_t color = ::klib::ASCII_COLOR_INDEX_WHITE);
	template<typename _tUnit>
	stin	::gpk::err_t	asciiTargetCreate	(::klib::SASCIITarget& console, cnst ::gpk::n2<_tUnit>& size)	{ rtrn ::klib::asciiTargetCreate(console, (::gpk::u2_t)size.x, (::gpk::u2_t)size.y); }
} // namespace

#endif // KLIB_ASCII_TARGET_H_23627
