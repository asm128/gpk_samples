#include "gpk_test_lobby.h"
#include "gpk_bitmap_file.h"
#include "gpk_tcpip.h"
#include "gpk_parse.h"
#include "gpk_gui_control_list.h"

//#define GPK_AVOID_LOCAL_APPLICATION_MODULE_MODEL_EXECUTABLE_RUNTIME
#include "gpk_app_impl.h"

GPK_DEFINE_APPLICATION_ENTRY_POINT(::gme::SApplication, "Module Explorer");

::gpk::error_t			cleanup		(::gme::SApplication & app)						{
	app.LobbyServer.Stop();
	::gpk::mainWindowDestroy(app.Framework.RootWindow);
	::gpk::tcpipShutdown();
	return 0;
}

::gpk::error_t			setup		(::gme::SApplication & app)						{
	::gpk::SFramework				& framework					= app.Framework;
	::gpk::SWindow					& mainWindow				= framework.RootWindow;
	es_if(errored(::gpk::mainWindowCreate(mainWindow, framework.RuntimeValues.PlatformDetail, mainWindow.Input)));
	::gpk::SGUI						& gui						= *framework.GUI;
	app.IdExit															= ::gpk::controlCreate(gui);
	::gpk::SControlPlacement					& controlExit				= gui.Controls.Placement[app.IdExit];
	controlExit.Area			= {{0, 0}, {64, 20}};
	controlExit.Border			= {1, 1, 1, 1};
	controlExit.Margin			= {1, 1, 1, 1};
	controlExit.Align			= ::gpk::ALIGN_BOTTOM_RIGHT;
	::gpk::SControlText				& controlText				= gui.Controls.Text[app.IdExit];
	controlText.Text			= "Exit";
	controlText.Align			= ::gpk::ALIGN_CENTER;
	::gpk::SControlConstraints		& controlConstraints		= gui.Controls.Constraints[app.IdExit];
	controlConstraints.AttachSizeToText.y	= app.IdExit;
	controlConstraints.AttachSizeToText.x	= app.IdExit;
	::gpk::controlSetParent(gui, app.IdExit, -1);
	::gpk::tcpipInitialize();
	::gpk::u3_t						port						= 9998;
	::gpk::u3_t						adapter						= 0;
	::gpk::vcs						jsonPort					= {};
	const ::gpk::SJSONReader		& jsonReader				= framework.JSONConfig.Reader;
	{ // load port from config file
		wf_if(errored(::gpk::jsonExpressionResolve(::gpk::vcs{"application.gpk_lobby.listen_port"}, jsonReader, 0, jsonPort)), "Failed to load config from json! Last contents found: %s.", jsonPort.begin())
		else {
			::gpk::parseIntegerDecimal(jsonPort, port);
			info_printf("Remote port: %u.", (::gpk::u2_t)port);
		}
		jsonPort															= {};
		wf_if(errored(::gpk::jsonExpressionResolve(::gpk::vcs{"application.gpk_lobby.adapter"}, jsonReader, 0, jsonPort)), "Failed to load config from json! Last contents found: %s.", jsonPort.begin())
		else {
			::gpk::parseIntegerDecimal(jsonPort, adapter);
			info_printf("Adapter: %u.", (::gpk::u2_t)adapter);
		}
	}
	gpk_necall(app.LobbyServer.Start((::gpk::u1_t)port, (::gpk::s1_t)adapter), "port: %i, adapter: %i", port, adapter);
	return 0;
}

