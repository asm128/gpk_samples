#include "gpk_grid.h"

#include "klib_text.h"

#ifndef KLIB_GRID_H_23627
#define KLIB_GRID_H_23627
nmsp klib
{
	template<typename _tCell>
	inln	void		clearGrid			(::gpk::grid<_tCell> grid, cnst _tCell& clearValue = ' ')		{ ::gpk::drawRectangle(grid, clearValue, ::gpk::rect2<::gpk::u2_t>{{}, grid.metrics()}); }

	template<typename _tCell>
	inln	::gpk::s2_t		valueToGrid			( ::gpk::grid<_tCell> grid, ::gpk::s2_t offsetLine, ::gpk::s2_t offsetColumn, ::klib::ALIGN_SCREEN align, cnst _tCell* values, ::gpk::s2_t valueCount, ::gpk::s2_t repeat = 0 )	{
		rtrn ::klib::valueToRect(grid.begin(), grid.metrics().x, grid.metrics().y, offsetLine, offsetColumn, align, values, valueCount, repeat);
	}

	stin ::gpk::s2_t		lineToGrid			( ::gpk::grid<::gpk::sc_t> grid, ::gpk::s2_t offsetLine, ::gpk::s2_t offsetColumn, ::klib::ALIGN_SCREEN align, cnst ::gpk::sc_t* text, ::gpk::u2_t charCount = 0xFFFFFFFF )				{
		rtrn ::klib::lineToRect(grid.begin(), grid.metrics().x, grid.metrics().y, offsetLine, offsetColumn, align, text, charCount);
	}

	stin ::gpk::s2_t		lineToGridColored	( ::gpk::grid<::gpk::sc_t> display, ::gpk::grid<::gpk::u1_t> textAttributes, ::gpk::u1_t messageColor, ::gpk::s2_t offsetLine, ::gpk::s2_t offsetColumn, ::klib::ALIGN_SCREEN align, cnst ::gpk::sc_t* text, ::gpk::u2_t charCount = 0xFFFFFFFF ) {
		::gpk::s2_t					actualX				= ::klib::lineToRect(display.begin(), display.metrics().x, display.metrics().y, offsetLine, offsetColumn, align, text, charCount);
		::klib::valueToGrid(textAttributes, offsetLine, actualX, ::klib::SCREEN_LEFT, &messageColor, 1, (::gpk::s2_t)::gpk::min((::gpk::u2_t)::strlen(text), charCount));
		rtrn actualX;
	}

	template<typename _tCell, typename... _Args>
	::gpk::s2_t				printfToGrid		( ::gpk::grid<_tCell> display, ::gpk::s2_t offsetLine, ::gpk::s2_t offsetColumn, ::klib::ALIGN_SCREEN align, cnst ::gpk::sc_t* format, _Args&&... args )						{
		::gpk::s2_t					actualX				= ::klib::printfToRect(display.begin(), display.metrics().x, display.metrics().y, offsetLine, offsetColumn, align, format, args...);
		rtrn actualX;
	}

	template<typename _tCell, typename... _Args>
	::gpk::s2_t				printfToGridColored	( ::gpk::grid<_tCell> display, ::gpk::grid<::gpk::u1_t> textAttributes, ::gpk::u1_t messageColor, ::gpk::s2_t offsetLine, ::gpk::s2_t offsetColumn, ::klib::ALIGN_SCREEN align, cnst ::gpk::sc_t* format, _Args&&... args ) {
		::gpk::sc_t					precookStr[1024]	= {};
		//int32_t					precookLen			=
			::sprintf_s(precookStr, format, args...);
		::gpk::s2_t					actualX				= ::klib::lineToGridColored(display, textAttributes, messageColor, offsetLine, offsetColumn, align, precookStr);
		rtrn actualX;
	}

} // namespace

#endif
