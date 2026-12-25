#include "gpk_bitmap_target.h"
#include "gpk_ro_rsw.h"
#include "gpk_dialog_controls.h"
#include "gpk_scene.h"
#include "gpk_ro_gnd.h"
#include "gpk_line3.h"


namespace gpk
{
	template<typename _tCoord>
	static	::gpk::error_t	drawTriangle
		( ::gpk::gu32					& targetDepth
		, const ::gpk::minmaxf2_t		& fNearFar
		, const ::gpk::tri3<_tCoord>	& triangle
		, ::gpk::apod<::gpk::n2s1_t>		& out_Points
		, ::gpk::apod<::gpk::trif32>	& triangleWeights
		) {
		::gpk::s2_t						pixelsDrawn			= 0;
		const ::gpk::n2u2_t			& _targetMetrics	= targetDepth.metrics();
		::gpk::n2f2_t				areaMin				= {(::gpk::f2_t)::gpk::min(::gpk::min(triangle.A.x, triangle.B.x), triangle.C.x), (::gpk::f2_t)::gpk::min(::gpk::min(triangle.A.y, triangle.B.y), triangle.C.y)};
		::gpk::n2f2_t				areaMax				= {(::gpk::f2_t)::gpk::max(::gpk::max(triangle.A.x, triangle.B.x), triangle.C.x), (::gpk::f2_t)::gpk::max(::gpk::max(triangle.A.y, triangle.B.y), triangle.C.y)};
		const ::gpk::f2_t					xStop				= ::gpk::min(areaMax.x, (::gpk::f2_t)_targetMetrics.x);
		for(::gpk::f2_t y = ::gpk::max(areaMin.y, 0.f), yStop = ::gpk::min(areaMax.y, (::gpk::f2_t)_targetMetrics.y); y < yStop; ++y)
		for(::gpk::f2_t x = ::gpk::max(areaMin.x, 0.f); x < xStop; ++x) {
			const ::gpk::n2s2_t			cellCurrent			= {(::gpk::s2_t)x, (::gpk::s2_t)y};
			const ::gpk::tri2i32		triangle2D			=
				{ {(::gpk::s2_t)triangle.A.x, (::gpk::s2_t)triangle.A.y}
				, {(::gpk::s2_t)triangle.B.x, (::gpk::s2_t)triangle.B.y}
				, {(::gpk::s2_t)triangle.C.x, (::gpk::s2_t)triangle.C.y}
				};
			{
				::gpk::s2_t						w0					= ::gpk::orient2d({triangle2D.B, triangle2D.A}, cellCurrent);	// Determine barycentric coordinates
				::gpk::s2_t						w1					= ::gpk::orient2d({triangle2D.C, triangle2D.B}, cellCurrent);
				::gpk::s2_t						w2					= ::gpk::orient2d({triangle2D.A, triangle2D.C}, cellCurrent);
				if(w0 <= -1 || w1 <= -1 || w2 <= -1) // ---- If p is on or inside all edges, render pixel.
					continue;
			}
			const ::gpk::n2<::gpk::f2_t>		cellCurrentF								= {x, y};
			::gpk::tri<::gpk::f2_t>			proportions									=
				{ ::gpk::orient2d3d({triangle.C, triangle.B}, cellCurrentF)	// notice how having to type "template" every time before "Cast" totally defeats the purpose of the template. I really find this rule very stupid and there is no situation in which the compiler is unable to resolve it from the code it already has.
				, ::gpk::orient2d3d({triangle.A, triangle.C}, cellCurrentF)
				, ::gpk::orient2d3d({triangle.B, triangle.A}, cellCurrentF)	// Determine barycentric coordinates
				};
			::gpk::f2_t						proportABC									= proportions.A + proportions.B + proportions.C; //(w0, w1, w2)
			if(proportABC <= 0)
				continue;
			proportions.A					/= proportABC;
			proportions.B					/= proportABC;
			proportions.C					= 1.0f - (proportions.A + proportions.B);
			::gpk::f2_t						finalZ
				= triangle.A.z * proportions.A
				+ triangle.B.z * proportions.B
				+ triangle.C.z * proportions.C
				;
			::gpk::f2_t																depth										= ::gpk::f2_t((finalZ - fNearFar.Min) / (fNearFar.Max - fNearFar.Min));
			if(depth >= 1 || depth <= 0) // discard from depth planes
				continue;
			::gpk::u2_t															finalDepth									= (::gpk::u2_t)(depth * 0x00FFFFFFU);
			if (targetDepth[(::gpk::u2_t)y][(::gpk::u2_t)x] > (::gpk::u2_t)finalDepth) { // check against depth buffer
				targetDepth[(::gpk::u2_t)y][(::gpk::u2_t)x]							= finalDepth;
				triangleWeights.push_back({proportions.A, proportions.B, proportions.C});
				out_Points.push_back(cellCurrent.Cast<::gpk::s1_t>());
				++pixelsDrawn;
			}
		}
		return pixelsDrawn;
	}
}
					::gpk::error_t										drawPixelGND
	( ::gpk::SRenderCache		& renderCache
	, ::gpk::bgra				& targetColorCell
	, const ::gpk::trif32		& pixelWeights
	, const ::gpk::tri3f32		& positions
	, const ::gpk::tri2f32		& uvs
	, const ::gpk::g8bgra		& textureColors
	, ::gpk::s2_t					iTriangle
	, const ::gpk::n3f3_t		& lightDir
	, const ::gpk::rgbaf		& diffuseColor
	, const ::gpk::rgbaf		& ambientColor
	, const ::gpk::view<const ::gpk::SLightInfoRSW>	& lights
	) {	// --- This function will draw some coloured symbols in each cell of the ASCII screen.
	const ::gpk::tri3<::gpk::f2_t>												& normals									= renderCache.TransformedNormalsVertex[iTriangle];
	::gpk::tri3<::gpk::f3_t>													weightedNormals								=
		{ normals.A.Cast<::gpk::f3_t>() * pixelWeights.A
		, normals.B.Cast<::gpk::f3_t>() * pixelWeights.B
		, normals.C.Cast<::gpk::f3_t>() * pixelWeights.C
		};
	const ::gpk::n3<::gpk::f3_t>												interpolatedNormal							= (weightedNormals.A + weightedNormals.B + weightedNormals.C).Normalize();
	::gpk::rgbaf															directionalColor							= diffuseColor * interpolatedNormal.Dot(lightDir);
	const ::gpk::n2<::gpk::u2_t>												textureMetrics								= textureColors.metrics();
	const ::gpk::n2<::gpk::f3_t>												uv											=
		{ uvs.A.x * pixelWeights.A + uvs.B.x * pixelWeights.B + uvs.C.x * pixelWeights.C
		, uvs.A.y * pixelWeights.A + uvs.B.y * pixelWeights.B + uvs.C.y * pixelWeights.C
		};
	const ::gpk::tri3<::gpk::f3_t>												weightedPositions							=
		{ positions.A.Cast<::gpk::f3_t>() * pixelWeights.A
		, positions.B.Cast<::gpk::f3_t>() * pixelWeights.B
		, positions.C.Cast<::gpk::f3_t>() * pixelWeights.C
		};

	const ::gpk::n3<::gpk::f3_t>												interpolatedPosition						= weightedPositions.A + weightedPositions.B + weightedPositions.C;
	::gpk::bgra															interpolatedBGRA;
	::gpk::rgbaf															lightColor									= {0, 0, 0, 1}; //((::gpk::RED * pixelWeights.A) + (::gpk::GREEN * pixelWeights.B) + (::gpk::BLUE * pixelWeights.C));
	if( 0 == textureMetrics.x
	 ||	0 == textureMetrics.y
	 ) {
		for(::gpk::u2_t iLight = 0; iLight < lights.size(); ++iLight) {
			const ::gpk::SLightInfoRSW													& rswLight									= lights[iLight];
			::gpk::n3f2_t														rswColor									= rswLight.Color * (1.0 - (rswLight.Position.Cast<::gpk::f3_t>() - interpolatedPosition).Length() / 10.0);
			lightColor																+= ::gpk::rgbaf(rswColor.x, rswColor.y, rswColor.z, 1.0f) / 2.0;
		}
		interpolatedBGRA														= (directionalColor + lightColor + (ambientColor / 2.0)).Clamp();
	}
	else {
		const ::gpk::n2<::gpk::s2_t>												uvcoords									=
			{ (::gpk::s2_t)((::gpk::u2_t)(uv.x * textureMetrics.x) % textureMetrics.x)
			, (::gpk::s2_t)((::gpk::u2_t)(uv.y * textureMetrics.y) % textureMetrics.y)
			};
		const ::gpk::rgbaf													& srcTexel									= textureColors[uvcoords.y][uvcoords.x];
		if (srcTexel == ::gpk::rgbaf{ ::gpk::bgra{0xFF, 0, 0xFF, 0xFF} })
			return 1;
		for(::gpk::u2_t iLight = 0, lightCount = lights.size(); iLight < lightCount; ++iLight) {
			const ::gpk::SLightInfoRSW													& rswLight									= lights[rand() % lights.size()];
			::gpk::f3_t																		distFactor									= 1.0 - (rswLight.Position.Cast<::gpk::f3_t>() - interpolatedPosition).Length() / 10.0;
			if(distFactor > 0) {
				::gpk::n3f2_t														rswColor									= rswLight.Color * distFactor;
				lightColor																+= srcTexel * ::gpk::rgbaf(rswColor.x, rswColor.y, rswColor.z, 1.0f) / 2.0;
			}
		}
		interpolatedBGRA														= (srcTexel * directionalColor + lightColor + srcTexel * (ambientColor / 2.0)).Clamp();
	}
	if( targetColorCell == interpolatedBGRA )
		return 1;

	targetColorCell															= interpolatedBGRA;
	return 0;
}

