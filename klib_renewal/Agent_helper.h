#include "Game.h"
#include "klib_draw_misc.h"

#include "gpk_grid.h"

#ifndef __AGENT_HELPER_H__91238648097234698723649872364923874__
#define __AGENT_HELPER_H__91238648097234698723649872364923874__

namespace klib
{
	template <typename _BitfieldType>
	::gpk::s2_t									displayFlag						(::gpk::gchar display, ::gpk::gu16 textAttributes, ::gpk::n2<::gpk::s2_t> offset, _BitfieldType characterBits, ::gpk::u2_t statusCount, ::gpk::u1_t colorTitle, ::gpk::u1_t colorField, const ::gpk::vcc& textFormat)	{
		::gpk::u1_t									color							= ::klib::ASCII_COLOR_INDEX_GREEN;
		::gpk::s2_t										iLine							= 0;
		for(::gpk::u2_t iStatus=0; iStatus<statusCount; ++iStatus) {
			_BitfieldType								statusBit						= (_BitfieldType)(1 << iStatus);
			if(0 == (statusBit & characterBits))
				continue;

			::gpk::vcc						valueLabel						= ::gpk::get_value_label(statusBit);
			::gpk::s2_t										actualX							= printfToGridColored(display, textAttributes, (color = colorTitle), offset.y+iLine, offset.x, ::klib::SCREEN_LEFT, textFormat.begin(), valueLabel.begin());
			valueToGrid(textAttributes, offset.y+iLine, (::gpk::s2_t)(actualX+textFormat.size()-8), ::klib::SCREEN_LEFT, &(color = colorField), 1, (::gpk::s2_t)(textFormat.size()+valueLabel.size()-8));
			++iLine;
		}

		return iLine;
	}


	stacxpr	const ::gpk::u2_t		MAX_AGENT_ROWS					= 2;
	stacxpr	const ::gpk::u2_t		MAX_AGENT_COLUMNS				= 3;
	void									displayStatusEffectsAndTechs	(::gpk::gchar display, ::gpk::gu16 textAttributes, ::gpk::s2_t offsetY, ::gpk::s2_t offsetX, CCharacter& character);
	void									displayDetailedAgentSlot		(const ::klib::SEntityTables & tables, ::gpk::gchar display, ::gpk::gu16 textAttributes, ::gpk::s2_t offsetY, ::gpk::s2_t offsetX, const CCharacter& character, ::gpk::u1_t color = ::klib::ASCII_COLOR_INDEX_GREEN);
	void									displayAgentSlot				(const ::klib::SEntityTables & tables, ::gpk::gchar display, ::gpk::gu16 textAttributes, ::gpk::s2_t offsetY, ::gpk::s2_t offsetX, ::gpk::s2_t agentIndex, CCharacter& character, ::gpk::b8_t bShort=false, ::gpk::u1_t color = ::klib::ASCII_COLOR_INDEX_GREEN);
	void									drawSquadSlots					(::klib::SGame& instanceGame);
}

#endif // __AGENT_HELPER_H__91238648097234698723649872364923874__
