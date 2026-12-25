#include "solarsystem.h"
#include "gpk_geometry_draw.h"
#include "gpk_png.h"
#include "gpk_array_ptr.h"
#include "gpk_stl.h"
#include "gpk_geometry_buffers.h"

#include <cstring>
#include <cstdint>
#include <algorithm>

#if defined(GPK_WINDOWS)
#	include <Windows.h>
#endif
#include "gpk_raster_lh.h"

//static	::gpk::error_t	geometryBuildFromSTL			(const ::gpk::SSTLFile & stlFile, ::gpk::SGeometryTriangles & geometry) {
//	geometry.Triangles		.resize(stlFile.Triangles.size());
//	geometry.Normals		.resize(stlFile.Triangles.size());
//	geometry.TextureCoords	.resize(stlFile.Triangles.size());
//	for(uint32_t iTriangle = 0; iTriangle < stlFile.Triangles.size(); ++iTriangle) {
//		geometry.Normals		[iTriangle] = {stlFile.Triangles[iTriangle].Normal, stlFile.Triangles[iTriangle].Normal, stlFile.Triangles[iTriangle].Normal};
//		geometry.Triangles		[iTriangle] = stlFile.Triangles[iTriangle].Triangle;
//		geometry.TextureCoords	[iTriangle] = {};
//	}
//	return 0;
//}

static	::gpk::error_t	drawDebris			(::gpk::g8bgra targetPixels, ::ssg::SDebris & debris, const ::gpk::m4<::gpk::f2_t> & matrixVPV, ::gpk::gu32 depthBuffer)	{
	::gpk::apod<::gpk::n2s2_t>	pixelCoords;
	for(::gpk::u2_t iParticle = 0; iParticle < debris.Brightness.size(); ++iParticle) {
		::gpk::rgbaf				colorShot			= debris.Colors[iParticle % ::gpk::size(debris.Colors)];
		::gpk::n3f2_t				starPos				= debris.Particles.Position[iParticle];
		starPos					= matrixVPV.Transform(starPos);
		const ::gpk::n2s2_t			pixelCoord			= {(::gpk::s2_t)starPos.x, (::gpk::s2_t)starPos.y};
		if( pixelCoord.y < 0 || pixelCoord.y >= (::gpk::s2_t)targetPixels.metrics().y
		 || pixelCoord.x < 0 || pixelCoord.x >= (::gpk::s2_t)targetPixels.metrics().x
		)
			continue;
		if(starPos.z > 1 || starPos.z < 0)
			continue;
		::gpk::u2_t					depth				= ::gpk::u2_t(starPos.z * 0xFFFFFFFFU);
		if(depth > depthBuffer[pixelCoord.y][pixelCoord.x])
			continue;

		::gpk::rgbaf				starFinalColor		= colorShot * debris.Brightness[iParticle];
		starFinalColor.g		= ::gpk::max(0.0f, starFinalColor.g - (1.0f - ::gpk::min(1.0f, debris.Brightness[iParticle] * 2.5f * (1.0f / debris.Brightness.size() * iParticle * 2))));
		starFinalColor.b		= ::gpk::max(0.0f, starFinalColor.b - (1.0f - ::gpk::min(1.0f, debris.Brightness[iParticle] * 2.5f * (1.0f / debris.Brightness.size() * iParticle * 1))));
		//::gpk::setPixel(targetPixels, pixelCoord, starFinalColor);
		const ::gpk::f3_t				brightRadius		= 2.0;
		const ::gpk::f3_t				brightRadiusSquared	= brightRadius * brightRadius;
		::gpk::f3_t						brightUnit			= 1.0 / brightRadiusSquared;
		for(::gpk::s2_t y = (::gpk::s2_t)-brightRadius - 1; y < (::gpk::s2_t)brightRadius + 1; ++y)
		for(::gpk::s2_t x = (::gpk::s2_t)-brightRadius - 1; x < (::gpk::s2_t)brightRadius + 1; ++x) {
			::gpk::n2f2_t				brightPos			= {(::gpk::f2_t)x, (::gpk::f2_t)y};
			const ::gpk::f3_t				brightDistance		= brightPos.LengthSquared();
			if(brightDistance <= brightRadiusSquared) {
				::gpk::n2s2_t				blendPos			= pixelCoord + (brightPos).Cast<::gpk::s2_t>();
				if( blendPos.y < 0 || blendPos.y >= (::gpk::s2_t)targetPixels.metrics().y
				 || blendPos.x < 0 || blendPos.x >= (::gpk::s2_t)targetPixels.metrics().x
				)
					continue;
				::gpk::u2_t					& blendVal			= depthBuffer[blendPos.y][blendPos.x];
				//if(depth > blendVal)
				//	continue;
				blendVal				= depth;
				::gpk::f3_t						finalBrightness		= 1.0 - (brightDistance * brightUnit);
				::gpk::bgra					& pixelVal			= targetPixels[blendPos.y][blendPos.x];
				::gpk::rgbaf				pixelColor			= starFinalColor * finalBrightness + pixelVal;
				pixelVal				= pixelColor.Clamp();
			}
		}
	}
	return 0;
}

