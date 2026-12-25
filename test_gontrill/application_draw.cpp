// Tip: Best viewed with zoom level at 81%.
// Tip: Hold Left ALT + SHIFT while tapping or holding the arrow keys in order to select multiple columns and write on them at once.
//		Also useful for copy & paste operations in which you need to copy a bunch of variable or function names and you can't afford the time of copying them one by one.
#include "application.h"
#include "gpk_grid_copy.h"
#include "gpk_bitmap_target.h"

#define Y_PLUS -

static	::gpk::error_t						drawShipHealthBar			(::gpk::g8bgra target, ::SApplication & app, const ::gpk::n2f2_t & centerEnemy, const ::gpk::n2<::gpk::s2_t> & halfMetrics, ::gpk::u2_t health, ::gpk::s2_t yOffset, const ::gpk::bgra & finalColor)											{
	::gpk::line2<::gpk::s2_t>							healthBar					= {};
	healthBar.A 								= {(::gpk::s2_t)(centerEnemy.x  + .5f - halfMetrics.x), (::gpk::s2_t)(centerEnemy.y Y_PLUS yOffset)};
	healthBar.B									= healthBar.A; //{(int32_t)(centerEnemy.x  + .5f + halfMetrics.x), (int32_t)(centerEnemy.y + yOffset)};
	healthBar.B.x								+= halfMetrics.x * 2;
	::gpk::f3_t											enemyHealthProportion		= health / 5000.0;
	healthBar.B.x								= ::gpk::interpolate_linear(healthBar.A.x, healthBar.B.x, enemyHealthProportion);
	app.CacheLinePoints.clear();
	::gpk::drawLine(target.metrics().Cast<::gpk::u1_t>(), healthBar, app.CacheLinePoints);
	for(::gpk::u2_t iLinePoint = 0, pointCount = app.CacheLinePoints.size(); iLinePoint < pointCount; ++iLinePoint) {
		const ::gpk::n2f2_t								& pointToDraw								= app.CacheLinePoints[iLinePoint].Cast<::gpk::f2_t>();
		::gpk::drawPixelLight(target, pointToDraw, finalColor, .2f, 1.5f);
	}
	return 0;
}
//
::gpk::error_t								drawShips								(::gpk::g8bgra target, ::SApplication & app)											{
	::SGame											& gameInstance							= app.Game;
	::gpk::SFramework				& framework								= app.Framework;
	::gpk::g8bgra				& viewOffscreen							= framework.RootWindow.BackBuffer->Color.View;
	// ---- Draw enemy ships
	const ::gpk::g8bgra		& enemyView								= app.Processed[GAME_TEXTURE_ENEMY].View;
	::gpk::sc_t											indexPositionsX[]						= {0, 1, 2, 3, 2, 1, 0, -1, -2, -3, -2, -1};
	const ::gpk::n2<::gpk::s2_t>						halfMetricsEnemy						= (enemyView.metrics() / 2).Cast<::gpk::s2_t>();
	::gpk::s2_t											halfMetricsEnemy2y						= halfMetricsEnemy.y;
	// ---- Draw ghosts.
	for(::gpk::u2_t iEnemy = 0, enemyCount = gameInstance.Enemies.Alive.size(); iEnemy < enemyCount; ++iEnemy) {
		if(0 == gameInstance.Enemies.Alive[iEnemy])
			continue;
		stacxpr ::gpk::n2f2_t						reference								= {1, 0};
		::gpk::n2f2_t										vector;
		static ::gpk::f3_t									beaconTimer								= 0;
		beaconTimer									+= framework.FrameInfo.Seconds.LastFrame * 8;
		::gpk::s2_t											selectedPos								= ((::gpk::s2_t)beaconTimer % ::gpk::size(indexPositionsX));
		for(::gpk::u2_t iGhost = 0; iGhost < 5; ++iGhost) {
			vector										= reference * (64 * sin(framework.FrameInfo.Seconds.Total));
			vector.Rotate(::gpk::math_2pi / 5 * iGhost + gameInstance.Enemies.TimeLived[iEnemy]);
			::gpk::n2<::gpk::s2_t>								dstOffset								= (gameInstance.Enemies.Position[iEnemy] + vector).Cast<::gpk::s2_t>() - app.TextureCenters[GAME_TEXTURE_ENEMY];
			//if constexpr((Y_PLUS 1) == -1)
			//	dstOffset.y *= -1;
			es_if(errored(::gpk::grid_copy_alpha(viewOffscreen, enemyView, dstOffset, {0xFF, 0, 0xFF, 0xFF})));
			{ // Draw ghost light
				::gpk::n2f2_t										centerPowerup							= gameInstance.Enemies.Position[iEnemy] + vector;
				::gpk::n2f2_t										lightCrosshair							= centerPowerup + ::gpk::n2f2_t{(::gpk::f2_t)indexPositionsX[selectedPos], 0.0f};
				::gpk::drawPixelLight(viewOffscreen, lightCrosshair.Cast<::gpk::f2_t>(), ::gpk::bgra(::gpk::YELLOW), .2f, 3.0f);
			}
		}
	}
	// --- Draw enemy ships.
	for(::gpk::u2_t iEnemy = 0, enemyCount = gameInstance.Enemies.Alive.size(); iEnemy < enemyCount; ++iEnemy) {
		if(0 == gameInstance.Enemies.Alive[iEnemy])
			continue;
		const ::gpk::n2f2_t								& centerEnemy								= gameInstance.Enemies.Position[iEnemy];
		const ::SHealthPoints							& enemyHealth								= gameInstance.Enemies.Health[iEnemy];
		es_if(errored(::gpk::grid_copy_alpha(viewOffscreen, enemyView, centerEnemy.Cast<::gpk::s2_t>() - app.TextureCenters[GAME_TEXTURE_ENEMY], {0xFF, 0, 0xFF, 0xFF})));
		::drawShipHealthBar(target, app, centerEnemy, halfMetricsEnemy, enemyHealth.Health, (::gpk::s2_t)(halfMetricsEnemy2y	), ::gpk::GREEN);
		::drawShipHealthBar(target, app, centerEnemy, halfMetricsEnemy, enemyHealth.Shield, (::gpk::s2_t)(halfMetricsEnemy2y - 2), ::gpk::CYAN );
	}
	// --- Draw player ships.
	for(::gpk::u2_t iShip = 0, shipCount = gameInstance.ShipsPlaying; iShip < shipCount; ++iShip) {
		if(0 == gameInstance.Ships.Alive[iShip])
			continue;
		const ::gpk::g8bgra											& shipView									= app.Processed[GAME_TEXTURE_SHIP0 + iShip].View;
		const ::gpk::n2f2_t														& centerShip								= gameInstance.Ships.Position	[iShip];
		const ::SHealthPoints														& enemyHealth								= gameInstance.Ships.Health	[iShip];
		::gpk::n2<::gpk::s2_t>														halfMetricsShip								= (shipView.metrics() / 2).Cast<::gpk::s2_t>();
		::gpk::s2_t																		halfMetricsShip2y							= halfMetricsShip.y;
		::gpk::n2<::gpk::s2_t>														dstOffset									= gameInstance.Ships.Position[iShip].Cast<::gpk::s2_t>() - app.TextureCenters[GAME_TEXTURE_SHIP0 + iShip];
		es_if(errored(::gpk::grid_copy_alpha(viewOffscreen, shipView, dstOffset, {0xFF, 0, 0xFF, 0xFF})));
		::drawShipHealthBar(target, app, centerShip, halfMetricsShip, enemyHealth.Health, (::gpk::s2_t)(halfMetricsShip2y		), ::gpk::GREEN);
		::drawShipHealthBar(target, app, centerShip, halfMetricsShip, enemyHealth.Shield, (::gpk::s2_t)(halfMetricsShip2y - 2	), ::gpk::CYAN );
	}
	// --- Draw enemy ship lights.
	for(::gpk::u2_t iEnemy = 0, enemyCount = gameInstance.Enemies.Alive.size(); iEnemy < enemyCount; ++iEnemy) {
		if(0 == gameInstance.Enemies.Alive[iEnemy])
			continue;
		const ::gpk::n2f2_t													& centerEnemy								= gameInstance.Enemies.Position[iEnemy];
		static ::gpk::f3_t																beaconTimer									= 0;
		beaconTimer																+= framework.FrameInfo.Seconds.LastFrame * 8;
		::gpk::s2_t																		selectedPos									= ((::gpk::s2_t)beaconTimer % ::gpk::size(indexPositionsX));
		::gpk::n2f2_t														lightCrosshair								= centerEnemy + ::gpk::n2f2_t{(::gpk::f2_t)indexPositionsX[selectedPos], 0.0f};
		::gpk::drawPixelLight(viewOffscreen, lightCrosshair.Cast<::gpk::f2_t>(), ::gpk::bgra(::gpk::RED), .2f, 3.0f);
	}
	return 0;
}

					::gpk::error_t										drawCollisions								(::gpk::g8bgra target, ::SApplication& app)											{	// --- This function will draw some coloured symbols in each cell of the ASCII screen.
	for(::gpk::u2_t iRay = 0, rayCount = app.StuffToDraw.CollisionPoints.size(); iRay < rayCount; ++iRay) {
		const ::gpk::n2f2_t													& pointToDraw									= app.StuffToDraw.CollisionPoints[iRay];
		::gpk::drawPixelLight(target, pointToDraw, ::gpk::bgra(::gpk::ORANGE), .15f, 3.0f);
	}
	for(::gpk::u2_t iRay = 0, rayCount = app.StuffToDraw.Debris.size(); iRay < rayCount; ++iRay) {
		const ::SParticleToDraw														& particleToDraw								= app.StuffToDraw.Debris[iRay];
		const ::gpk::n2f2_t													& pointToDraw									= particleToDraw.Position.Cast<::gpk::f2_t>();
		if(app.ParticleSystemDebris.Instances[particleToDraw.IndexParticleInstance].Binding.Lit) {
			::gpk::bgra															finalColor
				= (0 == (particleToDraw.IndexParticlePhysics % 3)) ? ::gpk::bgra(::gpk::YELLOW)
				: (0 == (particleToDraw.IndexParticlePhysics % 2)) ? ::gpk::bgra(::gpk::RED)
				: ::gpk::bgra(::gpk::ORANGE)
				;
			finalColor																*= 1.0f - (particleToDraw.TimeLived);
			::gpk::drawPixelLight(target, pointToDraw, finalColor, .15f, ::gpk::max(0.0f, 1.0f - (particleToDraw.TimeLived)) * 4.0f);
		}
	}
	return 0;
}

