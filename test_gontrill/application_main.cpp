// Tip: Best viewed with zoom level at 81%.
// Tip: Hold Left ALT + SHIFT while tapping or holding the arrow keys in order to select multiple columns and write on them at once.
//		Also useful for copy & paste operations in which you need to copy a bunch of variable or function names and you can't afford the time of copying them one by one.
#include "application.h"

#include "gpk_bitmap_target.h"
#include "gpk_grid_scale.h"
#include "gpk_grid_copy.h"
#include "gpk_view_bit.h"
#include "gpk_gui_text.h"
#include "gpk_png.h"
#include "gpk_json_expression.h"
#include "gpk_file.h"
#include "gpk_path.h"

#include "gpk_app_impl.h"

GPK_DEFINE_APPLICATION_ENTRY_POINT(::SApplication, "Gontrill v0.1");

static ::SApplication::TParticleSystem::TIntegrator::TParticle			particleDefinitions	[::PARTICLE_TYPE_COUNT]	= {};

static				void												setupParticles								()																				{
	particleDefinitions	[::PARTICLE_TYPE_PROJECTILE		].Position				=
	particleDefinitions	[::PARTICLE_TYPE_SHIP_THRUST	].Position				=
	particleDefinitions	[::PARTICLE_TYPE_STAR			].Position				= {};

	particleDefinitions	[::PARTICLE_TYPE_PROJECTILE		].SetMass				(1);
	particleDefinitions	[::PARTICLE_TYPE_SHIP_THRUST	].SetMass				(1);
	particleDefinitions	[::PARTICLE_TYPE_STAR			].SetMass				(1);

	particleDefinitions	[::PARTICLE_TYPE_PROJECTILE		].Damping				= 1.0f;
	particleDefinitions	[::PARTICLE_TYPE_SHIP_THRUST	].Damping				= 0.80f;
	particleDefinitions	[::PARTICLE_TYPE_STAR			].Damping				= 1.0f;

	particleDefinitions	[::PARTICLE_TYPE_PROJECTILE		].Forces.Velocity		= {};
	particleDefinitions	[::PARTICLE_TYPE_SHIP_THRUST	].Forces.Velocity		= {};
	particleDefinitions	[::PARTICLE_TYPE_STAR			].Forces.Velocity		= {};
}

					::SApplication										* g_ApplicationInstance						= 0;

static				::gpk::error_t										updateSizeDependentResources				(::SApplication& app)											{
	//stacxpr	const ::gpk::n2u32										GAME_SCREEN_SIZE							= {640, 360};
	::gpk::updateSizeDependentTarget(app.Framework.RootWindow.BackBuffer->Color, app.Framework.RootWindow.Size);
	::gpk::updateSizeDependentTarget(app.Framework.RootWindow.BackBuffer->DepthStencil, app.Framework.RootWindow.Size);
	return 0;
}

// --- Cleanup application resources.
::gpk::error_t			cleanup		(::SApplication& app)											{

	app;
	g_ApplicationInstance													= 0;
	return 0;
}

static				::gpk::error_t										setupSprite									(::gpk::img<::gpk::bgra> & textureToProcess, ::gpk::img<::gpk::bgra>& processed, ::gpk::n2<::gpk::s2_t>& textureCenter, const ::gpk::view_const_string& filename)	{
	gpk_necall(::gpk::pngFileLoad(filename, textureToProcess), "%s", "Failed to load sprite image.");
	textureCenter															= (textureToProcess.View.metrics() / 2).Cast<::gpk::s2_t>();
	processed.View															= textureToProcess.View;
	return 0;
}

