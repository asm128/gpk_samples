#include "klib_ascii_display.h"
#include "klib_ascii_color.h"
#include "gpk_array.h"

#if defined(GPK_WINDOWS)
#	include <Windows.h>
#else
#	error "Not implemented."
#endif


#if defined(GPK_WINDOWS)
					::gpk::error_t						klib::asciiDisplayTitleSet						(const ::gpk::view<const ::gpk::sc_t>& title)															{ return (0 == SetConsoleTitle(title.begin() ? title.begin() : "")) ? -1 : 0; }

struct SWindowsConsoleInfo {
						::CONSOLE_FONT_INFOEX				InfoFontOriginal								= {sizeof(::CONSOLE_FONT_INFOEX)};
						::CONSOLE_FONT_INFOEX				InfoFontCurrent									= {sizeof(::CONSOLE_FONT_INFOEX)};
						::CONSOLE_SCREEN_BUFFER_INFOEX		InfoScreenBufferOriginal						= {sizeof(::CONSOLE_SCREEN_BUFFER_INFOEX)};
						::CONSOLE_SCREEN_BUFFER_INFOEX		InfoScreenBufferCurrent							= {sizeof(::CONSOLE_SCREEN_BUFFER_INFOEX)};
						::gpk::b8_t								Created											= false;
						::gpk::b8_t								SystemOwned										= false;
};

