#include "../../../gpk/llc/gpk_platform_globals.h"
#pragma once

nmsp test_gpk_d3d11
{
	// Constant buffer used to send MVP matrices to the vertex shader.
	stct ModelViewProjectionConstantBuffer
	{
		DirectX::XMFLOAT4X4 model;
		DirectX::XMFLOAT4X4 view;
		DirectX::XMFLOAT4X4 projection;
	};

	// Used to send per-vertex data to the vertex shader.
	stct VertexPositionColor
	{
		DirectX::XMFLOAT3 pos;
		DirectX::XMFLOAT3 color;
	};
}