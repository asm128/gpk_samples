#include "ced_demo_13_game.h"

#include "gpk_raster_lh.h"

#include <algorithm>

static constexpr	const ::gpk::u2_t					MAX_LIGHT_RANGE		= 10;

static	::gpk::s2_t											drawStars			(const ::ssg::SStars & stars, ::gpk::view_grid<::gpk::SColorBGRA> targetPixels)	{
	::gpk::SColorBGRA										colors[]			=
		{ {0xfF, 0xfF, 0xfF, }
		, {0xC0, 0xC0, 0xfF, }
		, {0xfF, 0xC0, 0xC0, }
		, {0xC0, 0xD0, 0xC0, }
		};
	for(::gpk::u2_t iStar = 0; iStar < stars.Brightness.size(); ++iStar) {
		::gpk::SCoord2<::gpk::f2_t>									starPos				= stars.Position[iStar];
		::gpk::SColorBGRA										starFinalColor		= colors[iStar % ::gpk::size(colors)] * stars.Brightness[iStar];
		::gpk::setPixel(targetPixels, starPos.Cast<::gpk::s1_t>(), starFinalColor);
		const	::gpk::s2_t											brightRadius		= 1 + (iStar % 3) + (rand() % 2);
		const	::gpk::f3_t											brightRadiusSquared	= brightRadius * (::gpk::f3_t)brightRadius;
		::gpk::f3_t													brightUnit			= 1.0 / brightRadiusSquared;
		for(::gpk::s2_t y = -brightRadius; y < brightRadius; ++y)
		for(::gpk::s2_t x = -brightRadius; x < brightRadius; ++x) {
			::gpk::SCoord2<::gpk::f2_t>									brightPos			= {(::gpk::f2_t)x, (::gpk::f2_t)y};
			const ::gpk::f3_t											brightDistance		= brightPos.LengthSquared();
			if(brightDistance <= brightRadiusSquared) {
				::gpk::SCoord2<::gpk::s1_t>									pixelPos			= (starPos + brightPos).Cast<::gpk::s1_t>();
				if( pixelPos.y >= 0 && pixelPos.y < (::gpk::s2_t)targetPixels.metrics().y
				 && pixelPos.x >= 0 && pixelPos.x < (::gpk::s2_t)targetPixels.metrics().x
 				)
					::gpk::setPixel(targetPixels, pixelPos, targetPixels[pixelPos.y][pixelPos.x] + starFinalColor * (1.0-(brightDistance * brightUnit * (1 + (rand() % 3)))));
			}
		}
	}
	return 0;
}

