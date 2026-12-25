// Tip: Hold Left ALT + SHIFT while tapping or holding the arrow keys in order to select multiple columns and write on them at once.
//		Also useful for copy & paste operations in which you need to copy a bunch of variable or function names and you can't afford the time of copying them one by one.
#include "test_gpk_vox.h"

#include "gpk_grid_copy.h"
#include "gpk_grid_scale.h"
#include "gpk_view_bit.h"
#include "gpk_matrix.h"
#include "gpk_png.h"
#include "gpk_view_color.h"

#include "gpk_app_impl.h"
#include "gpk_raster_lh.h"

#include <GL\Gl.h>

stacxpr	::gpk::u2_t			ASCII_SCREEN_WIDTH		= 132	;
stacxpr	::gpk::u2_t			ASCII_SCREEN_HEIGHT		= 50	;

GPK_DEFINE_APPLICATION_ENTRY_POINT_MT(::SApplication, "Title");

// --- Cleanup application resources.
::gpk::error_t			cleanup		(::SApplication& app)											{
	// --- when the rendering context is no longer needed ...   
 	// make the rendering context not current  
	::gpk::mainWindowDestroy(app.Framework.RootWindow);
	return 0;
}

::gpk::error_t			setup		(::SApplication & app)											{
	::gpk::SFramework				& framework									= app.Framework;
	::gpk::SWindow					& mainWindow								= framework.RootWindow;
	mainWindow.Size														= {1280, 720};
	es_if(errored(::gpk::mainWindowCreate(mainWindow, framework.RuntimeValues.PlatformDetail, mainWindow.Input)));

	framework.RootWindow.BackBuffer->resize(mainWindow.Size);

	::gpk::apod<::gpk::u0_t>			fileBytes;
	::gpk::astatic<::gpk::sc_t, 256>		pathNameData		= {"../gpk_data"};

	::gpk::astatic<::gpk::sc_t, 256>		folderNameVox		= {"vox"};

	::gpk::u3_t							timeStart			= ::gpk::timeCurrentInMs();
	::gpk::apobj<::gpk::SVOXData>	voxModels									= {};
	for(::gpk::u2_t iModel = 0; iModel < ::gpk::size(fileNames); ++iModel) {
		gpk::vcc							fileName			= fileNames[iModel];
		::gpk::sc_t								pathToLoad[4096]	= {};
		sprintf_s(pathToLoad, "%s/%s/%s", pathNameData.Storage, folderNameVox.Storage, fileName.begin());
		gpk_necs(::gpk::fileToMemory(pathToLoad, fileBytes));

		::gpk::vcu0_t							viewBytes			= fileBytes;
		gpk_necs(voxModels[voxModels.push_back({})]->Load(viewBytes));
		app.VOXModelNames.push_back(fileName);
		gpk_vox_info_printf("Loaded %s.", pathToLoad);
	}

	app.VOXModelMaps.resize(voxModels.size());
	for(::gpk::u2_t iModel = 0; iModel < voxModels.size(); ++iModel) {
		gpk_vox_info_printf("Constructing %s.", app.VOXModelNames[iModel].begin());

		const ::gpk::pobj<::gpk::SVOXData>		& voxFile			= voxModels[iModel];
		::gpk::SVoxelMap<::gpk::u0_t>					& chunkMap			= app.VOXModelMaps[iModel];
		auto										coord				= voxFile->GetDimensions();
		chunkMap.Palette						= voxFile->GetBGRA();
		chunkMap.Dimensions						= voxFile->GetDimensions();
		::gpk::view<const ::gpk::SVOXVoxel>	voxels				= voxFile->GetXYZI();
		for(::gpk::u2_t iVoxel = 0; iVoxel < voxels.size(); ++iVoxel) {
			const ::gpk::SVOXVoxel						voxel				= voxels[iVoxel];
			chunkMap.SetValue({voxel.x, voxel.y, voxel.z}, voxel.i);
		}
	}

	app.VOXModels.resize(app.VOXModelMaps.size());
	for(::gpk::u2_t iModel = 0; iModel < app.VOXModelMaps.size(); ++iModel) 
		::gpk::geometryVoxelModel(app.VOXModels[iModel], app.VOXModelMaps[iModel]);

	::gpk::u3_t							timeStop			= ::gpk::timeCurrentInMs();
	warning_printf("Total time: %llu ms", timeStop - timeStart);

	return 0;
}

