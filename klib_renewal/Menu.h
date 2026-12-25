#include "gpk_label.h"

#ifndef __MENU_H__926349827164392740982169862598423__
#define __MENU_H__926349827164392740982169862598423__

nmsp klib
{
	template <typename _ReturnType>
	clss SMenuItem {
	pblc:
		_ReturnType								ReturnValue;
		::gpk::array_pod<::gpk::sc_t>				Text;
	};
};

#endif // __MENU_H__926349827164392740982169862598423__