static	::gpk::s2_t											drawDebris
	( ::gpk::view_grid<::gpk::SColorBGRA>		targetPixels
	, const ::ssg::SDebris						& debris
	, const ::gpk::SMatrix4<::gpk::f2_t>				& matrixVPV
	, ::gpk::view_grid<::gpk::u2_t>				depthBuffer
	)	{
	for(::gpk::u2_t iParticle = 0; iParticle < debris.Brightness.size(); ++iParticle) {
		const ::gpk::SColorFloat								& colorShot			= debris.Colors[iParticle % ::gpk::size(debris.Colors)];
		::gpk::SCoord3<::gpk::f2_t>									starPos				= debris.Particles.Position[iParticle];
		starPos												= matrixVPV.Transform(starPos);
		if(starPos.z > 1 || starPos.z < 0)
			continue;
		const ::gpk::SCoord2<::gpk::s2_t>							pixelCoord			= {(::gpk::s2_t)starPos.x, (::gpk::s2_t)starPos.y};
		if( pixelCoord.y < 0 || pixelCoord.y >= (::gpk::s2_t)targetPixels.metrics().y
		 || pixelCoord.x < 0 || pixelCoord.x >= (::gpk::s2_t)targetPixels.metrics().x
		)
			continue;
		::gpk::u2_t												depth				= ::gpk::u2_t(starPos.z * 0xFFFFFFFFU);
		if(depth > depthBuffer[pixelCoord.y][pixelCoord.x])
			continue;
		::gpk::SColorFloat										starFinalColor	= colorShot * debris.Brightness[iParticle];
		starFinalColor.g									= ::gpk::max(0.0f, starFinalColor.g - (1.0f - ::gpk::min(1.0f, debris.Brightness[iParticle] * 2.5f * (1.0f / debris.Brightness.size() * iParticle * 2))));
		starFinalColor.b									= ::gpk::max(0.0f, starFinalColor.b - (1.0f - ::gpk::min(1.0f, debris.Brightness[iParticle] * 2.5f * (1.0f / debris.Brightness.size() * iParticle * 1))));
		//::gpk::setPixel(targetPixels, pixelCoord, starFinalColor);
		static constexpr	const ::gpk::f3_t						brightRadius		= 1.5;
		static constexpr	const ::gpk::f3_t						brightRadiusSquared	= brightRadius * brightRadius;
		static constexpr	const ::gpk::f3_t						brightUnit			= 1.0 / brightRadiusSquared;

		for(::gpk::s2_t y = (::gpk::s2_t)-brightRadius - 1; y < (::gpk::s2_t)brightRadius + 1; ++y)
		for(::gpk::s2_t x = (::gpk::s2_t)-brightRadius - 1; x < (::gpk::s2_t)brightRadius + 1; ++x) {
			::gpk::SCoord2<::gpk::f2_t>									brightPos			= {(::gpk::f2_t)x, (::gpk::f2_t)y};
			const ::gpk::f3_t											brightDistance		= brightPos.LengthSquared();
			if(brightDistance <= brightRadiusSquared) {
				::gpk::SCoord2<::gpk::s2_t>									blendPos			= pixelCoord + (brightPos).Cast<::gpk::s2_t>();
				if( blendPos.y < 0 || blendPos.y >= (::gpk::s2_t)targetPixels.metrics().y
				 || blendPos.x < 0 || blendPos.x >= (::gpk::s2_t)targetPixels.metrics().x
				)
					continue;
				::gpk::u2_t												& blendVal			= depthBuffer[blendPos.y][blendPos.x];
				if(depth > blendVal)
					continue;
				blendVal											= depth;
				::gpk::f3_t													finalBrightness					= 1.0-(brightDistance * brightUnit);
				::gpk::SColorBGRA										& pixelVal						= targetPixels[blendPos.y][blendPos.x];
				pixelVal											= (starFinalColor * finalBrightness + pixelVal).Clamp();
			}
		}
	}
	return 0;
}

