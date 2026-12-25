#include "../../../gpk/llc/gpk_platform_globals.h"
#pragma once

nmsp DX
{
	// Provides an interface for an application that owns DeviceResources to be notified of the device being lost or created.
	interface IDeviceNotify
	{
		virtual void OnDeviceLost() = 0;
		virtual void OnDeviceRestored() = 0;
	};

	// Controls all the DirectX device resources.
	clss DeviceResources
	{
	pblc:
		DeviceResources();
		void SetWindow(Windows::UI::Core::CoreWindow^ window);
		void SetLogicalSize(Windows::Foundation::Size logicalSize);
		void SetCurrentOrientation(Windows::Graphics::Display::DisplayOrientations currentOrientation);
		void SetDpi(::gpk::f2_t dpi);
		void ValidateDevice();
		void HandleDeviceLost();
		void RegisterDeviceNotify(IDeviceNotify* deviceNotify);
		void Trim();
		void Present();

		// The size of the render target, in pixels.
		Windows::Foundation::Size	GetOutputSize() cnst					{ rtrn m_outputSize; }

		// The size of the render target, in dips.
		Windows::Foundation::Size	GetLogicalSize() cnst					{ rtrn m_logicalSize; }
		::gpk::f2_t						GetDpi() cnst							{ rtrn m_effectiveDpi; }

		// D3D Accessors.
		ID3D11Device3*				GetD3DDevice() cnst					{ rtrn m_d3dDevice.Get(); }
		ID3D11DeviceContext3*		GetD3DDeviceContext() cnst				{ rtrn m_d3dContext.Get(); }
		IDXGISwapChain3*			GetSwapChain() cnst					{ rtrn m_swapChain.Get(); }
		D3D_FEATURE_LEVEL			GetDeviceFeatureLevel() cnst			{ rtrn m_d3dFeatureLevel; }
		ID3D11RenderTargetView1*	GetBackBufferRenderTargetView() cnst	{ rtrn m_d3dRenderTargetView.Get(); }
		ID3D11DepthStencilView*		GetDepthStencilView() cnst				{ rtrn m_d3dDepthStencilView.Get(); }
		D3D11_VIEWPORT				GetScreenViewport() cnst				{ rtrn m_screenViewport; }
		DirectX::XMFLOAT4X4			GetOrientationTransform3D() cnst		{ rtrn m_orientationTransform3D; }

		// D2D Accessors.
		ID2D1Factory3*				GetD2DFactory() cnst					{ rtrn m_d2dFactory.Get(); }
		ID2D1Device2*				GetD2DDevice() cnst					{ rtrn m_d2dDevice.Get(); }
		ID2D1DeviceContext2*		GetD2DDeviceContext() cnst				{ rtrn m_d2dContext.Get(); }
		ID2D1Bitmap1*				GetD2DTargetBitmap() cnst				{ rtrn m_d2dTargetBitmap.Get(); }
		IDWriteFactory3*			GetDWriteFactory() cnst				{ rtrn m_dwriteFactory.Get(); }
		IWICImagingFactory2*		GetWicImagingFactory() cnst			{ rtrn m_wicFactory.Get(); }
		D2D1::Matrix3x2F			GetOrientationTransform2D() cnst		{ rtrn m_orientationTransform2D; }

	prvt:
		void CreateDeviceIndependentResources();
		void CreateDeviceResources();
		void CreateWindowSizeDependentResources();
		void UpdateRenderTargetSize();
		DXGI_MODE_ROTATION ComputeDisplayRotation();

		// Direct3D objects.
		Microsoft::WRL::ComPtr<ID3D11Device3>			m_d3dDevice;
		Microsoft::WRL::ComPtr<ID3D11DeviceContext3>	m_d3dContext;
		Microsoft::WRL::ComPtr<IDXGISwapChain3>			m_swapChain;

		// Direct3D rendering objects. Required for 3D.
		Microsoft::WRL::ComPtr<ID3D11RenderTargetView1>	m_d3dRenderTargetView;
		Microsoft::WRL::ComPtr<ID3D11DepthStencilView>	m_d3dDepthStencilView;
		D3D11_VIEWPORT									m_screenViewport;

		// Direct2D drawing components.
		Microsoft::WRL::ComPtr<ID2D1Factory3>		m_d2dFactory;
		Microsoft::WRL::ComPtr<ID2D1Device2>		m_d2dDevice;
		Microsoft::WRL::ComPtr<ID2D1DeviceContext2>	m_d2dContext;
		Microsoft::WRL::ComPtr<ID2D1Bitmap1>		m_d2dTargetBitmap;

		// DirectWrite drawing components.
		Microsoft::WRL::ComPtr<IDWriteFactory3>		m_dwriteFactory;
		Microsoft::WRL::ComPtr<IWICImagingFactory2>	m_wicFactory;

		// Cached reference to the Window.
		Platform::Agile<Windows::UI::Core::CoreWindow> m_window;

		// Cached device properties.
		D3D_FEATURE_LEVEL								m_d3dFeatureLevel;
		Windows::Foundation::Size						m_d3dRenderTargetSize;
		Windows::Foundation::Size						m_outputSize;
		Windows::Foundation::Size						m_logicalSize;
		Windows::Graphics::Display::DisplayOrientations	m_nativeOrientation;
		Windows::Graphics::Display::DisplayOrientations	m_currentOrientation;
		::gpk::f2_t											m_dpi;

		// This is the DPI that will be reported back to the app. It takes into account whether the app supports high resolution screens or not.
		::gpk::f2_t m_effectiveDpi;

		// Transforms used for display orientation.
		D2D1::Matrix3x2F	m_orientationTransform2D;
		DirectX::XMFLOAT4X4	m_orientationTransform3D;

		// The IDeviceNotify can be held directly as it owns the DeviceResources.
		IDeviceNotify* m_deviceNotify;
	};
}