static				::gpk::error_t										setupSprites								(::SApplication& app)											{
	::gpk::view_const_string												pathPNGSuite									= {};
	{
		const ::gpk::SJSONReader												& jsonReader									= app.Framework.JSONConfig.Reader;
		gpk_necall(::gpk::jsonExpressionResolve(::gpk::vcs{"assets.images.path"}, jsonReader, 0, pathPNGSuite), "Failed to get path of image files! Last contents found: %s.", pathPNGSuite.begin());
		info_printf("Path to PNG test files: %s.", ::gpk::toString(pathPNGSuite).begin());
		::gpk::view_const_string												fileNamePNG										= {};
		const ::gpk::s2_t															indexJSONNodeArrayPNGFileNames					= ::gpk::jsonExpressionResolve(::gpk::vcs{"application.test_gontrill.images"}, jsonReader, 0, fileNamePNG);
		const ::gpk::u2_t															countFilesToLoad								= (::gpk::u2_t)::gpk::jsonArraySize(*jsonReader.Tree[indexJSONNodeArrayPNGFileNames]);
		::gpk::SPNGData															pngDataCacheForFasterLoad;
		::gpk::apod<::gpk::sc_t>												fullPathPNG										= {};
		::gpk::sc_t																	subscriptExpression	[64]						= {};
		for(::gpk::u2_t iFile = 0; iFile < ::gpk::min(countFilesToLoad, (::gpk::u2_t)GAME_TEXTURE_COUNT); ++iFile) {
			const ::gpk::u2_t															lenExpression									= sprintf_s(subscriptExpression, "['%u']", iFile);	//application.test_gontrill.images[%u]
			::gpk::jsonExpressionResolve({subscriptExpression, lenExpression}, jsonReader, indexJSONNodeArrayPNGFileNames, fileNamePNG);
			fullPathPNG.clear();
			::gpk::pathNameCompose(pathPNGSuite, fileNamePNG, fullPathPNG);
			::setupSprite(app.Original[iFile], app.Processed[iFile], app.TextureCenters[iFile], {fullPathPNG.begin(), fullPathPNG.size()});
		}
	}

	const ::gpk::g8bgra									& fontAtlas									= app.Processed[GAME_TEXTURE_FONT_ATLAS].View;
	const ::gpk::n2<::gpk::u2_t>												& textureFontMetrics						= fontAtlas.metrics();
	app.TextureFontMonochrome.resize(textureFontMetrics);
	for(::gpk::u2_t y = 0, yMax = textureFontMetrics.y; y < yMax; ++y)
	for(::gpk::u2_t x = 0, xMax = textureFontMetrics.x; x < xMax; ++x) {
		const ::gpk::bgra														& pixelToTest								= fontAtlas[y][x];
		app.TextureFontMonochrome.View[y * textureFontMetrics.x + x]
		=	0 != pixelToTest.r
		||	0 != pixelToTest.g
		||	0 != pixelToTest.b
		;
	}
	app.StuffToDraw.TexturesPowerup0.push_back(app.Processed[GAME_TEXTURE_POWCORESQUARE		].View);
	app.StuffToDraw.TexturesPowerup0.push_back(app.Processed[GAME_TEXTURE_POWICON			].View);
	app.StuffToDraw.TexturesPowerup1.push_back(app.Processed[GAME_TEXTURE_POWCOREDIAGONAL	].View);
	app.StuffToDraw.TexturesPowerup1.push_back(app.Processed[GAME_TEXTURE_POWICON			].View);
	return 0;
}

::gpk::error_t			setup		(::SApplication& app)											{
	//_CrtSetBreakAlloc(120);
	g_ApplicationInstance													= &app;
	::gpk::SFramework				& framework									= app.Framework;
	framework.RootWindow.Size												= {1280, 720};
	es_if(errored(::gpk::mainWindowCreate(framework.RootWindow, framework.RuntimeValues.PlatformDetail, framework.RootWindow.Input)));
	::setupParticles();
	ree_if	(errored(::updateSizeDependentResources	(app)), "Cannot update offscreen and textures and this could cause an invalid memory access later on.");
	ree_if	(errored(::setupSprites					(app)), "Cannot update offscreen and textures and this could cause an invalid memory access later on.");
	::gpk::g8bgra											& fontAtlasView								= app.Processed[GAME_TEXTURE_FONT_ATLAS].View;
	const ::gpk::n2<::gpk::u2_t>													& fontAtlasMetrics							= fontAtlasView.metrics();
	for(::gpk::u2_t y = 0, yMax = fontAtlasMetrics.y; y < yMax; ++y)
	for(::gpk::u2_t x = 0, xMax = fontAtlasMetrics.x; x < xMax; ++x) {
		::gpk::bgra															& curTexel									= fontAtlasView[y][x];
		if(curTexel.r == 0x00 && curTexel.g == 0x00 && curTexel.b == 0x00)
			curTexel																= {0xFF, 0x00, 0xFF, 0xFF};
	}

	::gpk::n2<::gpk::u2_t>															metricsScreen								= framework.RootWindow.BackBuffer->Color.View.metrics();
	::SGame																		& gameInstance								= app.Game;
	for(::gpk::u2_t iShip = 0, shipCount = app.Game.ShipsPlaying; iShip < shipCount; ++iShip) {
		gameInstance.Ships.Alive		[iShip]									= 1;
		gameInstance.Ships.Position		[iShip]									= metricsScreen.Cast<::gpk::f2_t>() / 4 + ::gpk::n2<::gpk::f2_t>{0, (::gpk::f2_t)iShip * 64};
		gameInstance.Ships.Weapon		[iShip]									= {(::gpk::s2_t)iShip};
		gameInstance.Ships.Health		[iShip].Health							= 5000;
		gameInstance.Ships.Health		[iShip].Shield							= 5000;
		gameInstance.PositionCrosshair	[iShip]									= gameInstance.Ships.Position[iShip] + ::gpk::n2<::gpk::f2_t>{96, };
		gameInstance.Powerups.Alive		[iShip]									= 1;
		gameInstance.Powerups.Position	[iShip]									= metricsScreen.Cast<::gpk::f2_t>() / 4 * 3 + ::gpk::n2<::gpk::f2_t>{0, (::gpk::f2_t)iShip * 64};
		gameInstance.Powerups.Family	[iShip]									= (POWERUP_FAMILY)iShip;
		if(gameInstance.Powerups.Family	[iShip] == POWERUP_FAMILY_WEAPON)
			gameInstance.Powerups.Type		[iShip].TypeWeapon						= (WEAPON_TYPE)(rand() % WEAPON_TYPE_COUNT);
		else
			gameInstance.Powerups.Type		[iShip].TypeHealth						= (HEALTH_TYPE)(rand() % 2);
		++gameInstance.CountPowerups;
	}
	//gameInstance.PositionPowerup											= framework.Offscreen.View.metrics().Cast<float>() / 4U * 3U;
	app.PSOffsetFromShipCenter								= {-app.TextureCenters[GAME_TEXTURE_SHIP0].x};
	return 0;
}