static	::gpk::s2_t											drawShots			(::gpk::view_grid<::gpk::SColorBGRA> targetPixels, const ::ssg::SShots & shots
	, const ::gpk::SMatrix4<::gpk::f2_t>				& matrixVPV
	, ::gpk::SColorFloat						colorShot
	, const	::gpk::f3_t								brightRadius
	, const	::gpk::f3_t								intensity
	, const	::gpk::b8_t								line
	, ::gpk::view_grid<::gpk::u2_t>				depthBuffer
	, ::gpk::array_pod<::gpk::SCoord3<::gpk::f2_t>>	pixelCoordsCache
	) {
	const ::gpk::SCoord2<::gpk::s2_t>						targetMetrics			= targetPixels.metrics().Cast<::gpk::s2_t>();
	for(::gpk::u2_t iShot = 0; iShot < shots.Brightness.size(); ++iShot) {
		::gpk::f2_t													brightness			= shots.Brightness[iShot];
		pixelCoordsCache.clear();
		const ::gpk::SCoord3<::gpk::f2_t>								& starPosPrev		= shots.PositionDraw[iShot];
		const ::gpk::SCoord3<::gpk::f2_t>								& starPos			= shots.Particles.Position[iShot];
		//::gpk::SLine3<float>									raySegment			= {starPosPrev, starPos};

		::gpk::SLine3<::gpk::f2_t>									raySegment			= {starPos, starPosPrev}; //raySegmentWorld;
		raySegment.A										= matrixVPV.Transform(raySegment.A);
		raySegment.B										= matrixVPV.Transform(raySegment.B);
		if(raySegment.A.z < 0 || raySegment.A.z > 1) continue;
		if(raySegment.B.z < 0 || raySegment.B.z > 1) continue;
		if(line)
			::gpk::drawLine(targetPixels, raySegment, pixelCoordsCache, depthBuffer);
		else
			pixelCoordsCache.push_back(raySegment.B);
		const ::gpk::f3_t											pixelCoordUnit		= 1.0 / pixelCoordsCache.size();
		for(::gpk::u2_t iPixelCoord = 0, countPixelCoords = pixelCoordsCache.size(); iPixelCoord < countPixelCoords; ++iPixelCoord) {
			const ::gpk::SCoord3<::gpk::f2_t>							& pixelCoord		= pixelCoordsCache[iPixelCoord];
			if(pixelCoord.z < 0 || pixelCoord.z > 1)
				continue;
			if( pixelCoord.y < 0 || pixelCoord.y >= targetMetrics.y
			 || pixelCoord.x < 0 || pixelCoord.x >= targetMetrics.x
			)
				continue;
			targetPixels[(::gpk::u2_t)pixelCoord.y][(::gpk::u2_t)pixelCoord.x]	= colorShot;
			const ::gpk::u2_t											depth				= ::gpk::u2_t(pixelCoord.z * 0xFFFFFFFFU);
			const	::gpk::f3_t											brightRadiusSquared	= brightRadius * brightRadius;
			::gpk::f3_t													brightUnit			= 1.0 / brightRadiusSquared * brightness;
			for(::gpk::s2_t y = (::gpk::s2_t)-brightRadius, brightCount = (::gpk::s2_t)brightRadius; y < brightCount; ++y)
			for(::gpk::s2_t x = (::gpk::s2_t)-brightRadius; x < brightCount; ++x) {
				::gpk::SCoord2<::gpk::f2_t>									brightPos			= {(::gpk::f2_t)x, (::gpk::f2_t)y};
				const ::gpk::f3_t											brightDistance		= brightPos.LengthSquared();
				if(brightDistance <= brightRadiusSquared) {
					::gpk::SCoord2<::gpk::s2_t>									blendPos			= ::gpk::SCoord2<::gpk::s2_t>{(::gpk::s2_t)pixelCoord.x, (::gpk::s2_t)pixelCoord.y} + (brightPos).Cast<::gpk::s2_t>();
					if( blendPos.y < 0 || blendPos.y >= targetMetrics.y
					 || blendPos.x < 0 || blendPos.x >= targetMetrics.x
					)
						continue;
					::gpk::u2_t												& blendVal			= depthBuffer[blendPos.y][blendPos.x];
					if(depth > blendVal)
						continue;
					blendVal											= depth;
					::gpk::SColorBGRA										& pixelVal						= targetPixels[blendPos.y][blendPos.x];
					::gpk::f3_t													finalBrightness
						= line
						? (		 (brightDistance * brightUnit)) * (pixelCoordUnit * (countPixelCoords - 1 - iPixelCoord))
						: (1.0 - (brightDistance * brightUnit));
					::gpk::SColorFloat										pixelColor						= ::gpk::interpolate_linear(::gpk::SColorFloat{pixelVal}, colorShot, finalBrightness * intensity);
					pixelVal											= pixelColor.Clamp();
				}
			}
		}

	}
	return 0;
}

