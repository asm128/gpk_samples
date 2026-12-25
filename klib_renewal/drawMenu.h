#include "klib_input.h"

#include "Menu.h"
#include "klib_ascii_color.h"

#include "gpk_grid.h"

#include <Windows.h>

#ifndef __DRAWMENU_H__98237409236409872364987236498__
#define __DRAWMENU_H__98237409236409872364987236498__

#define MENU_ROFFSET 6

namespace klib
{
	stincxp	::gpk::b8_t	mouseOver			(::gpk::n2<::gpk::s2_t> mousePos, ::gpk::n2<::gpk::s2_t> targetPos, ::gpk::s2_t width)		{ return (mousePos.y == targetPos.y) && (mousePos.x >= targetPos.x) && (mousePos.x < targetPos.x + width); }

#pragma pack(push, 1)
	struct SDrawMenuState {
		SMessageSlow		SlowTitle				= {};
		::gpk::u2_t			MenuItemAccum			= 0;
		::gpk::u2_t			CurrentPage				= 0;
		::gpk::s2_t				CurrentOption			= 0;
	};
#pragma pack(pop)

	void				printMultipageHelp		(::gpk::sc_t * targetASCII, ::gpk::u2_t targetWidth, ::gpk::u2_t targetHeight, ::gpk::u2_t currentPage, ::gpk::u2_t pageCount, ::gpk::u2_t posXOffset);

	template <::gpk::uP_t _FormatLen>
	static	::gpk::s2_t		drawExitOption			(::gpk::sc_t * targetASCII, ::gpk::u1_t * targetAttributes, ::gpk::u2_t targetWidth, ::gpk::u2_t targetHeight, ::gpk::u2_t posXOffset, ::klib::ALIGN_SCREEN align, const ::gpk::sc_t (&formatString)[_FormatLen], const ::gpk::vcc& exitText, ::gpk::b8_t bSelected )		{
		::gpk::s2_t					offsetY					= (::gpk::s2_t)targetHeight-MENU_ROFFSET-1;
		::gpk::s2_t					actualOffsetX			= ::klib::printfToRect(targetASCII, targetWidth, targetHeight, offsetY, posXOffset, align, formatString, "0", exitText.begin());

		::gpk::u1_t				colorBkg				= bSelected ? ::klib::ASCII_COLOR_INDEX_GREEN << 4 : ::klib::ASCII_COLOR_INDEX_GREEN;
		return ::klib::valueToRect(targetAttributes, targetWidth, targetHeight,  offsetY, actualOffsetX, ::klib::SCREEN_LEFT, &colorBkg, 1, (::gpk::s2_t)exitText.size()+3);
	}

	::gpk::s2_t				drawMenu				(SDrawMenuState	& localPersistentState, ::gpk::gchar display, ::gpk::u1_t * targetAttributes, const ::gpk::vcc & title, const ::gpk::view<const ::gpk::vcc> & menuItems, const ::klib::SInput& frameInput, const ::gpk::s2_t noActionValue=-1, ::gpk::u2_t rowWidth=20, ::gpk::b8_t disableEscKeyClose=false, const ::gpk::vcc& exitText=::gpk::vcs{"Exit this menu"});
	template <typename _ReturnType>
	const _ReturnType&	drawMenu				(SDrawMenuState	& localPersistentState, ::gpk::gchar display, ::gpk::u1_t * targetAttributes, const ::gpk::vcc & title, const ::gpk::view<const _ReturnType> & menuItems, const ::gpk::view<const ::gpk::vcc>& menuItemsText, const ::klib::SInput& frameInput, const _ReturnType& exitValue, const _ReturnType& noActionValue=-1, ::gpk::u2_t rowWidth=20, ::gpk::b8_t disableEscKeyClose=false, const ::gpk::vcc& exitText=::gpk::vcs{"Exit this menu"}) {
		const ::gpk::s2_t			exitValueInt			= ::klib::drawMenu(localPersistentState, display, targetAttributes, title, menuItemsText, frameInput, -1, rowWidth, disableEscKeyClose, exitText);
			 if(exitValueInt == (::gpk::s2_t)menuItemsText.size())	return exitValue;
		else if(exitValueInt == -1)								return noActionValue;
		else 													return menuItems[exitValueInt];
	}
	template <typename _ReturnType>
	const _ReturnType	&									drawMenu						(SDrawMenuState	& localPersistentState, ::gpk::gchar display, ::gpk::u1_t * targetAttributes, const ::gpk::vcc & title, const ::gpk::view<const ::klib::SMenuItem<_ReturnType>> & menuItems, const ::klib::SInput& frameInput, const _ReturnType& exitValue, const _ReturnType& noActionValue=-1, ::gpk::u2_t rowWidth=20, ::gpk::b8_t disableEscKeyClose=false, const ::gpk::vcc& exitText=::gpk::vcs{"Exit this menu"}) {
		::gpk::array_obj<::gpk::vcc>					items;
		items.reserve(menuItems.size());
		for(::gpk::u2_t iItem = 0; iItem < menuItems.size(); ++iItem) {
			const ::gpk::vcc								menuText						= menuItems[iItem].Text;
			if(0 == menuText.size())
				break;
			items.push_back(menuText);
		}
		const ::gpk::s2_t												exitValueInt					= ::klib::drawMenu(localPersistentState, display, targetAttributes, title, items, frameInput, -1, rowWidth, disableEscKeyClose, exitText);
			 if(exitValueInt == (::gpk::s2_t)items.size())	return exitValue;
		else if(exitValueInt == -1)						return noActionValue;
		else 											return menuItems[exitValueInt].ReturnValue;
	}

	template <typename _ReturnType>
	struct SMenuHeader {
		::gpk::vcs		Title;
		::gpk::u2_t		RowWidth;
		_ReturnType		ValueExit;
		::gpk::b8_t			bDisableEscapeKey;
		::gpk::vcc		TextExit;
		SDrawMenuState	MenuState;

		constexpr		SMenuHeader				(_ReturnType exitValue, const ::gpk::vcs & title, ::gpk::u2_t rowWidth=24, ::gpk::b8_t disableEscapeKey=false, const ::gpk::vcc & exitText = ::gpk::vcs{"Exit this menu"})
			: Title				(title)
			, RowWidth			(rowWidth)
			, ValueExit			(exitValue)
			, bDisableEscapeKey	(disableEscapeKey)
			, TextExit			(exitText)
			, MenuState			()
		{};
	};

	template <typename _ReturnType>
	const _ReturnType&	drawMenu				(::gpk::gchar & display, ::gpk::u1_t * targetAttributes, SMenuHeader<_ReturnType> & menuInstance, const ::gpk::view<const ::klib::SMenuItem<_ReturnType>> & menuItems, const ::klib::SInput& frameInput, _ReturnType noActionValue = -1) {
		return ::klib::drawMenu(menuInstance.MenuState, display, targetAttributes, menuInstance.Title, menuItems, frameInput, menuInstance.ValueExit, noActionValue, menuInstance.RowWidth, menuInstance.bDisableEscapeKey, menuInstance.TextExit);
	}
} // namespace

#endif // __DRAWMENU_H__98237409236409872364987236498__