::gpk::error_t			update		(::gme::SApplication & app, ::gpk::b8_t exitSignal)	{
	::gpk::STimer															timer;
	rvis_if(::gpk::APPLICATION_STATE_EXIT, exitSignal);
	{
		::std::lock_guard														lock						(app.LockRender);
		app.Framework.RootWindow.BackBuffer									= app.Offscreen;
	}
	::gpk::SFramework				& framework					= app.Framework;
	rvis_if(::gpk::APPLICATION_STATE_EXIT, ::gpk::APPLICATION_STATE_EXIT == ::gpk::updateFramework(app.Framework));

	::gpk::SGUI					& gui			= *framework.GUI;
	::gpk::acid					toProcess		= {};
	if(1 == ::gpk::guiProcessControls(gui, [&app](::gpk::cid_t iControl) { return one_if(iControl == app.IdExit); }))
		return 1;

	{
		::std::lock_guard					lock						(app.LobbyServer.Server.Mutex);
		app.LobbyServer.MessagesToProcess.resize(app.LobbyServer.Server.Clients.size());
		for(::gpk::u2_t iClient = 0, countClients = app.LobbyServer.Server.Clients.size(); iClient < countClients; ++iClient) {
			::gpk::pnco<::gpk::SUDPConnection>	client						= app.LobbyServer.Server.Clients[iClient];
			if(client->State != ::gpk::UDP_CONNECTION_STATE_IDLE || 0 == client->KeyPing)
				continue;
			{
				::std::lock_guard					lockRecv					(client->Queue.MutexReceive);
				for(::gpk::s2_t iMessage = 0; iMessage < (::gpk::s2_t)client->Queue.Received.size(); ++iMessage) {
					if(client->Queue.Received[iMessage]->Command.Type == ::gpk::ENDPOINT_COMMAND_TYPE_RESPONSE)
						continue;
					::gpk::pobj<::gpk::SUDPMessage>		messageReceived				= client->Queue.Received[iMessage];
					gpk_necall(app.LobbyServer.MessagesToProcess[iClient].push_back(messageReceived), "%s", "Out of memory?");
					client->Queue.Received.remove_unordered(iMessage--);
				}
			}
		}
		::gpk::sleep(10);
	}
	static	::gpk::u2_t				currentMessage;
	::gpk::sc_t							messageToSend	[256]		= {};
	for(::gpk::u2_t iClient = 0; iClient < app.LobbyServer.MessagesToProcess.size(); ++iClient) {
		const ::gpk::aobj<::gpk::pobj<::gpk::SUDPMessage>>	& clientQueue				= app.LobbyServer.MessagesToProcess[iClient];
		for(::gpk::u2_t iMessage = 0; iMessage < clientQueue.size(); ++iMessage) {
			::gpk::pobj<::gpk::SUDPMessage>	messageReceived				= clientQueue[iMessage];
			::gpk::vcu0_t						viewPayload					= messageReceived->Payload;
			info_printf("Client %i received: %s.", iClient, viewPayload.begin());
			{
				::std::lock_guard				lock						(app.LobbyServer.Server.Mutex);
				::gpk::pnco<::gpk::SUDPConnection>	client					= app.LobbyServer.Server.Clients[iClient];
				if(client->State != ::gpk::UDP_CONNECTION_STATE_IDLE)
					continue;

				sprintf_s(messageToSend, "Message arrived(true, true    ): %u", currentMessage++); ::gpk::connectionPushData(*client, client->Queue, {(const ::gpk::u0_t*)messageToSend, (::gpk::u2_t)strlen(messageToSend)}, true, true	, 10);
				//sprintf_s(messageToSend, "Message arrived(false, true   ): %u", currentMessage++); ::gpk::connectionPushData(*client, client->Queue, {(const uint8_t*)messageToSend, strlen(messageToSend)}, false, true	, 10);
				//sprintf_s(messageToSend, "Message arrived(true, false   ): %u", currentMessage++); ::gpk::connectionPushData(*client, client->Queue, {(const uint8_t*)messageToSend, strlen(messageToSend)}, true, false	, 10);
				//sprintf_s(messageToSend, "Message arrived(false, false  ): %u", currentMessage++); ::gpk::connectionPushData(*client, client->Queue, {(const uint8_t*)messageToSend, strlen(messageToSend)}, false, false	, 10);
				//
				//sprintf_s(messageToSend, "Message arrived(true, true	) x: %u", currentMessage++); ::gpk::connectionPushData(*client, client->Queue, {(const uint8_t*)messageToSend, strlen(messageToSend)}, true, true	, 10);
				//sprintf_s(messageToSend, "Message arrived(false, true	) x: %u", currentMessage++); ::gpk::connectionPushData(*client, client->Queue, {(const uint8_t*)messageToSend, strlen(messageToSend)}, false, true	, 10);
				//sprintf_s(messageToSend, "Message arrived(true, false	) x: %u", currentMessage++); ::gpk::connectionPushData(*client, client->Queue, {(const uint8_t*)messageToSend, strlen(messageToSend)}, true, false	, 10);
				//sprintf_s(messageToSend, "Message arrived(false, false	) x: %u", currentMessage++); ::gpk::connectionPushData(*client, client->Queue, {(const uint8_t*)messageToSend, strlen(messageToSend)} false, false, 10);
			}
		}
	}
	app.LobbyServer.MessagesToProcess.clear();

	//timer.Frame();
	//warning_printf("Update time: %f.", (float)timer.LastTimeSeconds);
	return 0;
}

::gpk::error_t			draw		(::gme::SApplication & app)						{
	::gpk::STimer					timer;
	::gpk::pobj<::gpk::rtbgra8d32>	target;
	target.create();
	target->resize(app.Framework.RootWindow.Size, {0xFF, 0x40, 0x7F, 0xFF}, (::gpk::u2_t)-1);
	{
		::std::lock_guard				lock				(app.LockGUI);
		::gpk::guiDraw(*app.Framework.GUI, target->Color.View);
	}
	{
		::std::lock_guard				lock				(app.LockRender);
		app.Offscreen				= target;
	}
	//timer.Frame();
	//warning_printf("Draw time: %f.", (float)timer.LastTimeSeconds);
	return 0;
}
