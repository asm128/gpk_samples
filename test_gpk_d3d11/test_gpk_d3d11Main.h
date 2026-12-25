#include "../../gpk/llc/gpk_platform_globals.h"
#pragma once

#include "Common\StepTimer.h"
#include "Common\DeviceResources.h"
#include "Content\Sample3DSceneRenderer.h"
#include "Content\SampleFpsTextRenderer.h"

// Renders Direct2D and 3D content on the screen.
nmsp test_gpk_d3d11
{
	clss test_gpk_d3d11Main : pblc DX::IDeviceNotify
	{
	pblc:
		test_gpk_d3d11Main(cnst std::shared_ptr<DX::DeviceResources>& deviceResources);
		~test_gpk_d3d11Main();
		void CreateWindowSizeDependentResources();
		void Update();
		::gpk::b8_t Render();

		// IDeviceNotify
		virtual void OnDeviceLost();
		virtual void OnDeviceRestored();

	prvt:
		// Cached pointer to device resources.
		std::shared_ptr<DX::DeviceResources> m_deviceResources;

		// TODO: Replace with your own content renderers.
		std::unique_ptr<Sample3DSceneRenderer> m_sceneRenderer;
		std::unique_ptr<SampleFpsTextRenderer> m_fpsTextRenderer;

		// Rendering loop timer.
		DX::StepTimer m_timer;
	};
}