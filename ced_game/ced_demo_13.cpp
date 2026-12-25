#include "ced_demo_13.h"
#include "gpk_png.h"
#include "gpk_grid_copy.h"
#include "gpk_raster_lh.h"

#include <time.h>

#define GPK_AVOID_LOCAL_APPLICATION_MODULE_MODEL_EXECUTABLE_RUNTIME
#include "gpk_app_impl.h"

GPK_DEFINE_APPLICATION_ENTRY_POINT(::SApplication, "PNG Test");

::gpk::error_t										cleanup							(::SApplication & app)						{ return ::gpk::mainWindowDestroy(app.Framework.MainDisplay); }
::gpk::error_t										setup							(::SApplication & app)						{
	::gpk::SFramework										& framework						= app.Framework;
	::gpk::SDisplay											& mainWindow					= framework.MainDisplay;
	framework.Input.create();
	mainWindow.Size										= {1280, 720};
	gerror_if(errored(::gpk::mainWindowCreate(mainWindow, framework.RuntimeValues.PlatformDetail, framework.Input)), "Failed to create main window. %s.", "why?!");
	{ // Build the exit button
		::gpk::SGUI												& gui								= *framework.GUI;
		gui.ColorModeDefault								= ::gpk::GUI_COLOR_MODE_3D;
		gui.ThemeDefault									= ::gpk::ASCII_COLOR_DARKGREEN * 16 + 7;
		app.IdExit											= ::gpk::controlCreate(gui);
		::gpk::SControl											& controlExit						= gui.Controls.Controls[app.IdExit];
		controlExit.Area									= {{}, {64, 20}};
		controlExit.Border									= {10, 10, 10, 10};
		controlExit.Margin									= {1, 1, 1, 1};
		controlExit.Align									= ::gpk::ALIGN_BOTTOM_RIGHT;
		::gpk::SControlText										& controlText						= gui.Controls.Text[app.IdExit];
		controlText.Text									= "Exit";
		controlText.Align									= ::gpk::ALIGN_CENTER;
		::gpk::SControlConstraints								& controlConstraints				= gui.Controls.Constraints[app.IdExit];
		controlConstraints.AttachSizeToControl				= {app.IdExit, -1};
		::gpk::controlSetParent(gui, app.IdExit, -1);
	}
	//framework.UseDoubleBuffer							= true;
	srand((::gpk::u2_t)time(0));
	::ssg::solarSystemSetup(app.SolarSystem, framework.MainDisplay.Size);

	const ::gpk::SCoord2<::gpk::u2_t>							metricsMap			= app.TextOverlay.MetricsMap;
	const ::gpk::SCoord2<::gpk::u2_t>							metricsLetter		= app.TextOverlay.MetricsLetter;
	//::gpk::SImage<::gpk::SColorBGRA>						fontImagePre;
	//::gpk::pngFileLoad(::gpk::view_const_string{"../gpk_data/images/dos_8x8_font_white.png"}, fontImagePre);//Codepage_437_24_12x12.png"}, fontImage);
	::gpk::SImage<::gpk::SColorBGRA>						fontImage;
	::gpk::pngFileLoad(::gpk::view_const_string{"../gpk_data/images/Codepage_437_24_12x12.png"}, fontImage);
	//fontImage.resize(::gpk::SCoord2<uint32_t>{app.TextOverlay.MetricsMap}.InPlaceScale(app.TextOverlay.MetricsLetter));
	//for(uint32_t y = 0; y < metricsMap.y; ++y)
	//for(uint32_t x = 0; x < metricsMap.x; ++x) {
	//	::gpk::SRectangle2<uint32_t>											dstRect				= {{x * metricsLetter.x, y * metricsLetter.y}, metricsLetter};
	//	::gpk::SRectangle2<uint32_t>											srcRect				=
	//		{ {x * metricsLetter.x + 1 + x, y * metricsLetter.y + 1 + y}
	//		, metricsLetter
	//		};
	//	//::gpk::grid_copy_ex(fontImage.View, fontImagePre.View, metricsLetter.Cast<int32_t>(), dstRect.Offset.Cast<int32_t>(), srcRect.Offset.Cast<int32_t>());
	//	::gpk::grid_copy(fontImage.View, fontImagePre.View, dstRect.Offset, srcRect);
	//}
	::gpk::view_grid<::gpk::SGeometryQuads>					viewGeometries		= {app.TextOverlay.GeometryLetters, {16, 16}};
	const ::gpk::u2_t											imagePitch			= metricsLetter.x * metricsMap.x;

	::gpk::array_pod<::gpk::STile>							tiles;
	for(::gpk::u2_t y = 0; y < metricsMap.y; ++y)
	for(::gpk::u2_t x = 0; x < metricsMap.x; ++x) {
		tiles.clear();
		const ::gpk::u2_t											asciiCode			= y * app.TextOverlay.MetricsMap.x + x;
		const ::gpk::SCoord2<::gpk::u2_t>							asciiCoords			= {asciiCode %		metricsMap.x, asciiCode / app.TextOverlay.MetricsMap.x};
		const ::gpk::u2_t											offsetPixelCoord	= (asciiCoords.y *	metricsLetter.y) * imagePitch + (asciiCoords.x * app.TextOverlay.MetricsLetter.x);
		::gpk::geometryBuildTileListFromImage({&fontImage.Texels[offsetPixelCoord], app.TextOverlay.MetricsLetter}, tiles, app.TextOverlay.MetricsLetter.x * app.TextOverlay.MetricsMap.x);
		::gpk::geometryBuildGridFromTileList(app.TextOverlay.GeometryLetters[asciiCode], ::gpk::view_grid<::gpk::STile>{tiles.begin(), app.TextOverlay.MetricsLetter}, {}, {1, 12.0f, 1});
	}
	::gpk::SMatrix4<::gpk::f2_t>									& matrixProjection	= app.SolarSystem.Scene.MatrixProjection;
	matrixProjection.FieldOfView(::gpk::math_pi * .25, framework.MainDisplay.Size.x / (::gpk::f3_t)framework.MainDisplay.Size.y, 0.01, 500);
	::gpk::SMatrix4<::gpk::f2_t>									matrixViewport		= {};
	matrixViewport.ViewportLH(framework.MainDisplay.Size);
	matrixProjection									*= matrixViewport;

	return 0;
}