static	const ::gpk::astatic<::gpk::bgra, WEAPON_TYPE_COUNT>	weaponTypeColorPalette			=
	{ ::gpk::bgra{::gpk::WHITE			} // WEAPON_TYPE_ARROW
	, ::gpk::bgra{::gpk::LIGHTGRAY		} // WEAPON_TYPE_BULLET
	, ::gpk::bgra{::gpk::RED			} // WEAPON_TYPE_LASER
	, ::gpk::bgra{::gpk::LIGHTCYAN		} // WEAPON_TYPE_PLASMA
	, ::gpk::bgra{::gpk::LIGHTCYAN		} // WEAPON_TYPE_BUBBLE
	, ::gpk::bgra{::gpk::LIGHTYELLOW	} // WEAPON_TYPE_SPARK
	, ::gpk::bgra{::gpk::LIGHTGREEN 	} // WEAPON_TYPE_POISON
	, ::gpk::bgra{::gpk::RED			} // WEAPON_TYPE_FIRE
	, ::gpk::bgra{::gpk::GRAY			} // WEAPON_TYPE_ROCK
	, ::gpk::bgra{::gpk::WHITE			} // WEAPON_TYPE_GRAVITY
	};

::gpk::error_t										drawShots									(::gpk::g8bgra target, ::SApplication & app)											{	// --- This function will draw some coloured symbols in each cell of the ASCII screen.
	for(::gpk::u2_t iRay = 0, rayCount = app.StuffToDraw.ProjectilePaths.size(); iRay < rayCount; ++iRay) {
		const ::SLaserToDraw														& laserToDraw								= app.StuffToDraw.ProjectilePaths[iRay];
		app.CacheLinePoints.clear();
		::gpk::drawLine(target.metrics().Cast<::gpk::u1_t>(), laserToDraw.Segment, app.CacheLinePoints);
		const ::gpk::SParticleBinding<::SGameParticle>								& gameParticle								= app.ParticleSystemProjectiles.Instances[laserToDraw.IndexParticleInstance];
		const ::gpk::f2_t																	lightRange									= (gameParticle.Binding.TypePlayer == PLAYER_TYPE_PLAYER) ? 3.0f : 2.5f;
		const ::gpk::f2_t																	lightValue									= (gameParticle.Binding.TypePlayer == PLAYER_TYPE_PLAYER) ? .15f : 1.0f;
		const ::gpk::bgra														finalColor									= weaponTypeColorPalette[gameParticle.Binding.TypeWeapon];

		if(0 == app.CacheLinePoints.size()) {
			const ::gpk::n2f2_t													& pointToDraw								= app.StuffToDraw.ProjectilePaths[iRay].Segment.A;
			::gpk::drawPixelLight(target, pointToDraw, finalColor, lightValue, lightRange);
		}
		else
			for(::gpk::u2_t iLinePoint = 0, pointCount = app.CacheLinePoints.size(); iLinePoint < pointCount; ++iLinePoint) {
				const ::gpk::n2f2_t													& pointToDraw								= app.CacheLinePoints[iLinePoint].Cast<::gpk::f2_t>();
				::gpk::drawPixelLight(target, pointToDraw, finalColor, lightValue, lightRange);
			}
	}
	return 0;
}
					::gpk::error_t										drawBackground								(::gpk::g8bgra target, ::SApplication& app)											{	// --- This function will draw some coloured symbols in each cell of the ASCII screen.
	::gpk::drawRectangle(target, app.ColorBackground, ::gpk::rect2<::gpk::u2_t>{{}, target.metrics()});
	for(::gpk::u2_t iRay = 0, rayCount = app.StuffToDraw.Stars.size(); iRay < rayCount; ++iRay) {
		::SParticleToDraw															& starToDraw								= app.StuffToDraw.Stars[iRay];
		if(false == app.ParticleSystemStars.Instances[starToDraw.IndexParticleInstance].Binding.Lit)
			continue;
		::gpk::n2<::gpk::s2_t>														& particlePosition							= starToDraw.Position;
		target[(::gpk::u2_t)particlePosition.y][(::gpk::u2_t)particlePosition.x]
			= (0 == (starToDraw.IndexParticlePhysics % 7))	? ::gpk::DARKYELLOW	/ 2.0f
			: (0 == (starToDraw.IndexParticlePhysics % 6))	? ::gpk::GRAY
			: (0 == (starToDraw.IndexParticlePhysics % 5))	? ::gpk::WHITE
			: (0 == (starToDraw.IndexParticlePhysics % 4))	? ::gpk::DARKGRAY
			: (0 == (starToDraw.IndexParticlePhysics % 3))	? ::gpk::GRAY
			: (0 == (starToDraw.IndexParticlePhysics % 2))	? ::gpk::WHITE
			: ::gpk::DARKGRAY
			;
		::gpk::f2_t																		maxFactor	= .5f;
		::gpk::f2_t																		range		= 3.f;
		maxFactor																= (rand() % 3 + 1) * 0.10f;
		range																	= starToDraw.IndexParticlePhysics % 3 + 1.0f;
		::gpk::drawPixelLight(target, particlePosition.Cast<::gpk::f2_t>(), target[(::gpk::u2_t)particlePosition.y][(::gpk::u2_t)particlePosition.x], maxFactor, range);
	}
	return 0;
}
					::gpk::error_t										drawThrust								(::gpk::g8bgra target, ::SApplication& app)											{	// --- This function will draw some coloured symbols in each cell of the ASCII screen.
	::SGame																		& gameInstance								= app.Game;
	for(::gpk::u2_t iThrust = 0, particleCount = (::gpk::u2_t)app.StuffToDraw.Thrust.size(); iThrust < particleCount; ++iThrust) {
		::SParticleToDraw															& thrustToDraw								= app.StuffToDraw.Thrust[iThrust];
		::SApplication::TParticleInstance											& particleInstance							= app.ParticleSystemThrust.Instances[thrustToDraw.IndexParticleInstance];
		if(false == particleInstance.Binding.Lit)
			continue;
		::SShipState																& shipState									= (particleInstance.Binding.TypePlayer == PLAYER_TYPE_PLAYER)
			? gameInstance.Ships	.States[particleInstance.Binding.OwnerIndex]
			: gameInstance.Enemies	.States[particleInstance.Binding.OwnerIndex]
			;
		const ::gpk::s2_t																physicsId									= thrustToDraw.IndexParticlePhysics;
		const ::gpk::n2f2_t													& particlePosition							= app.ParticleSystemThrust.Integrator.Particle[physicsId].Position;
		if(false == ::gpk::in_range(particlePosition, {{}, target.metrics().Cast<::gpk::f2_t>()}))
			continue;
		target[(::gpk::u2_t)particlePosition.y][(::gpk::u2_t)particlePosition.x]
			= (thrustToDraw.TimeLived > .075)		? (shipState.Thrust ? ::gpk::DARKGRAY	: ::gpk::DARKGRAY	)
			: (thrustToDraw.TimeLived > .03 )		? (shipState.Thrust ? ::gpk::GRAY		: ::gpk::GRAY 		)
			: (physicsId % 3)						? (shipState.Thrust ? ::gpk::CYAN		: ::gpk::RED 		)
			: (physicsId % 2)						? (shipState.Thrust ? ::gpk::WHITE		: ::gpk::ORANGE		)
			: ::gpk::YELLOW
			;
		::gpk::f2_t																		maxFactor	= .5f;
		::gpk::f2_t																		range		= 3.f;
		maxFactor																*= (1.0f - ::gpk::min(1.0f, thrustToDraw.TimeLived / 4));
		range																	= physicsId % 2 + (1.0f - ::gpk::min(1.0f, thrustToDraw.TimeLived / 4));
		::gpk::drawPixelLight(target, particlePosition, target[(::gpk::u2_t)particlePosition.y][(::gpk::u2_t)particlePosition.x], maxFactor, range);
	}
	return 0;
}

