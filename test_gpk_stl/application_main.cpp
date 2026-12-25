// Tip: Hold Left ALT + SHIFT while tapping or holding the arrow keys in order to select multiple columns and write on them at once.
//		Also useful for copy & paste operations in which you need to copy a bunch of variable or function names and you can't afford the time of copying them one by one.
#include "application.h"

#include "gpk_bitmap_target.h"
#include "gpk_grid_copy.h"
#include "gpk_grid_scale.h"
#include "gpk_view_bit.h"
#include "gpk_matrix.h"
#include "gpk_png.h"
#include "gpk_apod_tri3.h"
#include "gpk_apod_color.h"

#include "gpk_app_impl.h"

stacxpr	const ::gpk::u2_t										ASCII_SCREEN_WIDTH							= 132	;
stacxpr	const ::gpk::u2_t										ASCII_SCREEN_HEIGHT							= 50	;

GPK_DEFINE_APPLICATION_ENTRY_POINT(::SApplication, "Title");

					::SApplication										* g_ApplicationInstance						= 0;

static				::gpk::error_t										updateSizeDependentResources				(::SApplication& app)											{
	const ::gpk::n2<::gpk::u1_t>												newSize										= app.Framework.RootWindow.Size;
	::gpk::updateSizeDependentTarget(app.Framework.RootWindow.BackBuffer->Color, newSize);
	::gpk::updateSizeDependentTarget(app.Framework.RootWindow.BackBuffer->DepthStencil, newSize);
	return 0;
}

// --- Cleanup application resources.
::gpk::error_t			cleanup		(::SApplication& app)											{
	::gpk::mainWindowDestroy(app.Framework.RootWindow);
	g_ApplicationInstance													= 0;
	return 0;
}


::gpk::error_t			setup		(::SApplication& app)											{
	g_ApplicationInstance													= &app;
	::gpk::SFramework				& framework									= app.Framework;
	::gpk::SWindow					& mainWindow								= framework.RootWindow;
	mainWindow.Size														= {640, 480};
	es_if(errored(::gpk::mainWindowCreate(mainWindow, framework.RuntimeValues.PlatformDetail, mainWindow.Input)));

	::gpk::SSTLFile																& stlFile									= app.STLFile;
	::gpk::stlFileLoad("Base Flat v5.stl", stlFile);
	app.CubePositions.resize(stlFile.Triangles.size());

	stacxpr const ::gpk::n3f2_t								cubeCenter									= {0.5f, 0.5f, 0.5f};
	for(::gpk::u2_t iTriangle = 0; iTriangle < app.CubePositions.size(); ++iTriangle) {
		::gpk::tri3<::gpk::f2_t>													& transformedTriangle						= app.CubePositions[iTriangle];
		transformedTriangle														= stlFile.Triangles[iTriangle].Triangle;

		::gpk::f2_t a = transformedTriangle.A.z
			, b = transformedTriangle.B.z
			, c = transformedTriangle.C.z
			;
		transformedTriangle.A.z = transformedTriangle.A.y;
		transformedTriangle.B.z = transformedTriangle.B.y;
		transformedTriangle.C.z = transformedTriangle.C.y;
		transformedTriangle.A.y = a;
		transformedTriangle.B.y = b;
		transformedTriangle.C.y = c;

		::gpk::n3f2_t	triangleSwap = transformedTriangle.B;
		transformedTriangle.B = transformedTriangle.C;
		transformedTriangle.C = triangleSwap;

		//transformedTriangle.A													-= cubeCenter;
		//transformedTriangle.B													-= cubeCenter;
		//transformedTriangle.C													-= cubeCenter;
		//transformedTriangle.A.Scale(.05);
		//transformedTriangle.B.Scale(.05);
		//transformedTriangle.C.Scale(.05);
	}
	ree_if	(errored(::updateSizeDependentResources	(app)), "Cannot update offscreen and textures and this could cause an invalid memory access later on.");
	return 0;
}

::gpk::error_t			update		(::SApplication& app, ::gpk::b8_t systemRequestedExit)					{
	retval_ginfo_if(1, systemRequestedExit, "Exiting because the runtime asked for close. We could also ignore this value and just continue execution if we don't want to exit.");
	::gpk::error_t																frameworkResult								= ::gpk::updateFramework(app.Framework);
	ree_if(errored(frameworkResult), "Unknown error.");
	rvi_if(1, frameworkResult == 1, "Framework requested close. Terminating execution.");
	ree_if(errored(::updateSizeDependentResources(app)), "Cannot update offscreen and this could cause an invalid memory access later on.");
	//-----------------------------
	::gpk::STimer																& timer										= app.Framework.Timer;
	::gpk::SWindow					& mainWindow								= app.Framework.RootWindow;
	::gpk::sc_t																		buffer		[256]							= {};
	sprintf_s(buffer, "[%u x %u]. FPS: %g. Last frame seconds: %g.", mainWindow.Size.x, mainWindow.Size.y, 1 / timer.LastTimeSeconds, timer.LastTimeSeconds);
	::HWND																		windowHandle								= mainWindow.PlatformDetail.WindowHandle;
	SetWindowText(windowHandle, buffer);
	return 0;
}