static	::gpk::error_t	updateEntityTransforms		(::gpk::u2_t iEntity, ::gpk::array_obj<::ssg::SEntity> & entities, ssg::SScene & scene, ::gpk::SRigidBodyIntegrator & bodies)	{
	const ssg::SEntity			& entity					= entities[iEntity];
	if(-1 == entity.Body)
		scene.Transform[iEntity]							= (-1 == entity.Parent) ? bodies.MatrixIdentity4 : scene.Transform[entity.Parent];
	else {
		if(-1 == entity.Parent)
			bodies.GetTransform(entity.Body, scene.Transform[iEntity]);
		else {
			::gpk::m4<::gpk::f2_t>									matrixBody					= {};
			bodies.GetTransform(entity.Body, matrixBody);
			scene.Transform[iEntity]							= matrixBody * scene.Transform[entity.Parent];
		}
	}
	for(::gpk::u2_t iChild = 0; iChild < entity.Children.size(); ++iChild) {
		const ::gpk::u2_t											iChildEntity				= entity.Children[iChild];
		::updateEntityTransforms(iChildEntity, entities, scene, bodies);
	}
	return 0;
}

::gpk::s2_t													ssg::solarSystemUpdate			(ssg::SSolarSystemGame & solarSystem, ::gpk::f3_t secondsLastFrame, ::gpk::pobj<::gpk::rtbgra8d32> & target)	{
	// ------------------------------------------- Handle input
	::gpk::SRigidBodyIntegrator								& bodies						= solarSystem.Engine.Integrator;
	::ssg::SScene											& scene							= solarSystem.Scene;

	scene.Transform.resize(solarSystem.Entities.size());
	for(::gpk::u2_t iEntity = 0; iEntity < solarSystem.Entities.size(); ++iEntity) {
		const ::ssg::SEntity								& entity					= solarSystem.Entities[iEntity];
		if(-1 != entity.Parent)	// process root entities
			::updateEntityTransforms(iEntity, solarSystem.Entities, scene, bodies);
		else
			solarSystem.Scene.Transform[iEntity].Identity();
	}

	static ::gpk::f2_t timeScale = 1;
	// ------------------------------------------- Handle input
	::gpk::SCameraPoints									& camera					= solarSystem.Scene.Camera;
#if defined(GPK_WINDOWS)
	if(GetAsyncKeyState('Q')) camera.Position.z				-= (::gpk::f2_t)secondsLastFrame * (GetAsyncKeyState(VK_SHIFT) ? 100 : 10);
	if(GetAsyncKeyState('E')) camera.Position.z				+= (::gpk::f2_t)secondsLastFrame * (GetAsyncKeyState(VK_SHIFT) ? 100 : 10);
	if(GetAsyncKeyState('S')) camera.Position				+= camera.Position / camera.Position.Length() * (GetAsyncKeyState(VK_SHIFT) ? 100 : 2) * secondsLastFrame;
	if(GetAsyncKeyState('W')) camera.Position				-= camera.Position / camera.Position.Length() * (GetAsyncKeyState(VK_SHIFT) ? 100 : 2) * secondsLastFrame;
	if(GetAsyncKeyState('A')) camera.Position.RotateY( (GetAsyncKeyState(VK_SHIFT) ? 100 : 2) * secondsLastFrame);
	if(GetAsyncKeyState('D')) camera.Position.RotateY(-(GetAsyncKeyState(VK_SHIFT) ? 100 : 2) * secondsLastFrame);
	if(GetAsyncKeyState('0')) { ; camera.Target = scene.Transform[0 * 2].GetTranslation(); camera.Position = camera.Target + ::gpk::n3f2_t{scene.Pivot[solarSystem.Entities[0 * 2].Model].Scale.x * 10, 0, 0}; }
	if(GetAsyncKeyState('1')) { ; camera.Target = scene.Transform[1 * 2].GetTranslation(); camera.Position = camera.Target + ::gpk::n3f2_t{scene.Pivot[solarSystem.Entities[1 * 2].Model].Scale.x * 10, 0, 0}; }
	if(GetAsyncKeyState('2')) { ; camera.Target = scene.Transform[2 * 2].GetTranslation(); camera.Position = camera.Target + ::gpk::n3f2_t{scene.Pivot[solarSystem.Entities[2 * 2].Model].Scale.x * 10, 0, 0}; }
	if(GetAsyncKeyState('3')) { ; camera.Target = scene.Transform[3 * 2].GetTranslation(); camera.Position = camera.Target + ::gpk::n3f2_t{scene.Pivot[solarSystem.Entities[3 * 2].Model].Scale.x * 10, 0, 0}; }
	if(GetAsyncKeyState('4')) { ; camera.Target = scene.Transform[4 * 2].GetTranslation(); camera.Position = camera.Target + ::gpk::n3f2_t{scene.Pivot[solarSystem.Entities[4 * 2].Model].Scale.x * 10, 0, 0}; }
	if(GetAsyncKeyState('5')) { ; camera.Target = scene.Transform[5 * 2].GetTranslation(); camera.Position = camera.Target + ::gpk::n3f2_t{scene.Pivot[solarSystem.Entities[5 * 2].Model].Scale.x * 10, 0, 0}; }
	if(GetAsyncKeyState('6')) { ; camera.Target = scene.Transform[6 * 2].GetTranslation(); camera.Position = camera.Target + ::gpk::n3f2_t{scene.Pivot[solarSystem.Entities[6 * 2].Model].Scale.x * 10, 0, 0}; }
	if(GetAsyncKeyState('7')) { ; camera.Target = scene.Transform[7 * 2].GetTranslation(); camera.Position = camera.Target + ::gpk::n3f2_t{scene.Pivot[solarSystem.Entities[7 * 2].Model].Scale.x * 10, 0, 0}; }
	if(GetAsyncKeyState('8')) { ; camera.Target = scene.Transform[8 * 2].GetTranslation(); camera.Position = camera.Target + ::gpk::n3f2_t{scene.Pivot[solarSystem.Entities[8 * 2].Model].Scale.x * 10, 0, 0}; }
	if(GetAsyncKeyState('9')) { ; camera.Target = scene.Transform[9 * 2].GetTranslation(); camera.Position = camera.Target + ::gpk::n3f2_t{scene.Pivot[solarSystem.Entities[9 * 2].Model].Scale.x * 10, 0, 0}; }
	if(GetAsyncKeyState(VK_SUBTRACT))	{ timeScale *= .5f * (::gpk::f2_t)secondsLastFrame; }
	if(GetAsyncKeyState(VK_ADD))		{ timeScale += .1f * (::gpk::f2_t)secondsLastFrame + timeScale * .25f; }
#endif
	solarSystem.SunFire.SpawnSpherical(100, {}, 5, 1, 10);

	// Update physics
	solarSystem.SunFire.Update(secondsLastFrame * 2);
	bodies.Integrate(secondsLastFrame * timeScale);

	//------------------------------------------- Transform and Draw
	::gpk::g8bgra		targetPixels				= target->Color.View;
	memset((void*)targetPixels.begin(), 0, sizeof(::gpk::bgra) * targetPixels.size());
	::gpk::bgra							colorBackground		= {0x20, 0x8, 0x4};
	//colorBackground				+= (colorBackground * (0.5 + (0.5 / 65535 * rand())) * ((rand() % 2) ? -1 : 1)) ;
	for(::gpk::u2_t y = 0; y < targetPixels.metrics().y; ++y) // Generate noise color for planet texture
	for(::gpk::u2_t x = 0; x < targetPixels.metrics().x; ++x)
		targetPixels.begin()[y * targetPixels.metrics().x + x]	= colorBackground;

	::gpk::n3f2_t					lightVector					= camera.Position;
	lightVector.Normalize();

	::gpk::m4f32						matrixView					= {};
	::gpk::m4f32						matrixProjection			= {};
	::gpk::m4f32						matrixViewport				= {};
	stacxpr	::gpk::n3f2_t				cameraUp		= {0, 1};
	matrixView.LookAt(camera.Position, camera.Target, cameraUp);
	matrixProjection.FieldOfView(::gpk::math_pi * .25, targetPixels.metrics().x / (::gpk::f3_t)targetPixels.metrics().y, ::gpk::minmaxf2_t{0.1f, 10000.0f});
	matrixViewport.ViewportLH(targetPixels.metrics().Cast<::gpk::u1_t>());
	matrixView											*= matrixProjection;
	matrixView											*= matrixViewport;

	::gpk::apod<::gpk::n2s1_t>		pixelCoords					= {};
	::gpk::apod<::gpk::trif32>		pixelVertexWeights			= {};
	::gpk::SModelMatrices			matrices					= {};
	::gpk::gu32						depthBuffer					= target->DepthStencil.View;
	memset(depthBuffer.begin(), -1, sizeof(::gpk::u2_t) * depthBuffer.size());
	::gpk::apod<::gpk::SLight3>						lightPoints;
	::gpk::apod<::gpk::rgbaf>					lightColors;
	lightPoints.push_back({{0,0,0}, 10000});
	lightColors.push_back(::gpk::WHITE);

	for(::gpk::u2_t iEntity = 0; iEntity < solarSystem.Entities.size(); ++iEntity) {
		::gpk::m4<::gpk::f2_t>									matrixTransform				= scene.Transform[iEntity];
		const ::ssg::SEntity									& entity					= solarSystem.Entities[iEntity];
		if(-1 == entity.Model)
			continue;
		if(-1 == entity.Images)
			continue;

		matrices.Scale		.Scale			(scene.Pivot[entity.Model].Scale	, true);
		matrices.Position	.SetTranslation	(scene.Pivot[entity.Model].Position	, true);
		::gpk::gc8bgra						entityImage					= solarSystem.Images[entity.Images];
		::gpk::SGeometryBuffers				& entityGeometry			= solarSystem.Geometries[entity.Geometry];
		matrixTransform										= matrices.Scale * matrices.Position * matrixTransform;
		::gpk::m4<::gpk::f2_t>									matrixTransformView			= matrixTransform * matrixView;
		for(::gpk::u2_t iTriangle = 0; iTriangle < entityGeometry.PositionIndices.size() / 3; ++iTriangle) {
			pixelCoords			.clear();
			pixelVertexWeights	.clear();
			::gpk::drawTriangle(targetPixels, entityGeometry, iTriangle, matrixTransform, matrixTransformView, lightVector, iEntity ? ::gpk::BLACK : ::gpk::WHITE, pixelCoords, pixelVertexWeights, entityImage, lightPoints, lightColors, depthBuffer);
		}
	}


	return ::drawDebris(targetPixels, solarSystem.SunFire, matrixView, depthBuffer);
}

