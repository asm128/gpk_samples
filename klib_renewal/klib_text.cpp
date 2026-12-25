#include "klib_text.h"

::gpk::b8_t								klib::getMessageSlow	(::klib::SMessageSlow & message, const ::gpk::sc_t* textToPrint, ::gpk::u2_t sizeToPrint, ::gpk::f3_t lastFrameSeconds, ::gpk::f3_t limit)	{
	::gpk::view_array<::gpk::sc_t>				_mes					= message.Message;
	::gpk::s2_t									outputLen				= (::gpk::s2_t)strlen(message.Message);
	if(0 == outputLen) {
		_mes[outputLen++]		= '_';
		_mes[outputLen]		= '\0';
	}
	::gpk::f2_t									& nextTick				= message.NextTick;
	::gpk::u2_t								& tickCount				= message.TickCount;
	::gpk::vcc					text					= {textToPrint, sizeToPrint};
	if(memcmp(message.Message, textToPrint, ::gpk::max(0, ::gpk::min((::gpk::s2_t)sizeToPrint, outputLen - 1)))) {
		resetCursorString(message.Message);
		outputLen							= (::gpk::u2_t)strlen(message.Message);
	}
	nextTick							+= (::gpk::f2_t)lastFrameSeconds;
	if(nextTick > limit) {
		++tickCount;
		if(outputLen <= (::gpk::s2_t)sizeToPrint) {
			_mes[outputLen - 1]		= text[outputLen - 1];
			_mes[outputLen]			= '_';
			_mes[outputLen + 1]		= '\0';
			nextTick							= 0.0f;
		}
		else if(0 == (tickCount % 20))
			_mes[outputLen - 1]		= (_mes[outputLen - 1] == ' ') ? '_' : ' ';
	}

	return ( outputLen - 1 == (::gpk::s2_t)sizeToPrint );
}
