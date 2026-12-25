#include "gpk_grid.h"

#include "klib_text.h"

#ifndef KLIB_GRID_H_23627
#define KLIB_GRID_H_23627
namespace klib
{
	template<typename _tCell>
	inline	void		clearGrid			(::gpk::grid<_tCell> grid, const _tCell& clearValue = ' ')		{ ::gpk::drawRectangle(grid, clearValue, ::gpk::rect2<::gpk::u2_t>{{}, grid.metrics()}); }

	template<typename _tCell>
	inline	::gpk::s2_t		valueToGrid			( ::gpk::grid<_tCell> grid, ::gpk::s2_t offsetLine, ::gpk::s2_t offsetColumn, ::klib::ALIGN_SCREEN align, const _tCell* values, ::gpk::s2_t valueCount, ::gpk::s2_t repeat = 0 )	{
		return ::klib::valueToRect(grid.begin(), grid.metrics().x, grid.metrics().y, offsetLine, offsetColumn, align, values, valueCount, repeat);
	}

	stainli ::gpk::s2_t		lineToGrid			( ::gpk::grid<::gpk::sc_t> grid, ::gpk::s2_t offsetLine, ::gpk::s2_t offsetColumn, ::klib::ALIGN_SCREEN align, const ::gpk::sc_t* text, ::gpk::u2_t charCount = 0xFFFFFFFF )				{
		return ::klib::lineToRect(grid.begin(), grid.metrics().x, grid.metrics().y, offsetLine, offsetColumn, align, text, charCount);
	}

	stainli ::gpk::s2_t		lineToGridColored	( ::gpk::grid<::gpk::sc_t> display, ::gpk::grid<::gpk::u1_t> textAttributes, ::gpk::u1_t messageColor, ::gpk::s2_t offsetLine, ::gpk::s2_t offsetColumn, ::klib::ALIGN_SCREEN align, const ::gpk::sc_t* text, ::gpk::u2_t charCount = 0xFFFFFFFF ) {
		::gpk::s2_t					actualX				= ::klib::lineToRect(display.begin(), display.metrics().x, display.metrics().y, offsetLine, offsetColumn, align, text, charCount);
		::klib::valueToGrid(textAttributes, offsetLine, actualX, ::klib::SCREEN_LEFT, &messageColor, 1, (::gpk::s2_t)::gpk::min((::gpk::u2_t)::strlen(text), charCount));
		return actualX;
	}

	template<typename _tCell, typename... _Args>
	::gpk::s2_t				printfToGrid		( ::gpk::grid<_tCell> display, ::gpk::s2_t offsetLine, ::gpk::s2_t offsetColumn, ::klib::ALIGN_SCREEN align, const ::gpk::sc_t* format, _Args&&... args )						{
		::gpk::s2_t					actualX				= ::klib::printfToRect(display.begin(), display.metrics().x, display.metrics().y, offsetLine, offsetColumn, align, format, args...);
		return actualX;
	}

	template<typename _tCell, typename... _Args>
	::gpk::s2_t				printfToGridColored	( ::gpk::grid<_tCell> display, ::gpk::grid<::gpk::u1_t> textAttributes, ::gpk::u1_t messageColor, ::gpk::s2_t offsetLine, ::gpk::s2_t offsetColumn, ::klib::ALIGN_SCREEN align, const ::gpk::sc_t* format, _Args&&... args ) {
		::gpk::sc_t					precookStr[1024]	= {};
		//int32_t					precookLen			=
			::sprintf_s(precookStr, format, args...);
		::gpk::s2_t					actualX				= ::klib::lineToGridColored(display, textAttributes, messageColor, offsetLine, offsetColumn, align, precookStr);
		return actualX;
	}

} // namespace

#endif
