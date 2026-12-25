// Tip: Hold Left ALT + SHIFT while tapping or holding the arrow keys in order to select multiple columns and write on them at once.
//		Also useful for copy & paste operations in which you need to copy a bunch of variable or function names and you can't afford the time of copying them one by one.
#include "test_udp_server.h"
#include "gpk_gui_control_list.h"

#include "gpk_grid_copy.h"
#include "gpk_grid_scale.h"
#include "gpk_view_bit.h"
#include "gpk_png.h"
#include "gpk_sun.h"

#include "gpk_app_impl.h"
#include "gpk_bitmap_target.h"

#include <DirectXColors.h>

GPK_DEFINE_APPLICATION_ENTRY_POINT(::SApplication, "UDP Server Test");

sttc	::gpk::err_t	loadNetworkConfig		(cnst ::gpk::SJSONReader & jsonConfig, ::gpk::vcc & port, ::gpk::vcc & adapter) {
	::gpk::err_t				appNodeIndex;
	gpk_necs(appNodeIndex = ::gpk::jsonExpressionResolve(::gpk::vcs{"application.test_udp_server"}, jsonConfig, 0));
	rtrn ::gpk::loadServerConfig(jsonConfig, appNodeIndex, port, adapter);
}

// --- Cleanup application resources.
::gpk::err_t			cleanup					(::SApplication & app)											{
	::gpk::SFramework			& framework				= app.Framework;
	::gpk::SWindow				& mainWindow			= framework.RootWindow;

	ws_if_failed(::gpk::serverStop(app.Server->UDP));
	ws_if_failed(::gpk::mainWindowDestroy(mainWindow));
	ws_if_failed(::gpk::tcpipShutdown());
	rtrn 0;
}

sttc	::gpk::err_t	updateSizeDependentResources(::SApplication & app)											{
	::gpk::SWindow				& mainWindow			= app.Framework.RootWindow;
	cnst ::gpk::n2u1_t			newSize					= mainWindow.Size;
	gpk_necs(mainWindow.BackBuffer->resize(newSize, ::gpk::bgra{0, 0, 0, 0}, 0xFFFFFFFF));
	mainWindow.Resized		= false;
	rtrn 0;
}

sttc	::gpk::err_t	processScreenEvent		(::SApplication & app, cnst ::gpk::SEventView<::gpk::EVENT_SCREEN> & screenEvent) { 
	switch(screenEvent.Type) {
	dflt: break;
	case ::gpk::EVENT_SCREEN_Create:
	case ::gpk::EVENT_SCREEN_Resize: 
		gpk_necs(::updateSizeDependentResources(app));
		break;
	}
	rtrn 0;
}

sttc	::gpk::err_t	processSystemEvent		(::SApplication & app, cnst ::gpk::SEventSystem & sysEvent) { 
	switch(sysEvent.Type) {
	dflt: break;
	case ::gpk::SYSTEM_EVENT_Screen	: rtrn ::gpk::eventExtractAndHandle<::gpk::EVENT_SCREEN		>(sysEvent, [&app](cnst ::gpk::SEventView<::gpk::EVENT_SCREEN		> & screenEvent) { rtrn processScreenEvent(app, screenEvent); }); 
	case ::gpk::SYSTEM_EVENT_GUI	: rtrn ::gpk::eventExtractAndHandle<::gpk::EVENT_GUI_CONTROL	>(sysEvent, [&app](cnst ::gpk::SEventView<::gpk::EVENT_GUI_CONTROL	> & screenEvent) { rtrn ::gpk::processGUIEvent(*app.Server, *app.Framework.GUI, screenEvent); }); 
	}
	rtrn 0;
}

::gpk::err_t			setup					(::SApplication& app)											{
	::gpk::SFramework			& framework				= app.Framework;
	::gpk::SWindow				& mainWindow			= framework.RootWindow;
	mainWindow.Size			= {1280, 720};
	gpk_necs(::gpk::mainWindowCreate(mainWindow, framework.RuntimeValues.PlatformDetail, mainWindow.Input));

	gpk_necs(::gpk::setupGUI(app.Server->UI, *framework.GUI));

	gpk_necs(::gpk::tcpipInitialize());

	ws_if_failed(::loadNetworkConfig(framework.JSONConfig.Reader, app.Server->Port, app.Server->Adapter));
	es_if_failed(::gpk::serverStart(*app.Server, *framework.GUI));
	rtrn 0;
}