static	::gpk::s2_t											getLightArrays
	( const ::ssg::SSolarSystem					& solarSystem
	, ::gpk::array_pod<::gpk::SCoord3<::gpk::f2_t>>	& lightPoints
	, ::gpk::array_pod<::gpk::SColorBGRA>		& lightColors
	)						{
	::gpk::SColorBGRA										colorLightPlayer		= ::gpk::SColorBGRA{0xFF, 0xFF, 0xFF};
	::gpk::SColorBGRA										colorLightEnemy			= ::gpk::SColorBGRA{0xFF, 0xFF, 0xFF};
	for(::gpk::u2_t iShip = 0; iShip < solarSystem.Ships.size(); ++iShip) {
		const ::ssg::SShip										& ship					= solarSystem.Ships[iShip];
		lightPoints.push_back(solarSystem.ShipPhysics.Transforms[solarSystem.Entities[ship.Entity].Body].Position);
		lightColors.push_back((0 == solarSystem.Ships[iShip].Team) ? colorLightPlayer : colorLightEnemy);
		for(::gpk::u2_t iPart = 0; iPart < ship.Parts.size(); ++iPart) {
			const ::ssg::SShipPart									& shipPart				= ship.Parts[iPart];
			const ::gpk::SColorFloat								colorShot
				= (::ssg::MUNITION_TYPE_RAY		== ship.Parts[iPart].Type) ? ::gpk::SColorFloat{1.0f, 0.1f, 0.0f}
				: (::ssg::MUNITION_TYPE_SHELL	== ship.Parts[iPart].Type) ? ship.Team ? ::gpk::SColorFloat{1.0f, 0.125f, 0.25f} : ::gpk::TURQUOISE
				: (::ssg::MUNITION_TYPE_BULLET	== ship.Parts[iPart].Type) ? ::gpk::GRAY
				: ::gpk::SColorFloat{::gpk::SColorBGRA{0xFF, 0xFF, 0xFF}}
				;
			for(::gpk::u2_t iShot = 0; iShot < shipPart.Shots.Particles.Position.size(); ++iShot) {
				lightPoints.push_back(shipPart.Shots.Particles.Position[iShot]);
				lightColors.push_back(colorShot);
			}
		}
	}
	for(::gpk::u2_t iParticle = 0; iParticle < solarSystem.Debris.Particles.Position.size(); ++iParticle) {
		lightPoints.push_back(solarSystem.Debris.Particles.Position[iParticle]);
		::gpk::SColorFloat										colorShot			= solarSystem.Debris.Colors[iParticle % ::gpk::size(solarSystem.Debris.Colors)];
		lightColors.push_back(colorShot * solarSystem.Debris.Brightness[iParticle]);
	}
	return 0;
}

static	::gpk::s2_t											getLightArrays
	( const ::gpk::SCoord3<::gpk::f2_t>							& modelPosition
	, const ::gpk::array_pod<::gpk::SCoord3<::gpk::f2_t>>			& lightPointsWorld
	, const ::gpk::array_pod<::gpk::SColorBGRA>				& lightColorsWorld
	, ::gpk::array_pod<::gpk::SCoord3<::gpk::f2_t>>				& lightPointsModel
	, ::gpk::array_pod<::gpk::SColorBGRA>					& lightColorsModel
	) {
	::gpk::clear(lightPointsModel, lightColorsModel);
	for(::gpk::u2_t iLightPoint = 0; iLightPoint < lightPointsWorld.size(); ++iLightPoint) {
		const ::gpk::SCoord3<::gpk::f2_t>								& lightPoint		=	lightPointsWorld[iLightPoint];
		if((lightPoint - modelPosition).LengthSquared() < (MAX_LIGHT_RANGE * MAX_LIGHT_RANGE)) {
			lightPointsModel.push_back(lightPoint);
			lightColorsModel.push_back(lightColorsWorld[iLightPoint]);
		}
	}
	return 0;
}
//
//static	int											getLightArrays
//	( const ::gpk::SCoord3<float>							& modelPosition
//	, const ::gpk::array_pod<::gpk::SCoord3<float>>			& lightPointsWorld
//	, ::gpk::array_pod<uint16_t>							& indicesPointLights
//	) {
//	indicesPointLights.clear();
//	for(uint32_t iLightPoint = 0; iLightPoint < lightPointsWorld.size(); ++iLightPoint) {
//		const ::gpk::SCoord3<float>								& lightPoint		=	lightPointsWorld[iLightPoint];
//		if((lightPoint - modelPosition).LengthSquared() < (MAX_LIGHT_RANGE * MAX_LIGHT_RANGE))
//			indicesPointLights.push_back((uint16_t)iLightPoint);
//	}
//	return 0;
//}