::gpk::error_t							drawBackground								(::gpk::g8bgra target, ::SApplication & app);
::gpk::error_t							drawShots									(::gpk::g8bgra target, ::SApplication & app);
::gpk::error_t							drawThrust									(::gpk::g8bgra target, ::SApplication & app);
::gpk::error_t							drawPowerups								(::gpk::g8bgra target, ::SApplication & app);
::gpk::error_t							drawShips									(::gpk::g8bgra target, ::SApplication & app);
::gpk::error_t							drawCrosshair								(::gpk::g8bgra target, ::SApplication & app);
::gpk::error_t							drawCollisions								(::gpk::g8bgra target, ::SApplication & app);
::gpk::error_t			draw		(::SApplication & app)											{
	::gpk::g8bgra						target										= app.Framework.RootWindow.BackBuffer->Color;
	es_if(errored(::drawBackground	(target, app)));	// --- Draw stars
	es_if(errored(::drawPowerups	(target, app)));	// --- Draw powerups
	es_if(errored(::drawShips		(target, app)));	// --- Draw ship
	es_if(errored(::drawCrosshair	(target, app)));	// --- Draw crosshair
	es_if(errored(::drawThrust		(target, app)));	// --- Draw propulsion engine
	es_if(errored(::drawShots		(target, app)));	// --- Draw lasers
	es_if(errored(::drawCollisions	(target, app)));	// --- Draw debris particles

	stacxpr	const ::gpk::n2u0_t					sizeCharCell								= {9, 16};
	::gpk::u1_t									lineOffset									= 0;
	static	const ::gpk::vcs					textLine0									= "W: Up, S: Down, A: Left, D: Right";
	static	const ::gpk::vcs					textLine1									= "T: Shoot. Y: Thrust. U: Handbrake.";
	static	const ::gpk::vcs					textLine2									= "Press ESC to exit or P to (un)pause.";
	::gpk::SFramework				& framework									= app.Framework;
	::gpk::g8bgra						& fontAtlasView								= app.Processed[GAME_TEXTURE_FONT_ATLAS].View;
	const ::gpk::n2u1_t							& offscreenMetrics							= target.metrics().Cast<::gpk::u1_t>();
	::gpk::textLineDrawAlignedFixedSizeLit(target, app.TextureFontMonochrome.View, fontAtlasView.metrics(), lineOffset++, offscreenMetrics, sizeCharCell, textLine0, ::gpk::bgra{0, app.Framework.FrameInfo.FrameMeter.FrameNumber % 0xFF, 0xFFU, 0xFFU});
	::gpk::textLineDrawAlignedFixedSizeLit(target, app.TextureFontMonochrome.View, fontAtlasView.metrics(), lineOffset++, offscreenMetrics, sizeCharCell, textLine1, ::gpk::bgra{app.Framework.FrameInfo.FrameMeter.FrameNumber % 0xFFU, 0xFFU, 0, 0xFFU});
	::gpk::textLineDrawAlignedFixedSize(target, fontAtlasView, lineOffset = offscreenMetrics.y / 16 - 1, offscreenMetrics, sizeCharCell, textLine2);
	::gpk::textLineDrawAlignedFixedSizeLit(target, app.TextureFontMonochrome.View, fontAtlasView.metrics(), --lineOffset, offscreenMetrics, sizeCharCell, weaponProperties[app.Game.Ships.Weapon[0].IndexProperties].Name, ::gpk::bgra{app.Framework.FrameInfo.FrameMeter.FrameNumber % 0xFFU, 0xFFU, 0, 0xFFU});
	if(app.Debugging) {
		::gpk::STimer							& timer										= framework.Timer;
		::gpk::sc_t									buffer		[512]							= {};
		::gpk::s2_t									lineLen										= sprintf_s(buffer, "[%u x %u]. Projecitle fx count: %u. Thrust fx count: %u."
			, offscreenMetrics.x, offscreenMetrics.y
			, app.ParticleSystemProjectiles	.Instances.size()
			, app.ParticleSystemThrust		.Instances.size()
			);
		::gpk::textLineDrawAlignedFixedSize(target, fontAtlasView, --lineOffset, offscreenMetrics, sizeCharCell, {buffer, (::gpk::u2_t)lineLen});
		lineLen								= sprintf_s(buffer, "Stars fx count: %u. Debris fx count: %u. Projectiles fx count: %u."
			, app.ParticleSystemStars		.Instances.size()
			, app.ParticleSystemDebris		.Instances.size()
			, app.ParticleSystemProjectiles	.Instances.size()
			);
		::gpk::textLineDrawAlignedFixedSize(target, fontAtlasView, --lineOffset, offscreenMetrics, sizeCharCell, {buffer, (::gpk::u2_t)lineLen});
		lineLen								= sprintf_s(buffer, "Enemy count: %u. Projectile count: %u. Powerup count: %u."
			, app.Game.CountEnemies
			, app.Game.CountProjectiles
			, app.Game.CountPowerups
			);
		::gpk::textLineDrawAlignedFixedSize(target, fontAtlasView, --lineOffset, offscreenMetrics, sizeCharCell, {buffer, (::gpk::u2_t)lineLen});
		lineLen																	= sprintf_s(buffer, "FPS: %g. Last frame seconds: %g.", 1 / timer.LastTimeSeconds, timer.LastTimeSeconds);
		::gpk::textLineDrawAlignedFixedSize(target, fontAtlasView, --lineOffset, offscreenMetrics, sizeCharCell, {buffer, (::gpk::u2_t)lineLen});
	}
	return 0;
}