static	const ::gpk::bgra								powerupFamilyColorPalette []				=
	{ ::gpk::LIGHTYELLOW
	, ::gpk::LIGHTGREEN
	, ::gpk::LIGHTCYAN
	, ::gpk::RED
	};

static	::gpk::error_t										drawPowerup						(::gpk::g8bgra target, POWERUP_FAMILY powFamily, const ::gpk::view<::gpk::g8bgra>& texturePowerup, const ::gpk::n2<::gpk::s2_t>& textureCenterPowerup, const ::gpk::n2f2_t& powPosition, const ::gpk::view<const ::gpk::n2<::gpk::s2_t>>& lightPos, ::gpk::f3_t time)											{	// --- This function will draw some coloured symbols in each cell of the ASCII screen.
	::gpk::n2<::gpk::s2_t>														position									= powPosition.Cast<::gpk::s2_t>();
	for(::gpk::u2_t iTex = 0, textureCount = texturePowerup.size(); iTex < textureCount; ++iTex)
		es_if(errored(::gpk::grid_copy_alpha(target, texturePowerup[iTex], position - textureCenterPowerup, {0xFF, 0, 0xFF, 0xFF})));
	::gpk::n2<::gpk::s2_t>															centerPowerup								= position;
	::gpk::u2_t																	lightIndex									= (::gpk::u2_t)time % (lightPos.size() / 2);
	const ::gpk::n2<::gpk::s2_t>												& selectedLightPos0							= lightPos[lightIndex + 0]
		,																		& selectedLightPos2							= lightPos[lightIndex + 4]
		;
	const ::gpk::bgra														& selectedColor								= powerupFamilyColorPalette[powFamily];
	::gpk::drawPixelLight(target, selectedLightPos0.Cast<::gpk::f2_t>(), selectedColor, .3f, 3.0f);
	::gpk::drawPixelLight(target, selectedLightPos2.Cast<::gpk::f2_t>(), selectedColor, .3f, 3.0f);
	return 0;
}