static	::gpk::s2_t											drawShip
	( const ::ssg::SSolarSystem							& solarSystem
	, const ::ssg::SShip								& ship
	, const ::gpk::SMatrix4<::gpk::f2_t>						& matrixVP
	, ::gpk::view_grid<::gpk::SColorBGRA>				& targetPixels
	, ::gpk::view_grid<::gpk::u2_t>						depthBuffer
	, ::ssg::SSolarSystemDrawCache						& drawCache
	) {
	for(::gpk::u2_t iPart = 0; iPart < ship.Parts.size(); ++iPart) {
		const ::ssg::SShipPart									& shipPart				= ship.Parts[iPart];
		if(shipPart.Health <= 0)
			continue;
		const ::ssg::SEntity									& entity					= solarSystem.Entities[shipPart.Entity];
		for(::gpk::u2_t iEntity = 0; iEntity < entity.Children.size(); ++iEntity) {
			const ::ssg::SEntity									& entityChild				= solarSystem.Entities[entity.Children[iEntity]];
			if(-1 == entityChild.Parent)
				continue;
			if(-1 == entityChild.Geometry)
				continue;
			::gpk::SMatrix4<::gpk::f2_t>									matrixTransform				= solarSystem.Scene.ModelMatricesGlobal[entityChild.Transform];
			::gpk::SMatrix4<::gpk::f2_t>									matrixTransformVP			= matrixTransform * matrixVP;
			::getLightArrays(matrixTransform.GetTranslation(), drawCache.LightPointsWorld, drawCache.LightColorsWorld, drawCache.LightPointsModel, drawCache.LightColorsModel);
			const ::gpk::SGeometryQuads								& mesh						= solarSystem.Scene.Geometry[entityChild.Geometry];
			const ::gpk::view_grid<const ::gpk::SColorBGRA>			image						= solarSystem.Scene.Image	[entityChild.Image].View;
			for(::gpk::u2_t iTriangle = 0; iTriangle < mesh.Triangles.size(); ++iTriangle) {
				::gpk::clear(drawCache.PixelCoords, drawCache.PixelVertexWeights);
				::gpk::drawQuadTriangle(targetPixels, mesh, iTriangle, matrixTransform, matrixTransformVP, solarSystem.Scene.LightVector, drawCache.PixelCoords, drawCache.PixelVertexWeights, image, drawCache.LightPointsModel, drawCache.LightColorsModel, depthBuffer);
			}
		}
	}
	return 0;
}