::gpk::s2_t													update				(SApplication & app, ::gpk::b8_t exitSignal)	{
	::gpk::SFramework										& framework			= app.Framework;
	//::gpk::STimer															timer;
	retval_ginfo_if(::gpk::APPLICATION_STATE_EXIT, exitSignal, "%s", "Exit requested by runtime.");
	{
		::gpk::mutex_guard									lock						(app.LockRender);
		app.Framework.MainDisplayOffscreen				= app.Offscreen;
	}
	retval_ginfo_if(::gpk::APPLICATION_STATE_EXIT, ::gpk::APPLICATION_STATE_EXIT == ::gpk::updateFramework(app.Framework), "%s", "Exit requested by framework update.");

	::gpk::SGUI												& gui						= *framework.GUI;
	::gpk::array_pod<::gpk::u2_t>								controlsToProcess			= {};
	::gpk::guiGetProcessableControls(gui, controlsToProcess);
	for(::gpk::u2_t iControl = 0, countControls = controlsToProcess.size(); iControl < countControls; ++iControl) {
		::gpk::u2_t												idControl					= controlsToProcess		[iControl];
		const ::gpk::SControlState								& controlState				= gui.Controls.States	[idControl];
		if(controlState.Execute) {
			info_printf("Executed %u.", idControl);
			if(idControl == (::gpk::u2_t)app.IdExit)
				return 1;
		}
	}
	if(framework.MainDisplay.Resized) {
		::gpk::SMatrix4<::gpk::f2_t>									& matrixProjection	= app.SolarSystem.Scene.MatrixProjection;
		matrixProjection.FieldOfView(::gpk::math_pi * .25, framework.MainDisplay.Size.x / (::gpk::f3_t)framework.MainDisplay.Size.y, 0.01, 500);
		::gpk::SMatrix4<::gpk::f2_t>									matrixViewport		= {};
		matrixViewport.ViewportLH(framework.MainDisplay.Size);
		matrixProjection									*= matrixViewport;

		{
			::std::lock_guard<::std::mutex>							lockUpdate			(app.SolarSystem.LockUpdate);
			::ssg::solarSystemSetupBackgroundImage(app.SolarSystem.BackgroundImage, framework.MainDisplay.Size);
			::ssg::setupStars(app.SolarSystem.Stars, framework.MainDisplay.Size);
		}
	}
	::ssg::solarSystemUpdate(app.SolarSystem, framework.Timer.LastTimeSeconds, framework.MainDisplay.Size);
	Sleep(1);
	return 0;
}

