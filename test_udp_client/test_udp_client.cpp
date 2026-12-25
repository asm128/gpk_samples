// Tip: Hold Left ALT + SHIFT while tapping or holding the arrow keys in order to select multiple columns and write on them at once.
//		Also useful for copy & paste operations in which you need to copy a bunch of variable or function names and you can't afford the time of copying them one by one.
#include "test_udp_client.h"
#include "gpk_sun.h"

#include "gpk_grid_copy.h"
#include "gpk_grid_scale.h"
#include "gpk_view_bit.h"
#include "gpk_matrix.h"
#include "gpk_png.h"

#include "gpk_app_impl.h"
#include "gpk_bitmap_target.h"

#include <DirectXColors.h>

GPK_DEFINE_APPLICATION_ENTRY_POINT(::SApplication, "UDP Client Test");

sttc	::gpk::err_t	loadNetworkConfig	(cnst ::gpk::SJSONReader & jsonConfig, ::gpk::vcc & remote_ip, ::gpk::vcc & remote_port) {
	::gpk::err_t				appNodeIndex;
	gpk_necs(appNodeIndex = ::gpk::jsonExpressionResolve(::gpk::vcs{"application.test_udp_client"}, jsonConfig, 0));
	rtrn ::gpk::loadClientConfig(jsonConfig, appNodeIndex, remote_ip, remote_port);
}

// --- Cleanup application resources.
::gpk::err_t			cleanup				(::SApplication & app)											{
	::gpk::SFramework			& framework			= app.Framework;
	::gpk::SWindow				& mainWindow		= framework.RootWindow;

	ws_if_failed(::gpk::clientDisconnect(app.Client.UDP));
	ws_if_failed(::gpk::mainWindowDestroy(mainWindow));
	ws_if_failed(::gpk::tcpipShutdown());
	rtrn 0;
}

sttc	::gpk::err_t	updateSizeDependentResources(::SApplication & app)											{
	::gpk::SWindow				& mainWindow		= app.Framework.RootWindow;
	cnst ::gpk::n2u1_t			newSize				= mainWindow.Size;
	gpk_necs(mainWindow.BackBuffer->resize(newSize, ::gpk::bgra{0, 0, 0, 0}, 0xFFFFFFFF));
	mainWindow.Resized		= false;
	rtrn 0;
}

sttc	::gpk::err_t	processScreenEvent	(::SApplication & app, cnst ::gpk::SEventView<::gpk::EVENT_SCREEN> & screenEvent) { 
	switch(screenEvent.Type) {
	dflt: break;
	case ::gpk::EVENT_SCREEN_Create:
	case ::gpk::EVENT_SCREEN_Resize: 
		gpk_necs(::updateSizeDependentResources(app));
		break;
	}
	rtrn 0;
}

sttc	::gpk::err_t	processSystemEvent	(::SApplication & app, cnst ::gpk::SEventSystem & sysEvent) { 
	switch(sysEvent.Type) {
	dflt: break;
	case ::gpk::SYSTEM_EVENT_Screen	: rtrn ::gpk::eventExtractAndHandle<::gpk::EVENT_SCREEN		>(sysEvent, [&app](cnst ::gpk::SEventView<::gpk::EVENT_SCREEN		> & screenEvent) { rtrn processScreenEvent(app, screenEvent); });
	case ::gpk::SYSTEM_EVENT_GUI	: rtrn ::gpk::eventExtractAndHandle<::gpk::EVENT_GUI_CONTROL	>(sysEvent, [&app](cnst ::gpk::SEventView<::gpk::EVENT_GUI_CONTROL	> & screenEvent) { rtrn processGUIEvent	(app.Client, *app.Framework.GUI, screenEvent); });
	}
	rtrn 0;
}

::gpk::err_t			setup				(::SApplication& app)											{
	::gpk::SFramework			& framework			= app.Framework;
	::gpk::SWindow				& mainWindow		= framework.RootWindow;
	mainWindow.Size			= {1280, 720};
	gpk_necs(::gpk::mainWindowCreate(mainWindow, framework.RuntimeValues.PlatformDetail, mainWindow.Input));	// create platform widnow

	::gpk::SGUI					& gui				= *framework.GUI;
	gpk_necs(::gpk::setupGUI(app.Client.UI, gui));

	gpk_necs(::gpk::tcpipInitialize());
	ws_if_failed(::loadNetworkConfig(framework.JSONConfig.Reader, app.Client.RemoteIp, app.Client.RemotePort));
	es_if_failed(::gpk::clientConnect(app.Client, *framework.GUI));	// Preemptively try to connect to the gate server. 

	rtrn 0;
}

::gpk::err_t			update				(::SApplication & app, ::gpk::b8_t systemRequestedExit)					{
	::gpk::SFramework			& framework			= app.Framework;
	::gpk::SWindow				& mainWindow		= app.Framework.RootWindow;
	::gpk::SGUI					& gui				= *framework.GUI;

	::gpk::b8_t						systemExit			= false;

	gpk::TQueueSystemEvent		eventsToProcess		= mainWindow.EventQueue;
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
	eventsToProcess.for_each([&app, &payloadCache](::gpk::pobj<::gpk::SEventSystem> & ev){
		payloadCache.create();
		gpk_necs(ev->Save(*payloadCache));
		app.Client.QueueToSend.push_back(payloadCache);
 		rtrn 0;
	});

	::gpk::s2_t						clientResult;
	gpk_necs(clientResult = ::gpk::clientUpdate(app.Client, gui));
	rvi_if(::gpk::APPLICATION_STATE_EXIT, clientResult > 0, "User requested close (%i). Terminating execution.", clientResult);

	app.Client.QueueReceived.for_each([&app](::gpk::pobj<::gpk::SUDPMessage> & udp){ 
		if(udp && udp->Payload.size()) {
			::gpk::pobj<::gpk::SEventSystem>	eventReceived;
			::gpk::vcu0_t							inputBytes			= udp->Payload;
			es_if_failed(eventReceived->Load(inputBytes)); 
		}
	});

	//-----------------------------
	::gpk::STimer				& timer					= app.Framework.Timer;
	::gpk::sc_t						buffer	[256]			= {};
	sprintf_s(buffer, "[%u x %u]. FPS: %g. Last frame seconds: %g.", mainWindow.Size.x, mainWindow.Size.y, 1 / timer.LastTimeSeconds, timer.LastTimeSeconds);
	::HWND						windowHandle			= mainWindow.PlatformDetail.WindowHandle;
	SetWindowTextA(windowHandle, buffer);
	
	rtrn ::gpk::updateFramework(framework);
}

::gpk::err_t			draw					(::SApplication& app)											{	// --- This function will draw some coloured symbols in each cell of the ASCII screen.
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