static	::gpk::s2_t											drawExplosion
	( const ::ssg::SSolarSystem							& solarSystem
	, const ::ssg::SExplosion							& explosion
	, const ::gpk::SMatrix4<::gpk::f2_t>						& matrixView
	, ::gpk::view_grid<::gpk::SColorBGRA>				& targetPixels
	, ::gpk::view_grid<::gpk::u2_t>						depthBuffer
	, ::ssg::SSolarSystemDrawCache						& drawCache
	) {
	::gpk::view_grid<const ::gpk::SColorBGRA>				image					= solarSystem.Scene.Image	[explosion.IndexMesh].View;
	const ::gpk::SGeometryQuads								& mesh					= solarSystem.Scene.Geometry[explosion.IndexMesh];
	for(::gpk::u2_t iExplosionPart = 0; iExplosionPart < explosion.Particles.Position.size(); ++iExplosionPart) {
		const ::gpk::SRange<::gpk::u1_t>							& sliceMesh				= explosion.Slices[iExplosionPart];
		::gpk::SMatrix4<::gpk::f2_t>									matrixPart				= {};
		matrixPart.Identity();
		if(iExplosionPart % 5) matrixPart.RotationY(solarSystem.AnimationTime * 2);
		if(iExplosionPart % 3) matrixPart.RotationX(solarSystem.AnimationTime * 2);
		if(iExplosionPart % 2) matrixPart.RotationZ(solarSystem.AnimationTime * 2);
		matrixPart.SetTranslation(explosion.Particles.Position[iExplosionPart], false);
		::gpk::SMatrix4<::gpk::f2_t>									matrixTransformView		= matrixPart * matrixView;
		::getLightArrays(matrixPart.GetTranslation(), drawCache.LightPointsWorld, drawCache.LightColorsWorld, drawCache.LightPointsModel, drawCache.LightColorsModel);
		for(::gpk::u2_t iTriangle = 0, countTriangles = sliceMesh.Count; iTriangle < countTriangles; ++iTriangle) {
			drawCache.PixelCoords			.clear();
			drawCache.PixelVertexWeights	.clear();
			const ::gpk::u2_t											iActualTriangle		= sliceMesh.Offset + iTriangle;
			::gpk::STriangle3	<::gpk::f2_t>								triangle			= mesh.Triangles	[iActualTriangle];
			::gpk::STriangle3	<::gpk::f2_t>								triangleWorld		= mesh.Triangles	[iActualTriangle];
			::gpk::SCoord3		<::gpk::f2_t>								normal				= mesh.Normals		[iActualTriangle / 2];
			::gpk::STriangle2	<::gpk::f2_t>								triangleTexCoords	= mesh.TextureCoords[iActualTriangle];
			::gpk::STriangle3	<::gpk::f2_t>								triangleScreen		= triangleWorld;
			::gpk::transform(triangleScreen, matrixTransformView);
			if(triangleScreen.ClipZ())
				continue;

			::gpk::transform(triangleWorld, matrixPart);
			normal												= matrixPart.TransformDirection(normal).Normalize();
 			::gpk::drawQuadTriangle(targetPixels.metrics(), triangle, matrixTransformView, drawCache.PixelCoords, drawCache.PixelVertexWeights, depthBuffer);
 			::gpk::drawPixels(targetPixels, triangleWorld, normal, triangleTexCoords, solarSystem.Scene.LightVector, drawCache.PixelCoords, drawCache.PixelVertexWeights, image, drawCache.LightPointsModel, drawCache.LightColorsModel);
			drawCache.PixelCoords			.clear();
			drawCache.PixelVertexWeights	.clear();
			triangle											= {triangle.A, triangle.C, triangle.B};
			triangleWorld										= {triangleWorld.A, triangleWorld.C, triangleWorld.B};
			triangleTexCoords									= {triangleTexCoords.A, triangleTexCoords.C, triangleTexCoords.B};
			normal												*= -1;
			::gpk::drawQuadTriangle(targetPixels.metrics(), triangle, matrixTransformView, drawCache.PixelCoords, drawCache.PixelVertexWeights, depthBuffer);
  			::gpk::drawPixels(targetPixels, triangleWorld, normal, triangleTexCoords, solarSystem.Scene.LightVector, drawCache.PixelCoords, drawCache.PixelVertexWeights, image, drawCache.LightPointsModel, drawCache.LightColorsModel);
		}
	}
	return 0;
}