static	::gpk::s2_t											drawPixels
	( ::gpk::view_grid<::gpk::SColorBGRA>				targetPixels
	, const ::gpk::STriangle3	<::gpk::f2_t>					& triangleWorld
	, const ::gpk::SCoord3		<::gpk::f2_t>					& normal
	, const ::gpk::SCoord3		<::gpk::f2_t>					& lightVector
	, const ::gpk::SColorFloat							& texelColor
	, ::gpk::array_pod<::gpk::SCoord2<::gpk::s1_t>>			& pixelCoords
	, ::gpk::array_pod<::gpk::STriangleWeights<::gpk::f2_t>>	& pixelVertexWeights
	, ::gpk::f3_t											timeAnimation
	) {
	::gpk::f3_t													lightFactorDirectional		= normal.Dot(lightVector);
	(void)lightFactorDirectional;
	for(::gpk::u2_t iPixelCoord = 0; iPixelCoord < pixelCoords.size(); ++iPixelCoord) {
		::gpk::SCoord2<::gpk::s1_t>									pixelCoord					= pixelCoords		[iPixelCoord];
		const ::gpk::STriangleWeights<::gpk::f2_t>					& vertexWeights				= pixelVertexWeights[iPixelCoord];
		const ::gpk::SCoord3<::gpk::f2_t>								position					= ::gpk::triangleWeight(vertexWeights, triangleWorld);
		::gpk::f3_t													factorWave					= (::gpk::max(0.0, sin(- timeAnimation * 4 + position.y * .75))) * .6;
		::gpk::f3_t													factorWave2					= (::gpk::max(0.0, sin(- timeAnimation + position.x * .0125 + position.z * .125))) * .5;
		::gpk::setPixel(targetPixels, pixelCoord, targetPixels[pixelCoord.y][pixelCoord.x] * .25 + ((texelColor * (lightFactorDirectional * 2) + texelColor * factorWave + texelColor * factorWave2)).Clamp());
	}
	return 0;
}

