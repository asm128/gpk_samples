#pragma once

#include "Common\StepTimer.h"
#include "Common\DeviceResources.h"
#include "Content\Sample3DSceneRenderer.h"
#include "Content\SampleFpsTextRenderer.h"

// Renders Direct2D and 3D content on the screen.
namespace test_gpk_d3d11
{
	class test_gpk_d3d11Main : public DX::IDeviceNotify
	{
	public:
		test_gpk_d3d11Main(const std::shared_ptr<DX::DeviceResources>& deviceResources);
		~test_gpk_d3d11Main();
		void CreateWindowSizeDependentResources();
		void Update();
		::gpk::b8_t Render();

		// IDeviceNotify
		virtual void OnDeviceLost();
		virtual void OnDeviceRestored();

	private:
		// Cached pointer to device resources.
		std::shared_ptr<DX::DeviceResources> m_deviceResources;

		// TODO: Replace with your own content renderers.
		std::unique_ptr<Sample3DSceneRenderer> m_sceneRenderer;
		std::unique_ptr<SampleFpsTextRenderer> m_fpsTextRenderer;

		// Rendering loop timer.
		DX::StepTimer m_timer;
	};
}