static	::gpk::error_t	processKeyboardEvent	(::SApplication & app, const ::gpk::SEventView<::gpk::EVENT_KEYBOARD> & screenEvent) { 
	switch(screenEvent.Type) {
	default: break;
	case ::gpk::EVENT_KEYBOARD_Down:
	case ::gpk::EVENT_KEYBOARD_SysDown:
		switch(screenEvent.Data[0]) {
		case VK_RETURN:
			if(GetAsyncKeyState(VK_MENU) & 0xFFF0)
				gpk_necs(::gpk::fullScreenToggle(app.Framework.RootWindow));
			break;
		}
		break;
	}
	return 0;
}

static	::gpk::error_t	processSystemEvent	(::SApplication & app, const ::gpk::SEventSystem & sysEvent) { 
	switch(sysEvent.Type) {
	default: break;
	case ::gpk::SYSTEM_EVENT_Keyboard	: es_if(errored(::gpk::eventExtractAndHandle<::gpk::EVENT_KEYBOARD>(sysEvent, [&app](const ::gpk::SEventView<::gpk::EVENT_KEYBOARD> & screenEvent) { return ::processKeyboardEvent(app, screenEvent); }))); break;
	}
	return 0;
}

::gpk::error_t			update		(::SApplication& app, ::gpk::b8_t systemRequestedExit)					{
	retval_ginfo_if(1, systemRequestedExit, "Exiting because the runtime asked for close. We could also ignore this value and just continue execution if we don't want to exit.");
	::gpk::SWindow					& mainWindow								= app.Framework.RootWindow;
	gpk_necs(mainWindow.EventQueue.for_each([&app](const ::gpk::pobj<::gpk::SEventSystem> & sysEvent) { return ::processSystemEvent(app, *sysEvent); }));

	::gpk::error_t																frameworkResult								= ::gpk::updateFramework(app.Framework);
	ree_if(errored(frameworkResult), "Unknown error.");
	rvi_if(1, frameworkResult == 1, "Framework requested close. Terminating execution.");
	//-----------------------------
	::gpk::STimer																& timer										= app.Framework.Timer;
	::gpk::sc_t																		buffer		[256]							= {};
	sprintf_s(buffer, "[%u x %u]. FPS: %g. Last frame seconds: %g.", mainWindow.Size.x, mainWindow.Size.y, 1 / timer.LastTimeSeconds, timer.LastTimeSeconds);
	::HWND																		windowHandle								= mainWindow.PlatformDetail.WindowHandle;
	SetWindowTextA(windowHandle, buffer);
	::gpk::sleep(1);


	return 0;
}
namespace gpk
{
	template<typename _tCoord>
	static					::gpk::error_t									drawTriangle
		( ::gpk::gu32	& targetDepth
		, const ::gpk::minmaxf2_t		& fNearFar
		, const ::gpk::tri3<_tCoord>	& triangle
		, ::gpk::apod<::gpk::n2s1_t>		& out_Points
		) {
		::gpk::s2_t																		pixelsDrawn									= 0;
		const ::gpk::n2<::gpk::u2_t>							& _targetMetrics							= targetDepth.metrics();
		::gpk::n2	<::gpk::f2_t>									areaMin										= {(::gpk::f2_t)::gpk::min(::gpk::min(triangle.A.x, triangle.B.x), triangle.C.x), (::gpk::f2_t)::gpk::min(::gpk::min(triangle.A.y, triangle.B.y), triangle.C.y)};
		::gpk::n2	<::gpk::f2_t>									areaMax										= {(::gpk::f2_t)::gpk::max(::gpk::max(triangle.A.x, triangle.B.x), triangle.C.x), (::gpk::f2_t)::gpk::max(::gpk::max(triangle.A.y, triangle.B.y), triangle.C.y)};
		const ::gpk::f2_t																	xStop										= ::gpk::min(areaMax.x, (::gpk::f2_t)_targetMetrics.x);
		for(::gpk::f2_t y = ::gpk::max(areaMin.y, 0.f), yStop = ::gpk::min(areaMax.y, (::gpk::f2_t)_targetMetrics.y); y < yStop; ++y)
		for(::gpk::f2_t x = ::gpk::max(areaMin.x, 0.f); x < xStop; ++x) {
			const ::gpk::n2<::gpk::s2_t>							cellCurrent									= {(::gpk::s2_t)x, (::gpk::s2_t)y};
			const ::gpk::tri2<::gpk::s2_t>						triangle2D									=
				{ {(::gpk::s2_t)triangle.A.x, (::gpk::s2_t)triangle.A.y}
				, {(::gpk::s2_t)triangle.B.x, (::gpk::s2_t)triangle.B.y}
				, {(::gpk::s2_t)triangle.C.x, (::gpk::s2_t)triangle.C.y}
				};
			{
				::gpk::s2_t																		w0											= ::gpk::orient2d({triangle2D.B, triangle2D.A}, cellCurrent);	// Determine barycentric coordinates
				::gpk::s2_t																		w1											= ::gpk::orient2d({triangle2D.C, triangle2D.B}, cellCurrent);
				::gpk::s2_t																		w2											= ::gpk::orient2d({triangle2D.A, triangle2D.C}, cellCurrent);
				if(w0 <= -1 || w1 <= -1 || w2 <= -1) // ---- If p is on or inside all edges, render pixel.
					continue;
			}
			const ::gpk::n2f3_t												cellCurrentF								= {x, y};
			::gpk::tri<::gpk::f3_t>							proportions									=
				{ ::gpk::orient2d3d({triangle.C.f64(), triangle.B.f64()}, cellCurrentF)	// notice how having to type "template" every time before "Cast" totally defeats the purpose of the template. I really find this rule very stupid and there is no situation in which the compiler is unable to resolve it from the code it already has.
				, ::gpk::orient2d3d({triangle.A.f64(), triangle.C.f64()}, cellCurrentF)
				, ::gpk::orient2d3d({triangle.B.f64(), triangle.A.f64()}, cellCurrentF)	// Determine barycentric coordinates
				};
			::gpk::f3_t																		proportABC									= proportions.A + proportions.B + proportions.C; //(w0, w1, w2)
			if(proportABC == 0)
				continue;
			proportions.A															/= proportABC;
			proportions.B															/= proportABC;
			proportions.C															= 1.0 - (proportions.A + proportions.B);
			::gpk::f3_t																		finalZ
				= triangle.A.z * proportions.A
				+ triangle.B.z * proportions.B
				+ triangle.C.z * proportions.C
				;
			::gpk::f3_t																		depth										= ((finalZ - fNearFar.Min) / (fNearFar.Max - fNearFar.Min));
			if(depth >= 1 || depth <= 0) // discard from depth planes
				continue;
			::gpk::u2_t																	finalDepth									= (::gpk::u2_t)(depth * 0x00FFFFFFU);
			if (targetDepth[(::gpk::u2_t)y][(::gpk::u2_t)x] > (::gpk::u2_t)finalDepth) { // check against depth buffer
				targetDepth[(::gpk::u2_t)y][(::gpk::u2_t)x]									= finalDepth;
				out_Points.push_back(cellCurrent.Cast<::gpk::s1_t>());
				++pixelsDrawn;
			}
		}
		return pixelsDrawn;
	}