static				::gpk::array_pod<::gpk::u0_t >			g_bufferClearCharacter							= {};
static				::gpk::array_pod<::gpk::u1_t>			g_bufferClearColors								= {};
static				::SWindowsConsoleInfo				g_ConsoleInfo									= {};
stacxpr	const ::gpk::SColorRGBA				g_DefaultPalette	[]							= 
	{ ::klib::ASCII_COLOR_0							
	, ::klib::ASCII_COLOR_1							
	, ::klib::ASCII_COLOR_2							
	, ::klib::ASCII_COLOR_3							
	, ::klib::ASCII_COLOR_4							
	, ::klib::ASCII_COLOR_5							
	, ::klib::ASCII_COLOR_6							
	, ::klib::ASCII_COLOR_7							
	, ::klib::ASCII_COLOR_8							
	, ::klib::ASCII_COLOR_9							
	, ::klib::ASCII_COLOR_10							
	, ::klib::ASCII_COLOR_11							
	, ::klib::ASCII_COLOR_12							
	, ::klib::ASCII_COLOR_13							
	, ::klib::ASCII_COLOR_14							
	, ::klib::ASCII_COLOR_15							
	};

					::gpk::error_t						klib::asciiDisplayInfo							(::klib::SASCIIDisplayInfo& displayInfo)																{ 
	::CONSOLE_SCREEN_BUFFER_INFOEX								& csbiInfo										= g_ConsoleInfo.InfoScreenBufferCurrent;
	displayInfo.DisplaySizeMax								= {65535U, 65535U};
	displayInfo.DisplaySizeCurrent							= {(::gpk::u2_t)csbiInfo.dwSize.X, (::gpk::u2_t)csbiInfo.dwSize.Y};
	displayInfo.ColorWidth									= 24;
	displayInfo.PaletteSize									= 16;
	return 0; 
}

					::gpk::error_t						initWindowsConsoleProperties					(::gpk::s2_t width, ::gpk::s2_t height, const ::gpk::SColorRGBA* palette)												{
	const ::HANDLE												handleConsoleOut								= ::GetStdHandle(STD_OUTPUT_HANDLE);	// Get console output handle

	::CONSOLE_SCREEN_BUFFER_INFOEX								& csbiInfo										= g_ConsoleInfo.InfoScreenBufferCurrent;
	csbiInfo.dwSize											= {(::SHORT)width, (::SHORT)height};
	csbiInfo.dwMaximumWindowSize							= {(::SHORT)width, (::SHORT)height};

	// We're forced to set up the colors at this point because for some reason the GetConsoleScreenBufferInfoEx() function doesn't return the color table properly,
	// thus they're all 0 when we call SetConsoleScreenBufferInfoEx() causing all the colors to be reset to COLOR_BLACK.
	// Ideally we would have a setConsoleColors() function to do this separately.
	for(::gpk::u2_t iColor = 0; iColor < 16; ++iColor)
		csbiInfo.ColorTable[iColor]								= palette[iColor];

	csbiInfo.wAttributes									= ::klib::ASCII_COLOR_INDEX_WHITE;
	
	::gpk::u2_t													newClearSize									= width * height;
	if(newClearSize > g_bufferClearCharacter.size()) {
		g_bufferClearCharacter	.resize(newClearSize);
		g_bufferClearColors		.resize(newClearSize);
	}
	ree_if(FALSE == ::SetConsoleScreenBufferInfoEx(handleConsoleOut, &csbiInfo), "Failed to set console properties.");
	return 0;
}

					::gpk::error_t						klib::asciiDisplayResize						(::gpk::u2_t width, ::gpk::u2_t height)																		{ return ::initWindowsConsoleProperties(width, height, (const ::gpk::SColorRGBA*)g_ConsoleInfo.InfoScreenBufferCurrent.ColorTable); }
					::gpk::error_t						klib::asciiDisplayPaletteReset					()																										{ return ::initWindowsConsoleProperties(g_ConsoleInfo.InfoScreenBufferCurrent.dwSize.X, g_ConsoleInfo.InfoScreenBufferCurrent.dwSize.Y, g_DefaultPalette); }
					::gpk::error_t						klib::asciiDisplayPaletteSet					(const ::gpk::view<::gpk::SColorRGBA>& palette)													{
	ree_if(palette.size() < 16, "Palette too small. 16 colors are required for the console palette to be valid.");
	return ::initWindowsConsoleProperties(g_ConsoleInfo.InfoScreenBufferCurrent.dwSize.X, g_ConsoleInfo.InfoScreenBufferCurrent.dwSize.Y, palette.begin());
}

					::gpk::error_t						klib::asciiDisplaySize							(::gpk::n2<::gpk::u2_t>& size)																		{
	const ::CONSOLE_SCREEN_BUFFER_INFOEX						& csbiInfo										= g_ConsoleInfo.InfoScreenBufferCurrent;
	size													= {(::gpk::u2_t)csbiInfo.dwSize.X, (::gpk::u2_t)csbiInfo.dwSize.Y};
	return 0;
}

					::gpk::error_t						klib::asciiDisplayClear							(::gpk::u0_t character, ::gpk::u1_t colorRef)																	{
	ree_if(false == ::g_ConsoleInfo.Created, "Cannot clear console if the console wasn't created!");
	ree_if(0 == ::g_bufferClearCharacter.size(), "Cannot clear zero-sized console!");
	if(g_bufferClearCharacter[0] != character)
		memset(&g_bufferClearCharacter[0], character, g_bufferClearCharacter.size());
	const ::gpk::u1_t												colors[4]										= {colorRef, colorRef, colorRef, colorRef};
	if(g_bufferClearColors[0] != colorRef) {
		 if(g_bufferClearColors.size() % 4) {
			for(::gpk::u2_t iCell = 0; iCell < g_bufferClearColors.size(); ++iCell)
				*(::gpk::u3_t*)g_bufferClearColors[iCell]						= *(::gpk::u3_t*)colors;
		}
		else if(g_bufferClearColors.size() % 2) {
			for(::gpk::u2_t iCell = 0; iCell < g_bufferClearColors.size(); ++iCell)
				*(::gpk::u2_t*)g_bufferClearColors[iCell]						= *(::gpk::u2_t*)colors;
		}
		else {
			for(::gpk::u2_t iCell = 0; iCell < g_bufferClearColors.size(); ++iCell)
				g_bufferClearColors[iCell]									= colorRef;
		}
	}

	const ::CONSOLE_SCREEN_BUFFER_INFOEX						& csbiInfo										= g_ConsoleInfo.InfoScreenBufferCurrent;
	::gpk::u2_t													sizeFrontBuffer									= csbiInfo.dwSize.X * csbiInfo.dwSize.Y;
	::COORD														offset											= {0, 0};
	::DWORD														dummy											= 0;
	const ::HANDLE												handleConsoleOut								= ::GetStdHandle(STD_OUTPUT_HANDLE);	// Get console output handle
	ree_if(0 == ::WriteConsoleOutputCharacter(handleConsoleOut, (const ::gpk::sc_t*)	g_bufferClearCharacter	.begin(), ::gpk::max(0U, ::gpk::min(g_bufferClearCharacter	.size(), (::gpk::u2_t)sizeFrontBuffer)), offset, &dummy ), "How did this happen?");
	ree_if(0 == ::WriteConsoleOutputAttribute(handleConsoleOut,					g_bufferClearColors		.begin(), ::gpk::max(0U, ::gpk::min(g_bufferClearColors		.size(), (::gpk::u2_t)sizeFrontBuffer)), offset, &dummy ), "How did this happen?");
	return 0;
}

					::gpk::error_t						klib::asciiDisplayPresent						(const ::gpk::view<const ::gpk::u0_t>& characters, const ::gpk::view<const ::gpk::u1_t>& colors)	{ 
	ree_if(false == ::g_ConsoleInfo.Created, "Cannot present console if the console wasn't created!");
	const ::HANDLE												handleConsoleOut								= ::GetStdHandle( STD_OUTPUT_HANDLE );	// Get console output handle	
	const ::CONSOLE_SCREEN_BUFFER_INFOEX						& csbiInfo										= g_ConsoleInfo.InfoScreenBufferCurrent;
	::gpk::u2_t													sizeFrontBuffer									= csbiInfo.dwSize.X * csbiInfo.dwSize.Y;
	::COORD														offset											= {0, 0};
	::DWORD														dummy											= 0;
	::WriteConsoleOutputCharacter(handleConsoleOut, (const ::gpk::sc_t*)	characters	.begin(), ::gpk::max(0U, ::gpk::min(characters	.size(), (::gpk::u2_t)sizeFrontBuffer)), offset, &dummy );
	::WriteConsoleOutputAttribute(handleConsoleOut,					colors		.begin(), ::gpk::max(0U, ::gpk::min(colors		.size(), (::gpk::u2_t)sizeFrontBuffer)), offset, &dummy );
	return 0; 
}

					BOOL WINAPI							handlerConsoleRoutine							(_In_ DWORD dwCtrlType)																					{
	switch(dwCtrlType) {
	case CTRL_C_EVENT:
	case CTRL_CLOSE_EVENT:
	case CTRL_BREAK_EVENT:
	default:
		return TRUE;
	}
}

					::gpk::error_t						klib::asciiDisplayDestroy						()																									{ 
	rww_if(false == g_ConsoleInfo.Created, "Redundant destruction of system console.");
#if defined(GPK_WINDOWS)
	::SetConsoleCtrlHandler(::handlerConsoleRoutine, FALSE);
	const ::HANDLE												hConsoleOut										= ::GetStdHandle( STD_OUTPUT_HANDLE );
	::SetCurrentConsoleFontEx		(hConsoleOut, FALSE, &g_ConsoleInfo.InfoFontOriginal	);
	::SetConsoleScreenBufferInfoEx	(hConsoleOut, &g_ConsoleInfo.InfoScreenBufferOriginal	);
	::FreeConsole();
	::fclose(stdout);
	::FILE *										
	stream													= 0; ::freopen_s	(&stream, "CONIN$", "r+", stdin);
	stream													= 0; ::fopen_s		(&stream, "CONOUT$", "w+");
#elif defined(__ANDROID__)
#else 
#	error "Not implemented."
#endif
	g_ConsoleInfo.Created									= false;
	return 0; 
}