struct SCamera {
	::gpk::n3f2_t		Position, Target;
};

::gpk::error_t			draw		(::SApplication& app)											{	// --- This function will draw some coloured symbols in each cell of the ASCII screen.
	::gpk::SFramework			& framework									= app.Framework;
	::gpk::SWindow				& mainWindow								= framework.RootWindow;

	::gpk::pobj<::gpk::rt<::gpk::bgra, ::gpk::u2_t>>			backBuffer;
	backBuffer->resize(mainWindow.BackBuffer->Color.metrics(), 0xFF000080, (::gpk::u2_t)-1);

	::gpk::SSTLFile				& stlFile									= app.STLFile;

	//------------------------------------------------
	::gpk::atri3f32				triangle3dList								= {};
	::gpk::a8bgra				triangle3dColorList							= {};
	triangle3dList.resize(app.CubePositions.size());
	triangle3dColorList.resize(app.CubePositions.size());
	::gpk::m4<::gpk::f2_t>			projection									= {};
	::gpk::m4<::gpk::f2_t>			viewMatrix									= {};
	projection.Identity();
	::gpk::SFrameInfo			& frameInfo									= framework.FrameInfo;
	const ::gpk::n3f2_t			tilt										= {10, };	// ? cam't remember what is this. Radians? Eulers?
	const ::gpk::n3f2_t			rotation									= {0, (::gpk::f2_t)frameInfo.FrameMeter.FrameNumber / 100, 0};

	::gpk::minmaxf2_t											nearFar										= {0.01f , 1000.0f};

	stacxpr const ::gpk::n3f2_t			cameraUp									= {0, 1, 0};	// ? cam't remember what is this. Radians? Eulers?
	::SCamera												camera										= {{150, 75, 0}, {}};
	::gpk::n3f2_t									lightPos									= {150, 75, 0};
	static ::gpk::f2_t											cameraRotation								= 0;
	cameraRotation										+= (::gpk::f2_t)mainWindow.Input->MouseCurrent.Deltas.x / 5.0f;
	//camera.Position	.RotateY(cameraRotation);
	camera.Position	.RotateY(frameInfo.Microseconds.Total / 1000000.0f);
	lightPos		.RotateY(frameInfo.Microseconds.Total /  500000.0f * -2);
	viewMatrix.LookAt(camera.Position, camera.Target, cameraUp);
	const ::gpk::n2<::gpk::u2_t>												& offscreenMetrics							= backBuffer->Color.View.metrics();
	projection.FieldOfView(.25 * ::gpk::math_pi, offscreenMetrics.x / (::gpk::f3_t)offscreenMetrics.y, nearFar);
	projection																= viewMatrix * projection;
	lightPos.Normalize();

	::gpk::m4<::gpk::f2_t>														viewport									= {};
	viewport._11															= 2.0f / offscreenMetrics.x;
	viewport._22															= 2.0f / offscreenMetrics.y;
	viewport._33															= 1.0f / (::gpk::f2_t)(nearFar.Max - nearFar.Min);
	viewport._43															= (::gpk::f2_t)(-nearFar.Min * ( 1.0f / (nearFar.Max - nearFar.Min) ));
	viewport._44															= 1.0f;
	projection																= projection * viewport.GetInverse();
	for(::gpk::u2_t iTriangle = 0; iTriangle < app.CubePositions.size(); ++iTriangle) {
		::gpk::tri3<::gpk::f2_t>													& transformedTriangle						= triangle3dList[iTriangle];
		transformedTriangle														= app.CubePositions[iTriangle];
		::gpk::transform(transformedTriangle, projection);
	}
	::gpk::array_pod<::gpk::tri2<::gpk::s2_t>>								triangle2dList								= {};
	triangle2dList.resize(app.CubePositions.size());
	const ::gpk::n2<::gpk::s2_t>												screenCenter								= {(::gpk::s2_t)offscreenMetrics.x / 2, (::gpk::s2_t)offscreenMetrics.y / 2};
	for(::gpk::u2_t iTriangle = 0; iTriangle < app.CubePositions.size(); ++iTriangle) { // Maybe the scale
		::gpk::tri3<::gpk::f2_t>													& transformedTriangle3D						= triangle3dList[iTriangle];
		::gpk::tri2<::gpk::s2_t>													& transformedTriangle2D						= triangle2dList[iTriangle];
		transformedTriangle2D.A													= {(::gpk::s2_t)transformedTriangle3D.A.x, (::gpk::s2_t)transformedTriangle3D.A.y};
		transformedTriangle2D.B													= {(::gpk::s2_t)transformedTriangle3D.B.x, (::gpk::s2_t)transformedTriangle3D.B.y};
		transformedTriangle2D.C													= {(::gpk::s2_t)transformedTriangle3D.C.x, (::gpk::s2_t)transformedTriangle3D.C.y};
		::gpk::translate(transformedTriangle2D, screenCenter);
	}

	for(::gpk::u2_t iTriangle = 0; iTriangle < app.CubePositions.size(); ++iTriangle) {
		::gpk::f3_t																		lightFactor									= stlFile.Triangles[iTriangle].Normal.Dot(lightPos);
		triangle3dColorList[iTriangle]											= (::gpk::RED * lightFactor).Clamp();
	}
	::gpk::array_pod<::gpk::n3s2_t>									trianglePixelCoords;
	::gpk::array_pod<::gpk::n3s2_t>									wireframePixelCoords;
	::gpk::n3f2_t cameraFront = (camera.Target - camera.Position).Normalize();
	for(::gpk::u2_t iTriangle = 0; iTriangle < app.CubePositions.size(); ++iTriangle) {
		//double																		lightFactor									= stlFile.Triangles[iTriangle].Normal.Dot(cameraFront);
		//if(lightFactor > 0)
		//	continue;
		es_if(errored(::gpk::drawTriangle(backBuffer->Color.View, triangle3dColorList[iTriangle], triangle2dList[iTriangle])));
		//::gpk::drawLine(backBuffer->Color.View, (::gpk::bgra)::gpk::GREEN	, ::gpk::line2<int32_t>{triangle2dList[iTriangle].A, triangle2dList[iTriangle].B});
		//::gpk::drawLine(backBuffer->Color.View, (::gpk::bgra)::gpk::BLUE	, ::gpk::line2<int32_t>{triangle2dList[iTriangle].B, triangle2dList[iTriangle].C});
		//::gpk::drawLine(backBuffer->Color.View, (::gpk::bgra)::gpk::RED	, ::gpk::line2<int32_t>{triangle2dList[iTriangle].C, triangle2dList[iTriangle].A});
		//trianglePixelCoords.clear(); ::gpk::drawTriangle(offscreenMetrics, triangle2dList[iTriangle], trianglePixelCoords);
		//for(uint32_t iCoord = 0; iCoord < trianglePixelCoords.size(); ++iCoord)
		//	::gpk::drawPixelLight(backBuffer->Color.View, trianglePixelCoords[iCoord], (::gpk::bgra)::gpk::BLUE, 0.05f, 2.5);
		//wireframePixelCoords.clear(); ::gpk::drawLine(offscreenMetrics, ::gpk::line2<int32_t>{triangle2dList[iTriangle].A, triangle2dList[iTriangle].B}, wireframePixelCoords);
		//for(uint32_t iCoord = 0; iCoord < wireframePixelCoords.size(); ++iCoord)
		//	::gpk::drawPixelLight(backBuffer->Color.View, wireframePixelCoords[iCoord], (::gpk::bgra)::gpk::GREEN, 0.05f, 1.5);
		//wireframePixelCoords.clear(); ::gpk::drawLine(offscreenMetrics, ::gpk::line2<int32_t>{triangle2dList[iTriangle].B, triangle2dList[iTriangle].C}, wireframePixelCoords);
		//for(uint32_t iCoord = 0; iCoord < wireframePixelCoords.size(); ++iCoord)
		//	::gpk::drawPixelLight(backBuffer->Color.View, wireframePixelCoords[iCoord], (::gpk::bgra)::gpk::CYAN, 0.05f, 1.5);
		//wireframePixelCoords.clear(); ::gpk::drawLine(offscreenMetrics, ::gpk::line2<int32_t>{triangle2dList[iTriangle].C, triangle2dList[iTriangle].A}, wireframePixelCoords);
		//for(uint32_t iCoord = 0; iCoord < wireframePixelCoords.size(); ++iCoord)
		//	::gpk::drawPixelLight(backBuffer->Color.View, wireframePixelCoords[iCoord], (::gpk::bgra)::gpk::RED, 0.05f, 1.5);

		//::gpk::drawLine(offscreenMetrics, ::gpk::line2<int32_t>{triangle2dList[iTriangle].A, triangle2dList[iTriangle].B}, wireframePixelCoords);
		//::gpk::drawLine(offscreenMetrics, ::gpk::line2<int32_t>{triangle2dList[iTriangle].B, triangle2dList[iTriangle].C}, wireframePixelCoords);
		//::gpk::drawLine(offscreenMetrics, ::gpk::line2<int32_t>{triangle2dList[iTriangle].C, triangle2dList[iTriangle].A}, wireframePixelCoords);
	}
	//for(uint32_t iCoord = 0; iCoord < wireframePixelCoords.size(); ++iCoord)
	//	::gpk::drawPixelLight(backBuffer->Color.View, wireframePixelCoords[iCoord], (::gpk::bgra)::gpk::GREEN, 0.05f, 1.5);

	::gpk::grid_mirror_y(mainWindow.BackBuffer->Color.View, backBuffer->Color.View);
	//framework.MainDisplayOffscreen = backBuffer;
	//------------------------------------------------
	return 0;
}