	template<typename _tCoord, typename _tIndex>
	static	inline			::gpk::error_t									drawTriangleIndexed
		( ::gpk::gu32							& targetDepth
		, const ::gpk::minmaxf2_t				& fNearFar // fFar
		//, double								fNear
		, ::gpk::u2_t								baseIndex
		, ::gpk::u2_t								baseVertexIndex
		, ::gpk::view<const ::gpk::n3<_tCoord>>	coordList
		, ::gpk::view<const _tIndex>			indices
		, ::gpk::apod<::gpk::n2s1_t>				& out_Points
		) {
		return drawTriangle(targetDepth, fNearFar, ::gpk::tri3<_tCoord>{coordList[baseVertexIndex + indices[baseIndex + 0]], coordList[baseVertexIndex + indices[baseIndex + 1]], coordList[baseVertexIndex + indices[baseIndex + 2]]}, out_Points);
	}
}

static	::gpk::error_t	drawVoxelFaceGeometry
	( ::gpk::gu32							targetDepth
	, ::gpk::apod<::gpk::n2s1_t>				& Points
	, const ::gpk::n3f2_t					& voxelPos
	, const ::gpk::m4f32					& mWVP
	, const ::gpk::minmaxf2_t					& nearFar
	, const ::gpk::view<const ::gpk::n3f2_t>	verticesRaw
	, const ::gpk::vcu0_t						& indices
	) {
	::gpk::n3f2_t									vertices [4]				= {}; 
	for(::gpk::u2_t iVertex = 0; iVertex < 4; ++iVertex) {
		vertices[iVertex] = mWVP.Transform(verticesRaw[iVertex] + voxelPos); 
	}
	::gpk::drawTriangleIndexed<::gpk::f2_t, ::gpk::u0_t>(targetDepth, nearFar, 0, 0, vertices, indices, Points); 
	::gpk::drawTriangleIndexed<::gpk::f2_t, ::gpk::u0_t>(targetDepth, nearFar, 3, 0, vertices, indices, Points); 
	return 0;
}

