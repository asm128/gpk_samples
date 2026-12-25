#include "klib_ascii_target.h"
#include "gpk_memory.h"
#include "klib_ascii_color.h"
#include "gpk_rect2.h"

::gpk::error_t				klib::asciiTargetCreate							(::klib::SASCIITarget& console, ::gpk::u2_t width, ::gpk::u2_t height)		{
	console.Characters							= {(::gpk::u0_t *)::gpk::gpk_malloc(sizeof(::gpk::u0_t ) * width * height), width, height};
	console.Colors								= {(::gpk::u1_t*)::gpk::gpk_malloc(sizeof(::gpk::u1_t) * width * height), width, height};
	return 0;
}
::gpk::error_t				klib::asciiTargetDestroy						(::klib::SASCIITarget& console)											{
	if(console.Characters	.begin()) ::gpk::gpk_free(console.Characters	.begin());
	if(console.Colors		.begin()) ::gpk::gpk_free(console.Colors		.begin());
	return 0;
}
::gpk::error_t				klib::asciiTargetClear							(::klib::SASCIITarget& console, ::gpk::u0_t character, ::gpk::u1_t color)		{
	::gpk::drawRectangle(console.Characters	, character	, ::gpk::rect2<::gpk::u2_t>{{}, console.Characters	.metrics()});
	::gpk::drawRectangle(console.Colors		, color		, ::gpk::rect2<::gpk::u2_t>{{}, console.Colors		.metrics()});
	return 0;
}