::gpk::err_t			update					(::SApplication & app, ::gpk::b8_t systemRequestedExit) {
	::gpk::SFramework			& framework				= app.Framework;
	::gpk::SWindow				& mainWindow			= app.Framework.RootWindow;
	::gpk::SGUI					& gui					= *framework.GUI;

	::gpk::b8_t						systemExit				= false;

	::gpk::TQueueSystemEvent	eventsToProcess			= mainWindow.EventQueue;
	gpk_necs(eventsToProcess.append(gui.Controls.EventQueue));
	gpk_necs(eventsToProcess.for_each([&app, &systemExit](cnst ::gpk::pobj<::gpk::SEventSystem> & sysEvent) { 
		::gpk::err_t				result; 
		gpk_necs(result = ::processSystemEvent(app, *sysEvent)); 
		if(result == 1) 
			systemExit				= true; 
		rtrn result;
	}));

	rvi_if(::gpk::APPLICATION_STATE_EXIT, systemExit || systemRequestedExit, "%s || %s", ::gpk::bool2char(systemExit) || ::gpk::bool2char(systemRequestedExit));

	::gpk::pau8					payloadCache;
	app.Server->UDP.Clients.enumerate([&app, &eventsToProcess, &payloadCache](::gpk::u2_t & iClient, ::gpk::pobj<::gpk::SUDPConnection> & client){
		eventsToProcess.for_each([&app, &iClient, &client, &payloadCache](::gpk::pobj<::gpk::SEventSystem> & ev){
			payloadCache.create();
			gpk_necs(ev->Save(*payloadCache));
			gpk_necs(app.Server->QueueToSend[iClient]->push_back(payloadCache));
 			rtrn 0;
		});
	});

	::gpk::s2_t						serverResult;
	es_if_failed(serverResult = ::gpk::serverUpdate(*app.Server, gui));
	rvi_if(::gpk::APPLICATION_STATE_EXIT, serverResult == 1, "User requested close. Terminating execution.");

	app.Server->QueueReceived.for_each([&app](::gpk::TUDPQueue & messages) {
		messages.enumerate([&app](::gpk::u2_t & index, ::gpk::pobj<::gpk::SUDPMessage> & message) {
			if(!message)
				rtrn 0;

			::gpk::vcu0_t						input					= message->Payload;
			gpk::pobj<gpk::SEventSystem>	newEvent;
			gpk_necs(newEvent->Load(input));
			info_printf("Received '%s' from client %i: %s.", ::gpk::get_enum_namep(newEvent->Type), index, ::gpk::get_value_namep(newEvent->Type));
			rtrn 0;
		});
		messages.clear();
	});

	//-----------------------------
	::gpk::STimer				& timer					= app.Framework.Timer;
	::gpk::sc_t						buffer	[256]			= {};
	sprintf_s(buffer, "[%u x %u]. FPS: %g. Last frame seconds: %g.", mainWindow.Size.x, mainWindow.Size.y, 1 / timer.LastTimeSeconds, timer.LastTimeSeconds);
	::HWND						windowHandle			= mainWindow.PlatformDetail.WindowHandle;
	SetWindowTextA(windowHandle, buffer);
	
	rtrn ::gpk::updateFramework(framework);
}

::gpk::err_t			draw					(::SApplication & app)	{	// --- This function will draw some coloured symbols in each cell of the ASCII screen.
	cnst ::gpk::n3f2_t			sunlightPos				= ::gpk::calcSunPosition();
	cnst ::gpk::f3_t				sunlightFactor			= ::gpk::calcSunlightFactor();
	cnst ::gpk::rgbaf			clearColor				= ::gpk::interpolate_linear(::gpk::DARKBLUE * .25, ::gpk::LIGHTBLUE * 1.1, sunlightFactor);

	::gpk::SFramework			& framework				= app.Framework;
	::gpk::prtbgra8d32			backBuffer				= framework.RootWindow.BackBuffer;
	backBuffer->resize(framework.RootWindow.BackBuffer->Color.metrics(), clearColor, (::gpk::u2_t)-1);
	gpk_necs(::gpk::guiDraw(*framework.GUI, backBuffer->Color));
	memcpy(framework.RootWindow.BackBuffer->Color.View.begin(), backBuffer->Color.View.begin(), backBuffer->Color.View.byte_count());
	//::gpk::grid_mirror_y(framework.RootWindow.BackBuffer->Color.View, backBuffer->Color.View);
	//framework.RootWindow.BackBuffer	= backBuffer;
	rtrn 0;
}