static				::gpk::error_t										transformTriangles
	( const ::gpk::view<::gpk::tri<::gpk::u2_t>>	& vertexIndexList
	, const ::gpk::view<::gpk::n3f2_t>				& vertices
	, const ::gpk::minmaxf2_t									& nearFar
	, const ::gpk::m4<::gpk::f2_t>									& xWorld
	, const ::gpk::m4<::gpk::f2_t>									& xWV
	, const ::gpk::m4<::gpk::f2_t>									& xProjection
	, const ::gpk::n2<::gpk::s2_t>									& targetMetrics
	, ::gpk::SRenderCache											& out_transformed
	) {	// --- This function will draw some coloured symbols in each cell of the ASCII screen.
	for(::gpk::u2_t iTriangle = 0, triCount = vertexIndexList.size(); iTriangle < triCount; ++iTriangle) {
		const ::gpk::tri<::gpk::u2_t>										& vertexIndices								= vertexIndexList[iTriangle];
		::gpk::tri3<::gpk::f2_t>													triangle3DWorld								=
			{	vertices[vertexIndices.A]
			,	vertices[vertexIndices.B]
			,	vertices[vertexIndices.C]
			};
		::gpk::tri3<::gpk::f2_t>													transformedTriangle3D						= triangle3DWorld;
		::gpk::transform(transformedTriangle3D, xWV);
		// Check against far and near planes
		if(transformedTriangle3D.CulledZSpecial(nearFar))
			continue;
		::gpk::f2_t																		oldzA										= transformedTriangle3D.A.z;
		::gpk::f2_t																		oldzB										= transformedTriangle3D.B.z;
		::gpk::f2_t																		oldzC										= transformedTriangle3D.C.z;
		::gpk::transform(transformedTriangle3D, xProjection);
		transformedTriangle3D.A.z												= oldzA;
		transformedTriangle3D.B.z												= oldzB;
		transformedTriangle3D.C.z												= oldzC;
		// Check against screen limits
		if(transformedTriangle3D.CulledX({0, (::gpk::f2_t)targetMetrics.x})) continue;
		if(transformedTriangle3D.CulledY({0, (::gpk::f2_t)targetMetrics.y})) continue;
		gpk_necall(out_transformed.Triangle3dToDraw		.push_back(transformedTriangle3D)	, "Out of memory?");

		::gpk::transform(triangle3DWorld, xWorld);
		gpk_necall(out_transformed.Triangle3dWorld		.push_back(triangle3DWorld)			, "Out of memory?");
		gpk_necall(out_transformed.Triangle3dIndices	.push_back(iTriangle)				, "Out of memory?");
	}
	return 0;
}