stacxpr	::gpk::s2_t												PWERUP_HALF_WIDTH							= 6;
stacxpr	const ::gpk::n2<::gpk::s2_t>						squarePowerupLightPositions		[8]			=
	{ ::gpk::n2<::gpk::s2_t>{-PWERUP_HALF_WIDTH    , -PWERUP_HALF_WIDTH - 1}
	, ::gpk::n2<::gpk::s2_t>{-PWERUP_HALF_WIDTH - 1, -PWERUP_HALF_WIDTH}
	, ::gpk::n2<::gpk::s2_t>{-PWERUP_HALF_WIDTH - 1,  PWERUP_HALF_WIDTH - 1}
	, ::gpk::n2<::gpk::s2_t>{-PWERUP_HALF_WIDTH    ,  PWERUP_HALF_WIDTH}
	, ::gpk::n2<::gpk::s2_t>{ PWERUP_HALF_WIDTH - 1,  PWERUP_HALF_WIDTH}
	, ::gpk::n2<::gpk::s2_t>{ PWERUP_HALF_WIDTH    ,  PWERUP_HALF_WIDTH - 1}
	, ::gpk::n2<::gpk::s2_t>{ PWERUP_HALF_WIDTH    , -PWERUP_HALF_WIDTH}
	, ::gpk::n2<::gpk::s2_t>{ PWERUP_HALF_WIDTH - 1, -PWERUP_HALF_WIDTH - 1}
	};