struct SFragmentCache {
	::gpk::apod<::gpk::n2s1_t>	Points				[6]	= {};
	::gpk::apod<::gpk::trif32>	TriangleWeights		[6]	= {};	
	::gpk::g8bgra				TargetPixels;
	::gpk::gu32					TargetDepth	;
};

static	::gpk::error_t	drawVoxelFace
	( ::gpk::u2_t					iFace
	, const ::gpk::n3f2_t		& voxelPos
	, const ::gpk::n3f2_t		& voxelCenter
	, const ::gpk::rgbaf		& cellColor
	, const ::gpk::m4f32		& mVP
	, const ::gpk::minmaxf2_t		& nearFar
	, const ::gpk::n3f2_t		& lightPosition
	, const ::gpk::f3_t				lightFactorDistance
	, const ::gpk::rgbaf		& colorAmbient
	, ::SFragmentCache			& pixelCache
	) {
	pixelCache.Points			[iFace].clear();
	pixelCache.TriangleWeights	[iFace].clear();

	::gpk::view<const ::gpk::n3f2_t>	rawVertices				= {&::gpk::VOXEL_FACE_VERTICES[iFace].A, 4};
	::gpk::vcu0_t						rawIndices				= ::gpk::VOXEL_FACE_INDICES[iFace];

	::drawVoxelFaceGeometry(pixelCache.TargetDepth, pixelCache.Points[iFace], voxelPos, mVP, nearFar, rawVertices, rawIndices); 

	::gpk::rgbaf							faceColor	[6]				= {};
	faceColor[iFace]						= colorAmbient * lightFactorDistance;
	if(lightFactorDistance > 0) {
		const ::gpk::f3_t							lightFactorDirectional		= ::gpk::max(0.0, (lightPosition - voxelCenter).Normalize().Dot(::gpk::VOXEL_NORMALS[iFace]));	
		::gpk::rgbaf						colorDiffuse				= cellColor * lightFactorDirectional;
		(faceColor[iFace] += colorDiffuse * lightFactorDistance).Clamp(); 
	}
	for(::gpk::u2_t iPoint = 0; iPoint < pixelCache.Points[iFace].size(); ++iPoint) {
		::gpk::n2s1_t					point					= pixelCache.Points[iFace][iPoint];
		::gpk::rgbaf						finalColor				= faceColor[iFace];
		pixelCache.TargetPixels[pixelCache.TargetPixels.metrics().y - 1 - point.y][point.x]	= finalColor;
	}

	return 0;
}