::gpk::s2_t													draw3DCharacter
	( const ::gpk::view_grid<::gpk::SColorBGRA>				& targetPixels
	, const ::gpk::SCoord2<::gpk::u2_t>						& metricsCharacter
	, const ::gpk::SCoord2<::gpk::u2_t>						& metricsMap
	, const ::gpk::u0_t											asciiCode
	, const ::gpk::SCoord3<::gpk::f2_t>							& position
	, const ::gpk::SCoord3<::gpk::f2_t>							& lightVector
	, const ::gpk::SMatrix4<::gpk::f2_t>							& matrixView
	, const ::gpk::view_grid<const ::gpk::SGeometryQuads>	& viewGeometries
	, ::ssg::SSolarSystemDrawCache							& drawCache
	, ::gpk::view_grid<::gpk::u2_t>							& depthBuffer
	, ::gpk::f3_t												timeAnimation
	)	{
	::gpk::SMatrix4<::gpk::f2_t>									matrixScale				;
	::gpk::SMatrix4<::gpk::f2_t>									matrixPosition			;
	::gpk::SCoord3<::gpk::f2_t>									translation				= {};
	translation.x										= ::gpk::f2_t(position.x * metricsCharacter.x);
	translation.z										= ::gpk::f2_t(position.z * metricsCharacter.y);
	matrixPosition	.SetTranslation	({translation.x, 0, translation.z}, true);
	matrixScale		.Scale			({1, 1, 1}, true);
	::gpk::SMatrix4<::gpk::f2_t>									matrixTransform										= matrixScale * matrixPosition;
	::gpk::SMatrix4<::gpk::f2_t>									matrixTransformView									= matrixTransform * matrixView;
	const ::gpk::SCoord2<::gpk::u2_t>							asciiCoords				= {asciiCode % metricsMap.x, asciiCode / metricsMap.x};
	const ::gpk::SGeometryQuads								& geometry				= viewGeometries[asciiCoords.y][asciiCoords.x];
	::gpk::SColorFloat										color					= ::gpk::PANOCHE;//::gpk::COLOR_TABLE[((int)timeAnimation) % ::gpk::size(::gpk::COLOR_TABLE)];
	for(::gpk::u2_t iTriangle = 0; iTriangle < geometry.Triangles.size(); ++iTriangle) {
		drawCache.PixelCoords			.clear();
		drawCache.PixelVertexWeights	.clear();
		::gpk::STriangle3		<::gpk::f2_t>							triangle			= geometry.Triangles	[iTriangle];;
		const ::gpk::SCoord3	<::gpk::f2_t>							& normal			= geometry.Normals		[iTriangle / 2];
		::gpk::drawQuadTriangle(targetPixels.metrics(), triangle, matrixTransformView, drawCache.PixelCoords, drawCache.PixelVertexWeights, depthBuffer);
		::gpk::SCoord3	<::gpk::f2_t>									xnormal				= matrixTransform.TransformDirection(normal).Normalize();
		::gpk::STriangle3		<::gpk::f2_t>							triangleWorld		= triangle;
		::gpk::transform(triangleWorld, matrixTransform);
		::drawPixels(targetPixels, triangleWorld, xnormal, lightVector, color * .75, drawCache.PixelCoords, drawCache.PixelVertexWeights, timeAnimation);
	}
	return 0;
}

