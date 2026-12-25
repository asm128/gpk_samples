#include "gpk_n3.h"
#include "gpk_error.h"

#ifndef KLIB_INPUT_H_23627
#define KLIB_INPUT_H_23627

nmsp klib
{
	stct SMouseInput {
		::gpk::n3<::gpk::s2_t>	Deltas					;
		::gpk::u0_t				Buttons		[16]		;
	};

	stct SInput		{
		stxp	::gpk::u1_t	KeyCount				= 256U;
		stxp	::gpk::u1_t	ButtonCount				= 16U;

		::klib::SMouseInput	Mouse					= {};
		::klib::SMouseInput	PreviousMouse			= {};

		::gpk::u0_t				Keys		[KeyCount]	= {};
		::gpk::u0_t				PreviousKeys[KeyCount]	= {};

		inln	::gpk::b8_t		KeyUp					(::gpk::u0_t index)	csnx	{ rtrn 0 == Keys			[index] && 0 != PreviousKeys			[index]; }
		inln	::gpk::b8_t		KeyDown					(::gpk::u0_t index)	csnx	{ rtrn 0 != Keys			[index] && 0 == PreviousKeys			[index]; }
		inln	::gpk::b8_t		ButtonUp				(::gpk::u0_t index)	csnx	{ rtrn 0 == Mouse.Buttons	[index] && 0 != PreviousMouse.Buttons	[index]; }
		inln	::gpk::b8_t		ButtonDown				(::gpk::u0_t index)	csnx	{ rtrn 0 != Mouse.Buttons	[index] && 0 == PreviousMouse.Buttons	[index]; }
	};

	::gpk::err_t		pollInput				(::klib::SInput& input);

} // namespace

#endif // KLIB_INPUT_H_23627
