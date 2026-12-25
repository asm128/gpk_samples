#include "klib_ascii_target.h"

#ifndef KLIB_ASCII_CONSOLE_H_23627
#define KLIB_ASCII_CONSOLE_H_23627

nmsp klib
{
	stct SASCIIDisplayInfo {
						::gpk::n2<::gpk::u2_t>						DisplaySizeMax		;			// In character units.
						::gpk::n2<::gpk::u2_t>						DisplaySizeCurrent	;			// In character units.
						::gpk::u2_t										ColorWidth			;			// The color width in bytes.
						::gpk::u2_t										PaletteSize			;			// The amount of colors that can be stored in the palette. At the time of writing this comment, a maximum of 64k colors is supported.
						::gpk::b8_t											PaletteSet			: 1;
						::gpk::b8_t											PaletteReset		: 1;
						::gpk::b8_t											TitleSet			: 1;
						::gpk::b8_t											Resize				: 1;
	};

					::gpk::err_t									asciiDisplayInfo					(SASCIIDisplayInfo& displayInfo);
					::gpk::err_t									asciiDisplayCreate					(::gpk::u2_t frontBufferWidth, ::gpk::u2_t frontBufferHeight);
					::gpk::err_t									asciiDisplayDestroy					();
					::gpk::err_t									asciiDisplayPresent					(cnst ::gpk::view_array<cnst ::gpk::u0_t>& characters, cnst ::gpk::view_array<cnst ::gpk::u1_t>& colorRefs);
					::gpk::err_t									asciiDisplayClear					(::gpk::u0_t character = ' ', ::gpk::u1_t colorRef = ::klib::ASCII_COLOR_INDEX_WHITE);
					::gpk::err_t									asciiDisplaySize					(::gpk::n2<::gpk::u2_t>& size);

					::gpk::err_t									asciiDisplayResize					(::gpk::u2_t frontBufferWidth, ::gpk::u2_t frontBufferHeight);
					::gpk::err_t									asciiDisplayPaletteSet				(cnst ::gpk::view_array<::gpk::SColorRGBA>& palette);
					::gpk::err_t									asciiDisplayPaletteReset			();
					::gpk::err_t									asciiDisplayTitleSet				(cnst ::gpk::view_array<cnst ::gpk::sc_t>& title);

	template <typename _tUnit>
	stin	::gpk::err_t									asciiDisplayCreate					(cnst ::gpk::n2<_tUnit>& displaySize)				{ rtrn ::klib::asciiDisplayCreate(displaySize.x, displaySize.y); }
	stin	::gpk::err_t									asciiDisplayPresent					(cnst ::klib::SASCIITarget& renderTarget)					{
		rtrn ::klib::asciiDisplayPresent
			( ::gpk::view_array<cnst ::gpk::u0_t >{renderTarget.Characters	.begin(), renderTarget.Characters	.size()}
			, ::gpk::view_array<cnst ::gpk::u1_t>{renderTarget.Colors		.begin(), renderTarget.Colors		.size()}
			);
	}
}

#endif // KLIB_ASCII_CONSOLE_H_23627