::gpk::s2_t													draw					(SApplication & app) {
	::gpk::ptr_obj<::gpk::SRenderTarget<::gpk::SColorBGRA, ::gpk::u2_t>>		target;
	target.create();
	target->resize(app.Framework.MainDisplay.Size, {}, 0xFFFFFFFFU);

	//::gpk::view_grid<::gpk::SColorBGRA>						targetPixels			= {app.Framework.DoubleBuffer[InterlockedIncrement64(&app.Framework.CurrentRenderBuffer) % 2].begin(), app.Framework.Window.Size};
	//::gpk::view_grid<uint32_t>								depthBuffer				= {app.Framework.DepthBuffer.begin(), app.Framework.Window.Size};
	::gpk::view_grid<::gpk::SColorBGRA>						targetPixels			= target->Color.View;
	::gpk::view_grid<::gpk::u2_t>								depthBuffer				= target->DepthStencil.View;
	//::gpk::clearTarget(*target);

	::ssg::solarSystemDraw(app.SolarSystem, app.SolarSystem.DrawCache, app.SolarSystem.LockUpdate, targetPixels, depthBuffer);

	app.SolarSystem.DrawCache							= {};


	app.TextOverlay.LightVector0.Normalize();
	::gpk::view_grid<::gpk::SGeometryQuads>					viewGeometries		= {app.TextOverlay.GeometryLetters, {16, 16}};
	::gpk::u2_t												colorIndex			= 0;
	::gpk::view_grid<::gpk::u0_t>								mapToDraw			= app.MapToDraw;
	::gpk::u2_t												timeHours			= (::gpk::s2_t)app.Framework.FrameInfo.Seconds.Total / 3600;
	::gpk::u2_t												timeMinutes			= (::gpk::s2_t)app.Framework.FrameInfo.Seconds.Total / 60 % 60;
	::gpk::u2_t												timeSeconds			= (::gpk::s2_t)app.Framework.FrameInfo.Seconds.Total % 60;
	::gpk::u2_t												timeCents			= ::gpk::s2_t (app.Framework.FrameInfo.Seconds.Total * 10) % 10;

	::gpk::sc_t													strStage		[17]	= {};
	::gpk::sc_t													strScore		[17]	= {};
	::gpk::sc_t													strTimeHours	[3]	= {};
	::gpk::sc_t													strTimeMinutes	[3]	= {};
	::gpk::sc_t													strTimeSeconds	[3]	= {};
	::gpk::sc_t													strTimeCents	[2]	= {};
	memset(&mapToDraw[1][1], 0, mapToDraw.metrics().x - 2);
	memset(depthBuffer.begin(), -1, sizeof(::gpk::u2_t) * depthBuffer.size());
	sprintf_s(strStage		, "Stage:%u", (::gpk::u2_t)(app.SolarSystem.Stage)); memcpy(&mapToDraw[1][1], strStage, strlen(strStage));
	sprintf_s(strScore		, "Score:%u", (::gpk::u2_t)(app.SolarSystem.Score)); memcpy(&mapToDraw[1][mapToDraw.metrics().x - (::gpk::u2_t)strlen(strScore) - 1], strScore, strlen(strScore));
	sprintf_s(strTimeHours	, "%.2u" , timeHours	); memcpy(&mapToDraw[3][ 6], strTimeHours	, 2);
	sprintf_s(strTimeMinutes, "%.2u" , timeMinutes	); memcpy(&mapToDraw[3][ 9], strTimeMinutes	, 2);
	sprintf_s(strTimeSeconds, "%.2u" , timeSeconds	); memcpy(&mapToDraw[3][12], strTimeSeconds	, 2);
	sprintf_s(strTimeCents	, "%.1u" , timeCents	); memcpy(&mapToDraw[3][15], strTimeCents	, 1);
	::gpk::SCoord3<::gpk::f2_t>									offset			= app.TextOverlay.ControlTranslation;
	offset												-= ::gpk::SCoord3<::gpk::f2_t>{mapToDraw.metrics().x * .5f, 0, mapToDraw.metrics().y * .5f * -1.f};

	::gpk::SMatrix4<::gpk::f2_t>									matrixView					= {};
	::gpk::SMatrix4<::gpk::f2_t>									matrixProjection			= {};
	::gpk::SMatrix4<::gpk::f2_t>									matrixViewport				= {};
	matrixView.Identity();
	matrixProjection.Identity();
	matrixViewport.Identity();
	matrixView.LookAt(app.TextOverlay.CameraPosition, app.TextOverlay.CameraTarget, app.TextOverlay.CameraUp);
	matrixProjection.FieldOfView(::gpk::math_pi * .25, targetPixels.metrics().x / (::gpk::f3_t)targetPixels.metrics().y, 0.01, 1000);
	matrixViewport.ViewportLH(targetPixels.metrics());
	matrixView											*= matrixProjection;
	matrixView											*= matrixViewport;

	{
		for(::gpk::u2_t y = 0; y < mapToDraw.metrics().y; ++y)
		for(::gpk::u2_t x = 0; x < mapToDraw.metrics().x; ++x) {
			const ::gpk::u0_t											asciiCode			= mapToDraw[y][x];
			if(0 == asciiCode)
				continue;
			::gpk::SCoord3<::gpk::f2_t>									position			= offset;
			position.x											+= x;
			position.z											-= y;
			draw3DCharacter(targetPixels, app.TextOverlay.MetricsLetter, app.TextOverlay.MetricsMap, asciiCode, position, app.TextOverlay.LightVector0, matrixView, viewGeometries, app.SolarSystem.DrawCache, depthBuffer, app.Framework.FrameInfo.Seconds.Total);
			++colorIndex;
		}
	}

	{
		::gpk::mutex_guard														lock					(app.LockGUI);
		::gpk::controlDrawHierarchy(*app.Framework.GUI, 0, target->Color.View);
	}
	{
		::gpk::mutex_guard														lock					(app.LockRender);
		app.Offscreen														= target;
	}

	return 0;
}