static				::gpk::error_t										transformNormals
	( const ::gpk::view<::gpk::tri<::gpk::u2_t>>	& vertexIndexList
	, const ::gpk::view<::gpk::n3f2_t>				& normals
	, const ::gpk::m4<::gpk::f2_t>									& xWorld
	, ::gpk::SRenderCache											& renderCache
	) {	// --- This function will draw some coloured symbols in each cell of the ASCII screen.
		for(::gpk::u2_t iTriangle = 0, triCount = renderCache.Triangle3dIndices.size(); iTriangle < triCount; ++iTriangle) { // transform normals
			const ::gpk::tri<::gpk::u2_t>										& vertexIndices								= vertexIndexList[renderCache.Triangle3dIndices[iTriangle]];
			::gpk::tri3<::gpk::f2_t>													triangle3DWorldNormals						=
				{ normals[vertexIndices.A]
				, normals[vertexIndices.B]
				, normals[vertexIndices.C]
				};
			::gpk::tri3<::gpk::f2_t>													& vertNormalsTri							= renderCache.TransformedNormalsVertex[iTriangle];
			vertNormalsTri.A														= xWorld.TransformDirection(normals[vertexIndices.A]).Normalize(); // gndNode.Normals[vertexIndices.A]; //
			vertNormalsTri.B														= xWorld.TransformDirection(normals[vertexIndices.B]).Normalize(); // gndNode.Normals[vertexIndices.B]; //
			vertNormalsTri.C														= xWorld.TransformDirection(normals[vertexIndices.C]).Normalize(); // gndNode.Normals[vertexIndices.C]; //
			//vertNormalsTri.A.y *= -1;
			//vertNormalsTri.B.y *= -1;
			//vertNormalsTri.C.y *= -1;
		}

	return 0;
}