#else
#	error "Not implemented."
#endif

					::gpk::error_t						klib::asciiDisplayCreate						(::gpk::u2_t frontBufferWidth, ::gpk::u2_t frontBufferHeight)													{
#if defined(GPK_WINDOWS)
	::gpk::b8_t														createdConsole									= (FALSE == ::AllocConsole()) ? false : true;
	if(createdConsole)
		::AttachConsole(::GetCurrentProcessId());

	::EnableMenuItem
		( ::GetSystemMenu(::GetConsoleWindow(), FALSE)
	    , SC_CLOSE
	    , MF_BYCOMMAND | MF_GRAYED 
		);

	if(createdConsole) {
		const HANDLE												hConsoleIn										= ::GetStdHandle(STD_INPUT_HANDLE);
		DWORD														mode											= 0;
		::GetConsoleMode(hConsoleIn, &mode);
		mode													&= ~(DWORD)ENABLE_QUICK_EDIT_MODE;
		::SetConsoleMode(hConsoleIn, mode);

		FILE*												
		stream													= 0; ::freopen_s(&stream, "CONOUT$", "w+", stdout);
		stream													= 0; ::freopen_s(&stream, "CONIN$", "r+", stdin);
	}

	SetConsoleTitle("Vulgar Display of Power v0.00.1");
	::SetConsoleCtrlHandler(::handlerConsoleRoutine, TRUE);
	const HANDLE												hConsoleOut										= ::GetStdHandle( STD_OUTPUT_HANDLE );
	::GetCurrentConsoleFontEx		( hConsoleOut, TRUE	, &g_ConsoleInfo.InfoFontOriginal			);
	::GetConsoleScreenBufferInfoEx	( hConsoleOut		, &g_ConsoleInfo.InfoScreenBufferOriginal	);
	g_ConsoleInfo.InfoFontCurrent							= g_ConsoleInfo.InfoFontOriginal			;
	g_ConsoleInfo.InfoScreenBufferCurrent					= g_ConsoleInfo.InfoScreenBufferOriginal	;

	::CONSOLE_FONT_INFOEX										infoFont										= {sizeof(::CONSOLE_FONT_INFOEX)};
	infoFont.dwFontSize.X									= 8;
	infoFont.dwFontSize.Y									= 12;
	::wcscpy_s(infoFont.FaceName, L"Terminal");
	::SetCurrentConsoleFontEx(hConsoleOut, FALSE, &infoFont);

	::CONSOLE_SCREEN_BUFFER_INFOEX								& csbiInfo										= g_ConsoleInfo.InfoScreenBufferCurrent;
	csbiInfo.srWindow										= {10, 10, 800, 600};

	::initWindowsConsoleProperties(frontBufferWidth, frontBufferHeight, g_DefaultPalette);
	g_ConsoleInfo.Created									= true;
	g_ConsoleInfo.SystemOwned								= createdConsole ? false : true;
#elif defined(__ANDROID__)
#else
#	error "Not implemented."
#endif
	return 0; 
}