::gpk::s2_t													ssg::solarSystemDraw		(const ::ssg::SSolarSystem & solarSystem, ::ssg::SSolarSystemDrawCache & drawCache, ::std::mutex & mutexUpdate, ::gpk::view_grid<::gpk::SColorBGRA> & targetPixels, ::gpk::view_grid<::gpk::u2_t> depthBuffer)	{
	//------------------------------------------- Transform and Draw
	if(0 == targetPixels.size())
		return 1;

	memset(depthBuffer.begin(), -1, sizeof(::gpk::u2_t) * depthBuffer.size());
	{
		::std::lock_guard<::std::mutex>							lockUpdate					(mutexUpdate);
		memcpy(targetPixels.begin(), solarSystem.BackgroundImage.Texels.begin(), sizeof(::gpk::SColorBGRA) * ::gpk::min(targetPixels.size(), solarSystem.BackgroundImage.Texels.size()));
		::drawStars(solarSystem.Stars, targetPixels);
	}
	::gpk::SMatrix4<::gpk::f2_t>									matrixView			= {};
	const ::gpk::SCamera									& camera			= solarSystem.Scene.Camera[solarSystem.Scene.CameraMode];
	matrixView.LookAt(camera.Position, camera.Target, camera.Up);
	matrixView											*= solarSystem.Scene.MatrixProjection;
	drawCache.LightPointsWorld.clear();
	drawCache.LightColorsWorld.clear();
	{
		::std::lock_guard<::std::mutex>							lockUpdate					(mutexUpdate);
		::getLightArrays(solarSystem, drawCache.LightPointsWorld, drawCache.LightColorsWorld);
	}
	drawCache.LightPointsModel.reserve(drawCache.LightPointsWorld.size());
	drawCache.LightColorsModel.reserve(drawCache.LightColorsWorld.size());

	for(::gpk::u2_t iShip = 0; iShip < solarSystem.Ships.size(); ++iShip) {
		::std::lock_guard<::std::mutex>							lockUpdate					(mutexUpdate);
		const ::ssg::SShip										& ship					= solarSystem.Ships[iShip];
		if(ship.Health <= 0)
			continue;
		::drawShip(solarSystem, ship, matrixView, targetPixels, depthBuffer, drawCache);
	}
#pragma pack(push, 1)
	struct SRenderNode	{
		::gpk::u2_t					Mesh				;
		::gpk::s2_t						Image				;
		::gpk::SSlice<::gpk::u1_t>		Slice				;
		::gpk::array_pod<::gpk::u1_t>	IndicesPointLight	;
	};
#pragma pack(pop)

	::gpk::array_pod<::gpk::u1_t>								indicesPointLight;
	for(::gpk::u2_t iExplosion = 0; iExplosion < solarSystem.Explosions.size(); ++iExplosion) {
		::std::lock_guard<::std::mutex>							lockUpdate					(mutexUpdate);
		const ::ssg::SExplosion									& explosion				= solarSystem.Explosions[iExplosion];
		if(0 == explosion.Slices.size())
			continue;
		::drawExplosion(solarSystem, explosion, matrixView, targetPixels, depthBuffer, drawCache);
	}

	::gpk::array_pod<::gpk::SCoord3<::gpk::f2_t>>					pixelCoordsCache;
	pixelCoordsCache.reserve(512);
	for(::gpk::u2_t iShip = 0; iShip < solarSystem.Ships.size(); ++iShip) {
		::std::lock_guard<::std::mutex>							lockUpdate					(mutexUpdate);
		const ::ssg::SShip										& ship					= solarSystem.Ships[iShip];
		for(::gpk::u2_t iPart = 0; iPart < ship.Parts.size(); ++iPart) {
			::gpk::SColorFloat									colorShot				= ::gpk::WHITE;
			::gpk::f3_t												brightRadius			= 1;
			::gpk::f3_t												intensity				= 1;
			::gpk::b8_t												line					= true;
				 if(::ssg::MUNITION_TYPE_RAY	== ship.Parts[iPart].Shots.Type) { colorShot = ::gpk::SColorFloat{1.0f, 0.1f, 0.0f}		; brightRadius =  2.0; intensity =  1; line = true ;}
			else if(::ssg::MUNITION_TYPE_BULLET	== ship.Parts[iPart].Shots.Type) { colorShot = ::gpk::DARKGRAY							; brightRadius =  2.0; intensity =  1; line = true ;}
			else if(::ssg::MUNITION_TYPE_SHELL	== ship.Parts[iPart].Shots.Type) {
				colorShot										= ship.Team ? ::gpk::SColorFloat{1.0f, 0.125f, 0.25f} : ::gpk::TURQUOISE;
				brightRadius									= 7;
				intensity										= 9;
				line											= false;
			}
			::drawShots(targetPixels, ship.Parts[iPart].Shots, matrixView, colorShot, brightRadius, intensity, line, depthBuffer, drawCache.LightPointsModel);
		}
	}
	{
		::std::lock_guard<::std::mutex>							lockUpdate					(mutexUpdate);
		::drawDebris(targetPixels, solarSystem.Debris, matrixView, depthBuffer);
	}
	return 0;
}