static	::gpk::error_t		drawTriangles
	( const ::gpk::view<::gpk::triu32>				& vertexIndexList
	, const ::gpk::view<::gpk::n3f2_t>				& vertices
	, const ::gpk::view<::gpk::n2f2_t>				& uvs
	, const ::gpk::g8bgra							& textureView
	, const ::gpk::minmaxf2_t						& nearFar
	, const ::gpk::n3f2_t							& lightDir
	, ::gpk::SRenderCache							& renderCache
	, ::gpk::gu32									& targetDepthView
	, ::gpk::g8bgra									& targetView
	, const ::gpk::rgbaf							& diffuseColor
	, const ::gpk::rgbaf							& ambientColor
	, const ::gpk::view<const ::gpk::SLightInfoRSW>	& lights
	, ::gpk::u2_t										* pixelsDrawn
	, ::gpk::u2_t										* pixelsSkipped
	, ::gpk::b8_t											wireframe
	) {	// ---
		//const ::gpk::n3f32			& lightDir									= app.LightDirection;
		for(::gpk::u2_t iTriangle = 0, triCount = renderCache.Triangle3dIndices.size(); iTriangle < triCount; ++iTriangle) { //
			renderCache.TrianglePixelCoords.clear();
			renderCache.TrianglePixelWeights.clear();
			const ::gpk::tri3<::gpk::f2_t>												& tri3DToDraw								= renderCache.Triangle3dToDraw[iTriangle];
			es_if(errored(::gpk::drawTriangle(targetDepthView, nearFar, tri3DToDraw, renderCache.TrianglePixelCoords, renderCache.TrianglePixelWeights)));
			++renderCache.TrianglesDrawn;
			const ::gpk::tri<::gpk::u2_t>										& vertexIndices								= vertexIndexList[renderCache.Triangle3dIndices[iTriangle]];
			const ::gpk::tri3<::gpk::f2_t>												triangle3DPositions							=
				{ vertices[vertexIndices.A]
				, vertices[vertexIndices.B]
				, vertices[vertexIndices.C]
				};
			const ::gpk::tri2<::gpk::f2_t>												triangle3DUVs								=
				{ uvs[vertexIndices.A]
				, uvs[vertexIndices.B]
				, uvs[vertexIndices.C]
				};

			for(::gpk::u2_t iPixel = 0, pixCount = renderCache.TrianglePixelCoords.size(); iPixel < pixCount; ++iPixel) {
				const ::gpk::n2<::gpk::s1_t>												& pixelCoord								= renderCache.TrianglePixelCoords	[iPixel];
				const ::gpk::tri<::gpk::f2_t>												& pixelWeights								= renderCache.TrianglePixelWeights	[iPixel];
				if(false == wireframe) {
					if(0 == ::drawPixelGND(renderCache, targetView[pixelCoord.y][pixelCoord.x], pixelWeights, triangle3DPositions, triangle3DUVs, textureView, iTriangle, lightDir.Cast<::gpk::f3_t>(), diffuseColor, ambientColor, ::gpk::view<const ::gpk::SLightInfoRSW>{lights.begin(), ::gpk::min(lights.size(), 8U)}))
						++*pixelsDrawn;
					else
						++*pixelsSkipped;
				}
			}
			if(wireframe) {
				es_if(errored(::gpk::drawLine(targetView.metrics().Cast<::gpk::u1_t>(), ::gpk::line3<::gpk::f2_t>{renderCache.Triangle3dToDraw[iTriangle].A, renderCache.Triangle3dToDraw[iTriangle].B}, renderCache.WireframePixelCoords)));
				es_if(errored(::gpk::drawLine(targetView.metrics().Cast<::gpk::u1_t>(), ::gpk::line3<::gpk::f2_t>{renderCache.Triangle3dToDraw[iTriangle].B, renderCache.Triangle3dToDraw[iTriangle].C}, renderCache.WireframePixelCoords)));
				es_if(errored(::gpk::drawLine(targetView.metrics().Cast<::gpk::u1_t>(), ::gpk::line3<::gpk::f2_t>{renderCache.Triangle3dToDraw[iTriangle].C, renderCache.Triangle3dToDraw[iTriangle].A}, renderCache.WireframePixelCoords)));
			}
		}
	return 0;
}

					::gpk::error_t										updateTransforms							(::gpk::SSceneTransforms & transforms, ::gpk::SSceneCamera& camera, ::gpk::n2<::gpk::u2_t> targetMetrics)											{	// --- This function will draw some coloured symbols in each cell of the ASCII screen.
	::gpk::m4<::gpk::f2_t>														& finalProjection							= transforms.FinalProjection	;
	::gpk::m4<::gpk::f2_t>														& fieldOfView								= transforms.FieldOfView		;
	::gpk::m4<::gpk::f2_t>														& mviewport									= transforms.Viewport			;
	fieldOfView.FieldOfView(camera.Angle * ::gpk::math_pi, targetMetrics.x / (::gpk::f3_t)targetMetrics.y, camera.NearFar);
	mviewport.ViewportRH(targetMetrics.Cast<::gpk::u1_t>());
	const ::gpk::n2<::gpk::s2_t>												screenCenter								= {(::gpk::s2_t)targetMetrics.x / 2, (::gpk::s2_t)targetMetrics.y / 2};
	finalProjection															= fieldOfView * mviewport;
	transforms.FinalProjectionInverse										= finalProjection.GetInverse();

	::gpk::m4<::gpk::f2_t>														& viewMatrix								= transforms.View;
	::gpk::SCameraVectors														& cameraVectors								= camera.Vectors;
	cameraVectors.Up														= {0, 1, 0};
	cameraVectors.Front														= (camera.Points.Target - camera.Points.Position).Normalize();
	cameraVectors.Right														= cameraVectors.Up		.Cross(cameraVectors.Front).Normalize();
	cameraVectors.Up														= cameraVectors.Front	.Cross(cameraVectors.Right).Normalize();
	viewMatrix.View3D(camera.Points.Position, cameraVectors.Right, cameraVectors.Up, cameraVectors.Front);
	//viewMatrix.LookAt(camera.Points.Position, {(app.GNDData.Metrics.Size.x / 2.0f), 0, -(app.GNDData.Metrics.Size.y / 2.0f)}, {0, 1, 0});
	return 0;
}

					::gpk::error_t										drawGND
	( ::gpk::SRenderCache							& renderCache
	, ::gpk::SSceneTransforms						& transforms
	, ::gpk::SSceneCamera							& camera
	, ::gpk::rtbgra8d32								& target
	, const ::gpk::SModelPivot<::gpk::f2_t>				& modelPivot
	, const ::gpk::n3f2_t							& lightDir
	, const ::gpk::SModelGND						& modelGND
	, const ::gpk::SRSWWorldLight					& directionalLight
	, const ::gpk::view<const ::gpk::img8bgra>		& textures
	, const ::gpk::view<const ::gpk::SLightInfoRSW>	& lights
	, ::gpk::b8_t											wireframe
	) {	// --- This function will draw some coloured symbols in each cell of the ASCII screen.
	::gpk::g8bgra											& offscreen									= target.Color.View;
	const ::gpk::n2<::gpk::u2_t>												& offscreenMetrics							= offscreen.metrics();
	::updateTransforms(transforms, camera, offscreenMetrics);

	const ::gpk::m4<::gpk::f2_t>												& projection								= transforms.FinalProjection	;
	const ::gpk::m4<::gpk::f2_t>												& viewMatrix								= transforms.View				;

	::gpk::m4<::gpk::f2_t>														xRotation									= {};
	xRotation.Identity();
	::gpk::m4<::gpk::f2_t>														xWorld										= {};
	xWorld.Identity();
	const ::gpk::minmaxf2_t														& nearFar									= camera.NearFar;
	::gpk::u2_t																	& pixelsDrawn								= renderCache.PixelsDrawn	= 0;
	::gpk::u2_t																	& pixelsSkipped								= renderCache.PixelsSkipped	= 0;
	renderCache.WireframePixelCoords.clear();
	renderCache.TrianglesDrawn												= 0;
	const ::gpk::rgbaf													ambient										= {directionalLight.Ambient.x, directionalLight.Ambient.y, directionalLight.Ambient.z, 1};
	const ::gpk::rgbaf													diffuse										= {directionalLight.Diffuse.x, directionalLight.Diffuse.y, directionalLight.Diffuse.z, 1};
	xWorld		.Scale			(modelPivot.Scale, true);
	xRotation	.Identity();
	xRotation	.SetOrientation	(modelPivot.Orientation);
	xWorld																	= xWorld * xRotation;
	xWorld		.SetTranslation	(modelPivot.Position, false);
	for(::gpk::u2_t iGNDTexture = 0; iGNDTexture < textures.size(); ++iGNDTexture) {
		for(::gpk::u2_t iFacingDirection = 0; iFacingDirection < 6; ++iFacingDirection) {
			const ::gpk::g8bgra									& gndNodeTexture							= textures[iGNDTexture].View;
			const ::gpk::SModelNodeGND													& gndNode									= modelGND.Nodes[textures.size() * iFacingDirection + iGNDTexture];
			::gpk::clear
				( renderCache.Triangle3dWorld
				, renderCache.Triangle3dToDraw
				, renderCache.Triangle3dIndices
				);
			const ::gpk::m4<::gpk::f2_t>												xWV											= xWorld * viewMatrix;
			transformTriangles	(gndNode.VertexIndices, gndNode.Vertices, nearFar, xWorld, xWV, projection, offscreenMetrics.Cast<::gpk::s2_t>(), renderCache);
			gpk_necall(renderCache.TransformedNormalsVertex.resize(renderCache.Triangle3dIndices.size()), "Out of memory?");
			transformNormals	(gndNode.VertexIndices, gndNode.Normals, xWorld, renderCache);
			drawTriangles		(gndNode.VertexIndices, gndNode.Vertices, gndNode.UVs, gndNodeTexture, nearFar, lightDir, renderCache, target.DepthStencil.View, offscreen, diffuse, ambient, lights, &pixelsDrawn, &pixelsSkipped, wireframe);
		}
	}

	static	const ::gpk::bgra												color										= ::gpk::YELLOW;
	for(::gpk::u2_t iPixel = 0, pixCount = renderCache.WireframePixelCoords.size(); iPixel < pixCount; ++iPixel) {
		const ::gpk::n2<::gpk::s1_t>												& pixelCoord								= renderCache.WireframePixelCoords[iPixel];
		if( offscreen[pixelCoord.y][pixelCoord.x] != color ) {
			offscreen[pixelCoord.y][pixelCoord.x]								= color;
			++pixelsDrawn;
		}
		else
			++pixelsSkipped;
	}
	return (::gpk::error_t)pixelsDrawn;
}