stacxpr	const ::gpk::n2<::gpk::s2_t>						diagonalPowerupLightPositions	[8]			=
	{ ::gpk::n2<::gpk::s2_t>{-1, -PWERUP_HALF_WIDTH - 1}
	, ::gpk::n2<::gpk::s2_t>{ 0, -PWERUP_HALF_WIDTH - 1}
	, ::gpk::n2<::gpk::s2_t>{PWERUP_HALF_WIDTH, -1}
	, ::gpk::n2<::gpk::s2_t>{PWERUP_HALF_WIDTH,  0}
	, ::gpk::n2<::gpk::s2_t>{ 0, PWERUP_HALF_WIDTH}
	, ::gpk::n2<::gpk::s2_t>{-1, PWERUP_HALF_WIDTH}
	, ::gpk::n2<::gpk::s2_t>{-PWERUP_HALF_WIDTH - 1,  0}
	, ::gpk::n2<::gpk::s2_t>{-PWERUP_HALF_WIDTH - 1, -1}
	};

					::gpk::error_t										drawPowerups								(::gpk::g8bgra target, ::SApplication& app)											{	// --- This function will draw some coloured symbols in each cell of the ASCII screen.
	::gpk::SFramework				& framework									= app.Framework;
	static ::gpk::f3_t																timer										= 0;
	timer																	+= framework.FrameInfo.Seconds.LastFrame * 2;
	::SGame																		& gameInstance								= app.Game;

	for(::gpk::u2_t iPow = 0, powCount = gameInstance.Powerups.Alive.size(); iPow < powCount; ++iPow) {
		if(0 == gameInstance.Powerups.Alive[iPow])
			continue;
		POWERUP_FAMILY																powFamily									= gameInstance.Powerups.Family[iPow];
		::gpk::n2<::gpk::s2_t>														position									= gameInstance.Powerups.Position[iPow].Cast<::gpk::s2_t>();
		::gpk::n2<::gpk::s2_t>														lightPos [8]								;
		::gpk::view<::gpk::g8bgra>						texturePowerup								;
		::gpk::n2<::gpk::s2_t>														textureCenterPowerup						;
		if(powFamily == POWERUP_FAMILY_HEALTH || powFamily == POWERUP_FAMILY_BUFF) { // draw square powerup box
			for(::gpk::u2_t i = 0; i < ::gpk::size(lightPos); ++i)
				lightPos[i]																= position + squarePowerupLightPositions[i];
			texturePowerup															= app.StuffToDraw.TexturesPowerup0;
			textureCenterPowerup													= app.TextureCenters[GAME_TEXTURE_POWCORESQUARE];
		}
		else { // draw diagonal powerup box
			for(::gpk::u2_t i = 0; i < ::gpk::size(lightPos); ++i)
				lightPos[i]																= position + diagonalPowerupLightPositions[i];
			texturePowerup															= app.StuffToDraw.TexturesPowerup1;
			textureCenterPowerup													= app.TextureCenters[GAME_TEXTURE_POWCOREDIAGONAL];
		}
		gpk_necall(::drawPowerup(target, powFamily, texturePowerup, textureCenterPowerup, position.Cast<::gpk::f2_t>(), lightPos, timer), "Why would this ever happen?");
	}
	return 0;
}


