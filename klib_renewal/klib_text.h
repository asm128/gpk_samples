/// Copyright 2016-2017 - asm128
#include "klib_ascii_target.h"
#include "klib_draw_misc.h"
#include "gpk_label.h"
#include "gpk_array.h"

#ifndef KLIB_TEXT_H_23627
#define KLIB_TEXT_H_23627

namespace klib
{
	static inline				::gpk::s2_t	lineToRect				( ::gpk::sc_t* rectangleTopLeft, ::gpk::u2_t width, ::gpk::u2_t height, ::gpk::s2_t offsetLine, ::gpk::s2_t offsetColumn, ::klib::ALIGN_SCREEN align, const ::gpk::sc_t* text, ::gpk::s2_t charCount = -1 )	{
		::gpk::s2_t									textLen					= (::gpk::s2_t)strlen(text);
		if( textLen > charCount && charCount >= 0 )
			textLen								= charCount;

		return valueToRect(rectangleTopLeft, width, height, offsetLine, offsetColumn, align, text, textLen);
	}

	template<typename... _tArgs>
								::gpk::s2_t	printfToRect			( ::gpk::sc_t* rectangleTopLeft, ::gpk::u2_t width, ::gpk::u2_t height, ::gpk::s2_t offsetLine, ::gpk::s2_t offsetColumn, ::klib::ALIGN_SCREEN align, const ::gpk::sc_t* format, _tArgs&&... args )		{
		::gpk::sc_t									precookStr[1024]		= {};
		::gpk::s2_t									precookLen				= sprintf_s(precookStr, format, args...);
		return valueToRect(rectangleTopLeft, width, height, offsetLine, offsetColumn, align, precookStr, precookLen);
	}

	static						::gpk::s2_t	lineToRectColored		( ::gpk::sc_t* display, ::gpk::u2_t width, ::gpk::u2_t height, ::gpk::u1_t* textAttributes, ::gpk::u1_t messageColor, ::gpk::s2_t offsetLine, ::gpk::s2_t offsetColumn, ::klib::ALIGN_SCREEN align, const ::gpk::sc_t* text, ::gpk::u2_t charCount = 0xFFFFFFFF ) {
		::gpk::s2_t									actualX					= lineToRect(display, width, height, offsetLine, offsetColumn, align, text, charCount);
		::gpk::u2_t								stringLen				= (::gpk::u2_t)strlen(text);
		::gpk::u2_t								cellCount				= ((stringLen < charCount) ? stringLen : charCount);
		::gpk::u2_t								maxCount				= (::gpk::u2_t)width-actualX;
		cellCount							= (cellCount < maxCount) ? cellCount : maxCount;
		for(::gpk::u2_t i=0; i<cellCount; ++i)
			textAttributes[offsetLine*width+actualX+i] = messageColor;
		return actualX;
	}

	template<typename... _Args>
								::gpk::s2_t	printfToRectColored		(::gpk::sc_t* display, ::gpk::u2_t width, ::gpk::u2_t height, ::gpk::u1_t* textAttributes, ::gpk::u1_t messageColor, ::gpk::s2_t offsetLine, ::gpk::s2_t offsetColumn, ::klib::ALIGN_SCREEN align, const ::gpk::sc_t* format, _Args&&... args) {
		::gpk::sc_t									precookStr[1024]		= {};
		const ::gpk::s2_t							precookLen				= sprintf_s(precookStr, format, args...);
		precookLen;
		::gpk::s2_t									actualX					= lineToRectColored(display, width, height, textAttributes, messageColor, offsetLine, offsetColumn, align, precookStr);
		return actualX;
	}

	static inline				::gpk::s2_t	lineToRectColored		(::klib::SASCIITarget & target, ::gpk::u1_t messageColor, ::gpk::s2_t offsetLine, ::gpk::s2_t offsetColumn, ::klib::ALIGN_SCREEN align, const ::gpk::sc_t* text, ::gpk::u2_t charCount = 0xFFFFFFFF)		{
		return lineToRectColored	((::gpk::sc_t*)target.Characters.begin(), target.Width(), target.Height(), target.Colors.begin(), messageColor, offsetLine, offsetColumn, align, text, charCount);
	}
	static inline				::gpk::s2_t	lineToRectColored		(::gpk::gchar chars, ::gpk::gu16 colors, ::gpk::u1_t messageColor, ::gpk::s2_t offsetLine, ::gpk::s2_t offsetColumn, ::klib::ALIGN_SCREEN align, const ::gpk::sc_t* text, ::gpk::u2_t charCount = 0xFFFFFFFF)		{
		return lineToRectColored	((::gpk::sc_t*)chars.begin(), chars.metrics().x, chars.metrics().y, colors.begin(), messageColor, offsetLine, offsetColumn, align, text, charCount);
	}
	template<typename... _Args>	::gpk::s2_t	printfToRectColored		(::klib::SASCIITarget & target, ::gpk::u1_t messageColor, ::gpk::s2_t offsetLine, ::gpk::s2_t offsetColumn, ::klib::ALIGN_SCREEN align, const ::gpk::sc_t* format, _Args&&... args)						{
		return printfToRectColored	((::gpk::sc_t*)target.Characters.begin(), target.Width(), target.Height(), target.Colors.begin(), messageColor, offsetLine, offsetColumn, align, format, args...);
	}

	template<typename... _Args>	::gpk::s2_t	printfToRectColored		(::gpk::gchar chars, ::gpk::gu16 colors, ::gpk::u1_t messageColor, ::gpk::s2_t offsetLine, ::gpk::s2_t offsetColumn, ::klib::ALIGN_SCREEN align, const ::gpk::sc_t* format, _Args&&... args)						{
		return printfToRectColored	(chars.begin(), chars.metrics().x, chars.metrics().y, colors.begin(), messageColor, offsetLine, offsetColumn, align, format, args...);
	}


	struct SMessageSlow {
		::gpk::sc_t								Message[256]			= {'_',};
		::gpk::f2_t								NextTick				= 0.0f;
		::gpk::u2_t							TickCount				= 0;
	};
	static inline	void				resetCursorString		(::gpk::view<::gpk::sc_t> message)			{ message[message[1] = 0] = '_'; }
	static inline	void				resetCursorString		(::klib::SMessageSlow & message)	{ return resetCursorString(message.Message); }

	::gpk::b8_t								getMessageSlow			(::klib::SMessageSlow & message, const ::gpk::sc_t* textToPrint, ::gpk::u2_t sizeToPrint, ::gpk::f3_t lastFrameSeconds, ::gpk::f3_t limit = 0.025f);
	static inline	::gpk::b8_t				getMessageSlow			(::klib::SMessageSlow & message, const ::gpk::vcc & textToPrint, ::gpk::f3_t lastFrameSeconds, ::gpk::f3_t limit = 0.025f)	{ return getMessageSlow(message, textToPrint.begin(), textToPrint.size(), lastFrameSeconds, limit); }
} // namespace

#endif // KLIB_TEXT_H_23627
