#include "Game.h"

#include "gpk_noise.h"

#include <algorithm>

#ifndef __DRAW_H_2394623987462983746823749623__
#define __DRAW_H_2394623987462983746823749623__

namespace klib
{

	void				drawFireBackground			( ::klib::SWeightedDisplay & display, ::gpk::f3_t lastTimeSeconds, ::gpk::u2_t disturbance = 2, ::gpk::u2_t disappearChanceDivisor=10, ::gpk::b8_t bReverse=false, ::gpk::b8_t bDontSlowdown=true );

	template<typename _tCell, ::gpk::uP_t _LineCount>
	SGameState			drawCredits					(_tCell * display, ::gpk::u2_t width, ::gpk::u2_t depth, ::gpk::f3_t lastFrameTime, const ::gpk::view_const_string (&namesCredits)[_LineCount], const SGameState & returnValue) {
		static ::gpk::f3_t			offset						= (::gpk::f3_t)depth;
		::gpk::s2_t					curLine						= (::gpk::s2_t)offset;
		static ::gpk::s2_t			maxDifference				= curLine;
		::gpk::s2_t					curDifference				= curLine;
		::gpk::f3_t					bbHeight					= (::gpk::f3_t)depth;

		for(::gpk::u2_t i=0, count = (::gpk::u2_t)::gpk::size(namesCredits); i < count && curLine < bbHeight; ++i)
			if((curLine+=2) >= 0)
				printfToRect((::gpk::sc_t*)display, width, depth, curLine, 0, ::klib::SCREEN_CENTER, "%s", namesCredits[i].begin());

		maxDifference			= ::gpk::max(curLine - curDifference, maxDifference);

		offset					-= lastFrameTime*6.0;

		if( offset <= -maxDifference )
			offset += depth+maxDifference;

		return returnValue;
	}

	template<typename _tCell, ::gpk::uP_t _LineCount>
	SGameState drawCredits(::gpk::grid<_tCell> display, ::gpk::f3_t lastFrameTime, const ::gpk::view_const_string (&namesCredits)[_LineCount], const SGameState & returnValue) {
		return ::klib::drawCredits(&display[0][0], display.metrics().x, display.metrics().y, lastFrameTime, namesCredits, returnValue);
	}

	void drawAndPresentGame( SGame& instanceGame, ::klib::SASCIITarget& target );

} // namespace

#define TACTICAL_DISPLAY_POSY 6

#endif // __DRAW_H_2394623987462983746823749623__
