#include "klib_ascii_target.h"

#ifndef KLIB_ASCII_CONSOLE_H_23627
#define KLIB_ASCII_CONSOLE_H_23627

namespace klib
{
	struct SASCIIDisplayInfo {
						::gpk::n2<::gpk::u2_t>						DisplaySizeMax		;			// In character units.
						::gpk::n2<::gpk::u2_t>						DisplaySizeCurrent	;			// In character units.
						::gpk::u2_t										ColorWidth			;			// The color width in bytes.
						::gpk::u2_t										PaletteSize			;			// The amount of colors that can be stored in the palette. At the time of writing this comment, a maximum of 64k colors is supported.
						::gpk::b8_t											PaletteSet			: 1;
						::gpk::b8_t											PaletteReset		: 1;
						::gpk::b8_t											TitleSet			: 1;
						::gpk::b8_t											Resize				: 1;
	};

					::gpk::error_t									asciiDisplayInfo					(SASCIIDisplayInfo& displayInfo);
					::gpk::error_t									asciiDisplayCreate					(::gpk::u2_t frontBufferWidth, ::gpk::u2_t frontBufferHeight);
					::gpk::error_t									asciiDisplayDestroy					();
					::gpk::error_t									asciiDisplayPresent					(const ::gpk::view_array<const ::gpk::u0_t>& characters, const ::gpk::view_array<const ::gpk::u1_t>& colorRefs);
					::gpk::error_t									asciiDisplayClear					(::gpk::u0_t character = ' ', ::gpk::u1_t colorRef = ::klib::ASCII_COLOR_INDEX_WHITE);
					::gpk::error_t									asciiDisplaySize					(::gpk::n2<::gpk::u2_t>& size);

					::gpk::error_t									asciiDisplayResize					(::gpk::u2_t frontBufferWidth, ::gpk::u2_t frontBufferHeight);
					::gpk::error_t									asciiDisplayPaletteSet				(const ::gpk::view_array<::gpk::SColorRGBA>& palette);
					::gpk::error_t									asciiDisplayPaletteReset			();
					::gpk::error_t									asciiDisplayTitleSet				(const ::gpk::view_array<const ::gpk::sc_t>& title);

	template <typename _tUnit>
	static inline	::gpk::error_t									asciiDisplayCreate					(const ::gpk::n2<_tUnit>& displaySize)				{ return ::klib::asciiDisplayCreate(displaySize.x, displaySize.y); }
	static inline	::gpk::error_t									asciiDisplayPresent					(const ::klib::SASCIITarget& renderTarget)					{
		return ::klib::asciiDisplayPresent
			( ::gpk::view_array<const ::gpk::u0_t >{renderTarget.Characters	.begin(), renderTarget.Characters	.size()}
			, ::gpk::view_array<const ::gpk::u1_t>{renderTarget.Colors		.begin(), renderTarget.Colors		.size()}
			);
	}
}

#endif // KLIB_ASCII_CONSOLE_H_23627
