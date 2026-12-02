#pragma once

#include "petari/platform/IRenderer.hpp"
#include "petari/platform/ResolutionConfig.hpp"

#include <d3d11.h>
#include <dxgi1_2.h>
#include <winrt/Windows.UI.Core.h>
#include <wrl/client.h>

namespace petari::platform {

class D3D11Renderer final : public IRenderer {
public:
    D3D11Renderer() = default;
    ~D3D11Renderer() override = default;

    // outputSize is the CoreWindow/backbuffer size.
    bool Initialize(
        winrt::Windows::UI::Core::CoreWindow const& window,
        RenderSize outputSize);

    bool IsReady() const noexcept override;

    // Changes the output/backbuffer size.
    void Resize(RenderSize size) override;

    // Changes the internal scene resolution.
    bool SetInternalResolution(RenderSize size) noexcept;
    bool SetResolutionPreset(ResolutionPreset preset) noexcept;

    void BeginFrame(float r, float g, float b, float a) override;
    void Present() override;

private:
    bool CreateBackBufferView();
    bool CreateSceneTarget(RenderSize size) noexcept;
    bool CreateScalerResources();

    Microsoft::WRL::ComPtr<ID3D11Device> m_device;
    Microsoft::WRL::ComPtr<ID3D11DeviceContext> m_context;
    Microsoft::WRL::ComPtr<IDXGISwapChain1> m_swapChain;

    Microsoft::WRL::ComPtr<ID3D11RenderTargetView> m_backBufferRTV;

    Microsoft::WRL::ComPtr<ID3D11Texture2D> m_sceneTexture;
    Microsoft::WRL::ComPtr<ID3D11RenderTargetView> m_sceneRTV;
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> m_sceneSRV;

    Microsoft::WRL::ComPtr<ID3D11VertexShader> m_scaleVS;
    Microsoft::WRL::ComPtr<ID3D11PixelShader> m_scalePS;
    Microsoft::WRL::ComPtr<ID3D11SamplerState> m_scaleSampler;
    Microsoft::WRL::ComPtr<ID3D11RasterizerState> m_scaleRasterizer;

    RenderSize m_outputSize{};
    RenderSize m_internalSize{};
};

} // namespace petari::platform