::gpk::error_t				removeDeadStuff	(::SApplication & app);
::gpk::error_t				updateInput		(::SApplication & app);
::gpk::error_t				updateShots		(::SApplication & app, const ::gpk::v1<::SApplication::TParticleSystem::TIntegrator::TParticle> & particleDefinitions);
::gpk::error_t				updateSpawn		(::SApplication & app, const ::gpk::v1<::SApplication::TParticleSystem::TIntegrator::TParticle> & particleDefinitions);
::gpk::error_t				updateShips		(::SApplication & app);
::gpk::error_t				updateEnemies	(::SApplication & app);
::gpk::error_t				updateParticles	(::SApplication & app);
::gpk::error_t				updateGUI		(::SApplication & app);
::gpk::error_t			update			(::SApplication & app, ::gpk::b8_t systemRequestedExit)					{
	retval_ginfo_if(1, systemRequestedExit, "Exiting because the runtime asked for close. We could also ignore this value and just continue execution if we don't want to exit.");
	::gpk::SFramework				& framework		= app.Framework;
	::gpk::error_t					frameworkResult	= ::gpk::updateFramework(framework);
	rees_if(errored(frameworkResult));
	rvis_if(::gpk::APPLICATION_STATE_EXIT, ::gpk::APPLICATION_STATE_EXIT == frameworkResult);

	ree_if(errored(::updateSizeDependentResources(app)), "Cannot update offscreen and textures and this could cause an invalid memory access later on.");
	es_if(errored(::updateInput(app)));
	if(app.Paused)
		return 0;

	// update background
	const ::gpk::f2_t						windDirection	= ::gpk::f2_t(sin(framework.FrameInfo.Seconds.Total / 10.0) * .5 + .5);
	app.ColorBackground.g		= (::gpk::u0_t)(windDirection * (app.ColorBackground.b / 3.0));
	app.ColorBackground.r		= (::gpk::u0_t)(windDirection * (app.ColorBackground.b / 3.0));

	es_if(errored(::removeDeadStuff	(app)));
	es_if(errored(::updateParticles	(app)));
	es_if(errored(::updateSpawn		(app, particleDefinitions)));
	es_if(errored(::updateShips		(app)));
	es_if(errored(::updateEnemies	(app)));
	es_if(errored(::updateShots		(app, particleDefinitions)));
	es_if(errored(::updateGUI		(app)));
	return 0;
}