static				::gpk::error_t										drawCrosshairDiagonal						(::gpk::g8bgra target, ::gpk::f3_t beaconTimer, const ::gpk::n2<::gpk::s2_t>	& centerCrosshair)											{	// --- This function will draw some coloured symbols in each cell of the ASCII screen.
	::gpk::s2_t																		halfWidth									= 10 - ((::gpk::s2_t)beaconTimer % 11);
	::gpk::n2<::gpk::s2_t>															lightCrosshair []							=
		{ centerCrosshair + ::gpk::n2<::gpk::s2_t>{ halfWidth,  halfWidth }
		, centerCrosshair + ::gpk::n2<::gpk::s2_t>{ halfWidth, -halfWidth - 1 }
		, centerCrosshair + ::gpk::n2<::gpk::s2_t>{-halfWidth - 1, -halfWidth - 1 }
		, centerCrosshair + ::gpk::n2<::gpk::s2_t>{-halfWidth - 1,  halfWidth }
		};
	for(::gpk::u2_t iPoint = 0, pointCount = ::gpk::size(lightCrosshair); iPoint < pointCount; ++iPoint) {
		::gpk::n2<::gpk::s2_t>														& pointToTest								= lightCrosshair[iPoint];
		::gpk::drawPixelLight(target, pointToTest.Cast<::gpk::f2_t>(), ::gpk::bgra(::gpk::RED), .2f, 3.0f);
	}
	return 0;
}

