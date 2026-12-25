#include "gpk_model.h"
#include "gpk_geometry_lh.h"

#include "gpk_image.h"
#include "gpk_framework.h"

#include "gpk_udp_server.h"

#include "draw.h"

#ifndef CED_DEMO_08_H_23627
#define CED_DEMO_08_H_23627

stct SDrawCache {
	::gpk::apod<::gpk::n2<::gpk::s2_t>>			PixelCoords				= {};
	::gpk::apod<::gpk::tri<::gpk::f2_t>>	PixelVertexWeights		= {};
	::gpk::apod<::gpk::n3f2_t>			LightPointsModel		= {};
	::gpk::apod<::gpk::bgra>				LightColorsModel		= {};
};

stct STextOverlay {
	::gpk::n3f2_t						LightVector0			= {-15, 50, -15};
	::gpk::n3f2_t						CameraTarget			= {0, 0, 0};
	::gpk::n3f2_t						CameraPosition			= {.0001f, 1000.1f, -0.00001f};
	::gpk::n3f2_t						CameraUp				= {0, 0, 1};
	::gpk::SGeometryQuads					GeometryLetters	[256]	= {};
	::gpk::m4<::gpk::f2_t>						MatrixProjection		= {};
	::SDrawCache							DrawCache				= {};

	stxp	::gpk::n3f2_t				ControlTranslation		= {0, 0, 20.0f};
	stxp	::gpk::n2<::gpk::u2_t>				MetricsLetter			= {12, 12};
	stxp	::gpk::n2<::gpk::u2_t>				MetricsMap				= {16, 16};
};

nmsp klib
{
	//----------------------------------------------------------------------------------------------------------------------------------------------
	stct STacticalGame {
		// Game Flags tell us about the				current state of the application.
		::klib::GAME_FLAGS							Flags							= (::klib::GAME_FLAGS)(::klib::GAME_FLAGS_NETWORK_ENABLED | ::klib::GAME_FLAGS_TURN_BUSY);
		::klib::GAME_MODE							Mode							= ::klib::GAME_MODE_CAMPAIGN;	// This is the default because it's the only available mode at the moment
		::klib::SGameState							State							= {::klib::GAME_STATE_MENU_MAIN,};
		::klib::SGameState							PreviousState					= {::klib::GAME_STATE_MENU_MAIN,};

		::klib::SGamePlayer							Players[MAX_PLAYER_TYPES]		= {};

		::klib::STimer								FrameTimer						= {};

		// Tactical board.
		::klib::STacticalInfo						TacticalInfo					= {};

		// Displays.
		::klib::SWeightedDisplay					TacticalDisplay					= {};
		::klib::SWeightedDisplay					GlobalDisplay					= {};

		// Feedback messages.
		::klib::SGameMessages						Messages;
		::gpk::array_pod<::klib::SGameEvent>		Events;

		// For the special effect
		::klib::SEntityTables						EntityTables					= {};

		::std::mutex								PlayerMutex						= {};
		::std::mutex								ServerTimeMutex					= {};
		::gpk::u3_t									ServerTime						= 0;
		::gpk::s3_t										Seed							= 0;

		void										ClearDisplays					()																						{
			TacticalDisplay	.Clear();
			GlobalDisplay	.Clear();
		}

		inln	void								LogAuxStateMessage				()	{ Messages.LogAuxStateMessage	(); }
		inln	void								LogAuxMessage					()	{ Messages.LogAuxMessage		(); }
		inln	void								LogAuxSuccess					()	{ Messages.LogAuxSuccess		(); }
		inln	void								LogAuxError						()	{ Messages.LogAuxError			(); }
		inln	void								LogAuxMiss						()	{ Messages.LogAuxMiss			(); }

		inln	void								LogStateMessage					()	{ Messages.LogStateMessage	(); }
		inln	void								LogMessage						()	{ Messages.LogMessage		(); }
		inln	void								LogSuccess						()	{ Messages.LogSuccess		(); }
		inln	void								LogError						()	{ Messages.LogError			(); }
		inln	void								LogMiss							()	{ Messages.LogMiss			(); }
		inln	void								ClearMessages					()	{ Messages.ClearMessages	(); }
	};	// struct
} // namespace

stct SApplication {
	::gpk::SFramework								Framework;
	::gpk::pobj<::gpk::rt<::gpk::bgra, ::gpk::u2_t>>	Offscreen			= {};

	::gpk::cid_t					IdExit				= -1;

	::std::mutex									LockGUI;
	::std::mutex									LockRender;

	::STextOverlay									TextOverlay			= {};
	::gpk::apobj<::klib::SGame>						Game				= {};

	::gpk::SUDPServer								TacticalServer;

	tydf ::gpk::apobj<::gpk::SUDPMessage>		TClientQueue;
	::gpk::aobj<TClientQueue>						MessagesToProcess;

													SApplication		(::gpk::SRuntimeValues & runtimeValues)	: Framework(runtimeValues)		{}
};

#endif // CED_DEMO_08_H_23627