static	::gpk::error_t	drawVoxelModel						
	( const ::gpk::SVoxelGeometry	& voxelGeometry
	, const ::gpk::n3f2_t			& position
	, const ::gpk::m4f32			& mVP
	, const ::gpk::n3f2_t			& lightPosition
	, ::SFragmentCache				& pixelCache
	) {	
	for(::gpk::u2_t iFace = 0; iFace < 6; ++iFace) {
		::gpk::view<const ::gpk::SGeometryGroup>	faceSlices	= {(const ::gpk::SGeometryGroup*)voxelGeometry.GeometrySlices[iFace].begin(), voxelGeometry.GeometrySlices[iFace].size()};
		for(::gpk::u2_t iSlice = 0, countSlices = faceSlices.size(); iSlice < countSlices; ++iSlice) {
			// Clear out output
			::gpk::apod<::gpk::n2s1_t>		& facePixelCoords		= pixelCache.Points[iFace];
			::gpk::apod<::gpk::trif32>		& faceTriangleWeights	= pixelCache.TriangleWeights[iFace];
			::gpk::apod<::gpk::tri3f32>		trianglePositions		= {};
			::gpk::apod<::gpk::rangeu2_t>	triangleSlices			= {};
			::gpk::apod<::gpk::u2_t>			triangleIndices			= {};
			facePixelCoords		.clear();
			faceTriangleWeights	.clear();

			// Raster triangles
			const ::gpk::SGeometryGroup				& faceSlice			= faceSlices[iSlice];
			const ::gpk::SRenderMaterialPaletted	& sliceMaterial		= voxelGeometry.Materials[faceSlice.Material];
			for(::gpk::u2_t iIndex = 0, countIndices = faceSlice.Slice.Count; iIndex < countIndices; ++iIndex) {
				::gpk::u2_t						offsetPositionIndex		= voxelGeometry.Geometry.PositionIndices[iIndex];
				const ::gpk::tri3f32			triangle				= 
					{ mVP.Transform((voxelGeometry.Geometry.Positions[voxelGeometry.Geometry.PositionIndices[offsetPositionIndex + 0]] + position))
					, mVP.Transform((voxelGeometry.Geometry.Positions[voxelGeometry.Geometry.PositionIndices[offsetPositionIndex + 1]] + position))
					, mVP.Transform((voxelGeometry.Geometry.Positions[voxelGeometry.Geometry.PositionIndices[offsetPositionIndex + 2]] + position))
					};
				trianglePositions.push_back(triangle);
				::gpk::rangeu2_t					triangleSlice			= {facePixelCoords.size()};
				::gpk::drawTriangle(pixelCache.TargetDepth.metrics(), triangle, facePixelCoords, faceTriangleWeights, pixelCache.TargetDepth); 
				triangleSlice.Count			= facePixelCoords.size() - triangleSlice.Offset;
				if(triangleSlice.Count)
					triangleSlices.push_back(triangleSlice);
			}

			const ::gpk::f3_t					lightFactorAmbient			= .075;
			const ::gpk::rgbaf				colorAmbient				= sliceMaterial.Diffuse * lightFactorAmbient;
			
			for(::gpk::u2_t iTriangle = 0; iTriangle < triangleSlices.size(); ++iTriangle) {
				const ::gpk::rangeu2_t			slice						= triangleSlices[iTriangle];
				// Process pixel fragments
				for(::gpk::u2_t iPoint = slice.Offset, pixelCount = slice.Count + slice.Offset; iPoint < pixelCount; ++iPoint) {
					const ::gpk::tri3f32			& triangle					= trianglePositions[iTriangle];
					const ::gpk::trif32				& triangleWeights			= faceTriangleWeights[iPoint];
					const ::gpk::n2s1_t				pixelPosIn2DSpace			= facePixelCoords[iPoint];
					const ::gpk::n3f2_t				pixelPosIn3DSpace			
						= triangle.A * triangleWeights.A
						+ triangle.B * triangleWeights.B
						+ triangle.C * triangleWeights.C
						;

					::gpk::n3f2_t					lightDistance				= lightPosition - pixelPosIn3DSpace;
					const ::gpk::f3_t					lightFactorDistance			= ::gpk::clamped(1.0 - lightDistance.Length() * .001, 0.0, 1.0);
					::gpk::rgbaf					faceColor					= colorAmbient * lightFactorDistance;
					if(lightFactorDistance > 0 && lightFactorDistance < 0) {
						const ::gpk::f3_t					lightFactorDirectional		= ::gpk::max(0.0, lightDistance.Normalize().Dot(::gpk::VOXEL_NORMALS[iFace]));	
						::gpk::rgbaf					colorDiffuse				= sliceMaterial.Diffuse * lightFactorDirectional;
						(faceColor += colorDiffuse * lightFactorDistance).Clamp(); 
					}

					::gpk::n2s1_t					point						= pixelCache.Points[iFace][iPoint];
					::gpk::rgbaf					finalColor					= faceColor;
					pixelCache.TargetPixels[pixelCache.TargetPixels.metrics().y - 1 - point.y][point.x]	= finalColor;
				}
			}
		}
	}
	return 0;
}
static	::gpk::error_t	drawVoxelModel						
	( const ::gpk::SVoxelMap<::gpk::u0_t>	& voxelMap	
	, const ::gpk::n3f2_t				& position
	, const ::gpk::m4f32				& mVP
	, const ::gpk::minmaxf2_t				& nearFar
	, const ::gpk::n3f2_t				& cameraPos
	, const ::gpk::n3f2_t				& cameraFront
	, const ::gpk::n3f2_t				& lightPosition
	, ::SFragmentCache					& pixelCache
	) {	
	const ::gpk::view<const ::gpk::SVoxel<::gpk::u0_t>>	voxels	= voxelMap.Voxels;
	::gpk::vc8bgra				rgba			= voxelMap.Palette;
	const ::gpk::n3u0_t			dimensions		= voxelMap.Dimensions;
	if(0 == rgba.size())
		rgba					= ::gpk::VOX_PALETTE_DEFAULT;

	::gpk::n3f2_t				vertices	[8]	= {};
	::gpk::b8_t						culled			= true;
	for(::gpk::u2_t i = 0; i < 8; ++i) {
		vertices[i]				= ::gpk::VOXEL_VERTICES[i];
		vertices[i].Scale(dimensions.Cast<::gpk::f2_t>());
		vertices[i].x			+= cameraPos.x;
		vertices[i].z			+= cameraPos.z;
		const ::gpk::f3_t				cameraDot		= (vertices[i] - cameraPos).Normalize().Dot(cameraFront);
		if(cameraDot > 0.01) {
			culled					= false;
			break;
		}
	}

	if(culled)
		return 0;

	for(::gpk::u2_t iVoxel = 0; iVoxel < voxels.size(); ++iVoxel) {
		const ::gpk::SVoxel<::gpk::u0_t>voxel			= voxels[iVoxel];
		const ::gpk::n3f2_t			voxelPos		= position + voxel.Position.Cast<::gpk::f2_t>();
		::gpk::u0_t						cellValue		= voxel.ColorIndex;
		::gpk::u0_t						cellValues	[6]	= {};
		//voxelMap.GetValue({voxel.Position.x, voxel.Position.y, voxel.Position.z}, cellValue);
		for(::gpk::u2_t iFace = 0; iFace < 6; ++iFace) {
			if(false == voxel.Limits(::gpk::VOXEL_FACE(iFace))) 
				voxelMap.GetValue((voxel.Position.Cast<::gpk::s2_t>() + ::gpk::VOXEL_DELTAS[iFace].Cast<::gpk::s2_t>()).Cast<::gpk::u0_t>(), cellValues[iFace]);
		}

		if(0 == cellValue)
			continue;

		if((voxelPos - cameraPos).Normalize().Dot(cameraFront) <= 0.5)
			continue;

		const ::gpk::rgbaf			cellColor		= {rgba[voxel.ColorIndex ? voxel.ColorIndex - 1 : 0]};
		::gpk::b8_t						renderFaces	[6]	= {};
		::gpk::b8_t						hasFace			= false;
		for(::gpk::u2_t iFace = 0; iFace < 6; ++iFace) {
			::gpk::bgra					color			= rgba[cellValues[iFace] ? cellValues[iFace] - 1 : 0];
			if(0 == cellValues[iFace] || color.a < 0xFF)
				hasFace = (renderFaces[iFace] = cameraFront.Dot(::gpk::VOXEL_NORMALS[iFace]) <= 0.35) || hasFace;
		}

		if(false == hasFace)
			continue;

		::gpk::n3f2_t				voxelCenter			= voxelPos + ::gpk::n3f2_t{.5f, .5f, .5f};
		const ::gpk::f3_t				lightFactorDistance	= ::gpk::clamped(1.0 - (lightPosition - voxelCenter).Length() * .001, 0.0, 1.0);
		const ::gpk::f3_t				lightFactorAmbient	= .075;
		const ::gpk::rgbaf			colorAmbient		= cellColor * lightFactorAmbient;

		for(::gpk::u2_t iFace = 0; iFace < 6; ++iFace) {
			if(false == renderFaces[iFace]) 
				continue;

			drawVoxelFace(iFace, voxelPos, voxelCenter, cellColor, mVP, nearFar, lightPosition, lightFactorDistance, colorAmbient, pixelCache);
		}
	}
	return 0;
}

