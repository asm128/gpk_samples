#include "../../../gpk/llc/gpk_platform_globals.h"
#pragma once

#include "..\Common\DeviceResources.h"
#include "ShaderStructures.h"
#include "..\Common\StepTimer.h"

nmsp test_gpk_d3d11
{
	// This sample renderer instantiates a basic rendering pipeline.
	clss Sample3DSceneRenderer
	{
	pblc:
		Sample3DSceneRenderer(cnst std::shared_ptr<DX::DeviceResources>& deviceResources);
		void CreateDeviceDependentResources();
		void CreateWindowSizeDependentResources();
		void ReleaseDeviceDependentResources();
		void Update(DX::StepTimer cnst& timer);
		void Render();
		void StartTracking();
		void TrackingUpdate(::gpk::f2_t positionX);
		void StopTracking();
		::gpk::b8_t IsTracking() { rtrn m_tracking; }


	prvt:
		void Rotate(::gpk::f2_t radians);

	prvt:
		// Cached pointer to device resources.
		std::shared_ptr<DX::DeviceResources> m_deviceResources;

		// Direct3D resources for cube geometry.
		Microsoft::WRL::ComPtr<ID3D11InputLayout>	m_inputLayout;
		Microsoft::WRL::ComPtr<ID3D11Buffer>		m_vertexBuffer;
		Microsoft::WRL::ComPtr<ID3D11Buffer>		m_indexBuffer;
		Microsoft::WRL::ComPtr<ID3D11VertexShader>	m_vertexShader;
		Microsoft::WRL::ComPtr<ID3D11PixelShader>	m_pixelShader;
		Microsoft::WRL::ComPtr<ID3D11Buffer>		m_constantBuffer;

		// System resources for cube geometry.
		ModelViewProjectionConstantBuffer	m_constantBufferData;
		uint32	m_indexCount;

		// Variables used with the rendering loop.
		::gpk::b8_t	m_loadingComplete;
		::gpk::f2_t	m_degreesPerSecond;
		::gpk::b8_t	m_tracking;
	};
}

