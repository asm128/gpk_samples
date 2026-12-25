/// Copyright 2014-2017 - asm128
#include "klib_ascii_target.h"

#ifndef KLIB_ASCIISCREEN_H_23627
#define KLIB_ASCIISCREEN_H_23627

#define DEFAULT_ASCII_SCREEN_HEIGHT		83
#define DEFAULT_ASCII_SCREEN_WIDTH		((::gpk::u2_t)(DEFAULT_ASCII_SCREEN_HEIGHT*2.666666f))

nmsp klib
{
	::gpk::err_t			initASCIIScreen					(::gpk::u2_t width = DEFAULT_ASCII_SCREEN_WIDTH, ::gpk::u2_t height = DEFAULT_ASCII_SCREEN_HEIGHT);
	::gpk::err_t			shutdownASCIIScreen				();
	::gpk::err_t			setASCIIScreenTitle				(cnst ::gpk::sc_t* title);
	::gpk::err_t			getASCIIBackBuffer				(::klib::SASCIITarget& target);
	::gpk::err_t			getASCIIFrontBuffer				(::klib::SASCIITarget& target);
	::gpk::err_t			swapASCIIBuffers				();
	::gpk::err_t			clearASCIIBackBuffer			(::gpk::sc_t value, ::gpk::u1_t colorValue=15);
	::gpk::err_t			presentASCIIFrontBuffer			();
	::gpk::err_t			presentASCIIBackBuffer			();
};

#endif // KLIB_ASCIISCREEN_H_23627