struct SCamera {
	::gpk::n3f2_t			Position, Target;
};

::gpk::error_t			draw		(::SApplication& app)	{	// --- This function will draw some coloured symbols in each cell of the ASCII screen.
	::gpk::SFramework				& framework			= app.Framework;

	::gpk::pobj<::gpk::rtbgra8d32>	backBuffer		= app.BackBuffer;
	if(backBuffer.get_ref() && backBuffer.get_ref()->References > 2)
		return 0;

	backBuffer->resize(framework.RootWindow.Size);
	backBuffer->Color.View.fill(0x3060C0);
	memset(backBuffer->DepthStencil.begin(), (::gpk::u2_t)-1, backBuffer->DepthStencil.View.byte_count());

	::gpk::m4f32					projection									= {};
	::gpk::m4f32					viewMatrix									= {};
	projection.Identity();
	::gpk::SFrameInfo				& frameInfo									= framework.FrameInfo;
	const ::gpk::n3f2_t				tilt										= {10, };	// ? cam't remember what is this. Radians? Eulers?
	const ::gpk::n3f2_t				rotation									= {0, (::gpk::f2_t)frameInfo.FrameMeter.FrameNumber / 100, 0};

	::gpk::minmaxf2_t				nearFar										= {0.1f , 1000.0f};

	stacxpr const ::gpk::n3f2_t		cameraUp									= {0, 1, 0};	// ? cam't remember what is this. Radians? Eulers?
	::SCamera						camera										= {{100, 50, 0}, {25, 0, 25}};
	//camera.Position *= 2.0f;
	::gpk::n3f2_t					lightPos									= {150, 50, 0};
	static ::gpk::f2_t					cameraRotation								= 0;
	cameraRotation				+= (::gpk::f2_t)framework.RootWindow.Input->MouseCurrent.Deltas.x / 5.0f;
	//camera.Position	.RotateY(cameraRotation);
	camera.Position	.RotateY(frameInfo.Seconds.Total * 0.1f);
	camera.Position.y *= (::gpk::f2_t)fabs(sin(frameInfo.Seconds.Total * .1f));
	//camera.Position	.RotateX(frameInfo.Microseconds.Total / 10000000.0f);
	lightPos		.RotateY(frameInfo.Seconds.Total * 1.f);

	viewMatrix.LookAt(camera.Position, camera.Target, cameraUp);
	const ::gpk::n2u2_t				& offscreenMetrics							= backBuffer->metrics();
	projection.FieldOfView(.25 * ::gpk::math_pi, offscreenMetrics.x / (::gpk::f3_t)offscreenMetrics.y, nearFar);
	projection					= viewMatrix * projection;
	lightPos.x					+= 100;
	lightPos.y					*= (::gpk::f2_t)fabs(sin(frameInfo.Seconds.Total * .1f));

	const ::gpk::n2u1_t				screenCenter				= {(::gpk::u1_t)(offscreenMetrics.x / 2), (::gpk::u1_t)(offscreenMetrics.y / 2)};
	::gpk::m4f32					viewport									= {};
	viewport.ViewportLH(offscreenMetrics.Cast<::gpk::u1_t>());
	projection					= projection * viewport;

	::gpk::n3f2_t					cameraFront					= (camera.Target - camera.Position).Normalize();

	::gpk::s2_t							zOffset						= 0;
	::gpk::s2_t							xOffset						= 0;

	::SFragmentCache				pixelCache;
	pixelCache.TargetPixels		= backBuffer->Color;
	pixelCache.TargetDepth		= backBuffer->DepthStencil;
	::gpk::b8_t							drawFromSource				= true;
	for(::gpk::u2_t iModel = 0; iModel < app.VOXModelMaps.size(); ++iModel) {
		const ::gpk::SVoxelMap<::gpk::u0_t>	& voxelMap					= app.VOXModelMaps[iModel];
		const ::gpk::n3f2_t				position					= {(::gpk::f2_t)xOffset, 0.0f, (::gpk::f2_t)zOffset};
		if(drawFromSource) 
			::drawVoxelModel(voxelMap, position, projection, nearFar, camera.Position, cameraFront, lightPos, pixelCache);
		else {
			const ::gpk::SVoxelGeometry		& voxelModel					= app.VOXModels[iModel];
			::drawVoxelModel(voxelModel, position, projection, lightPos, pixelCache);
		}

		if(zOffset < 300) 
			zOffset						+= voxelMap.Dimensions.z + 4;
		else {
			xOffset						+= ::gpk::max(::gpk::u1_t(voxelMap.Dimensions.x), ::gpk::u1_t(30));
			zOffset						= 0;
		}
	}

	//::gpk::grid_mirror_y(framework.MainDisplayOffscreen->Color.View, backBuffer->Color.View);
	::std::swap(framework.RootWindow.BackBuffer, app.BackBuffer);
	//------------------------------------------------
	return 0;
}