static				::gpk::error_t										drawCrosshairAligned						(::gpk::g8bgra target, ::gpk::f3_t beaconTimer, const ::gpk::n2<::gpk::s2_t>	& centerCrosshair)											{	// --- This function will draw some coloured symbols in each cell of the ASCII screen.
	const ::gpk::s2_t																halfWidth									= 10 - ((::gpk::s2_t)beaconTimer % 11);
	const ::gpk::n2<::gpk::s2_t>													lightCrosshair []							=
		{ centerCrosshair + ::gpk::n2<::gpk::s2_t>{-1, -halfWidth - 1}
		, centerCrosshair + ::gpk::n2<::gpk::s2_t>{ 0, -halfWidth - 1}
		, centerCrosshair + ::gpk::n2<::gpk::s2_t>{halfWidth, -1}
		, centerCrosshair + ::gpk::n2<::gpk::s2_t>{halfWidth,  0}
		, centerCrosshair + ::gpk::n2<::gpk::s2_t>{ 0, halfWidth}
		, centerCrosshair + ::gpk::n2<::gpk::s2_t>{-1, halfWidth}
		, centerCrosshair + ::gpk::n2<::gpk::s2_t>{-halfWidth - 1,  0}
		, centerCrosshair + ::gpk::n2<::gpk::s2_t>{-halfWidth - 1, -1}
		};

	for(::gpk::u2_t iPoint = 0, pointCount = ::gpk::size(lightCrosshair); iPoint < pointCount; ++iPoint) {
		const ::gpk::n2<::gpk::s2_t>												& pointToTest								= lightCrosshair[iPoint];
		::gpk::drawPixelLight(target, pointToTest.Cast<::gpk::f2_t>()
			, (0 == (::gpk::s2_t)beaconTimer % 5) ? ::gpk::bgra(::gpk::RED			)
			: (0 == (::gpk::s2_t)beaconTimer % 3) ? ::gpk::bgra(::gpk::LIGHTGREEN		)
			: (0 == (::gpk::s2_t)beaconTimer % 2) ? ::gpk::bgra(::gpk::LIGHTYELLOW	)
			: ::gpk::bgra(::gpk::LIGHTCYAN)
			, .2f, 3.0f
			);
	}
	return 0;
}
					::gpk::error_t										drawCrosshair								(::gpk::g8bgra target, ::SApplication & app)											{	// --- This function will draw some coloured symbols in each cell of the ASCII screen.
	::gpk::SFramework				& framework									= app.Framework;
	static ::gpk::f3_t																beaconTimer									= 0;
	beaconTimer																+= framework.FrameInfo.Seconds.LastFrame * 10;
	::SGame																		& gameInstance								= app.Game;
	for(::gpk::u2_t iShip = 0, shipCount = gameInstance.Ships.Alive.size(); iShip < shipCount; ++iShip) {
		if(0 == gameInstance.Ships.Alive[iShip])
			continue;
		::gpk::n2<::gpk::s2_t>														posXHair									= gameInstance.PositionCrosshair[iShip].Cast<::gpk::s2_t>();
		if(false == gameInstance.Ships.LineOfFire[iShip])
			::drawCrosshairDiagonal(target, beaconTimer, posXHair);
		es_if(errored(::gpk::grid_copy_alpha(framework.RootWindow.BackBuffer->Color.View, app.Processed[GAME_TEXTURE_CROSSHAIR].View, posXHair - app.TextureCenters[GAME_TEXTURE_CROSSHAIR], {0xFF, 0, 0xFF, 0xFF})));
		if(gameInstance.Ships.LineOfFire[iShip])
			::drawCrosshairAligned(target, beaconTimer, posXHair);
	}
	return 0;
}
