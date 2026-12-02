#include "petari/platform/D3D11Renderer.hpp"

#include <array>
#include <algorithm>
#include <cstdint>

#include <d3dcompiler.h>
#include <winrt/base.h>

namespace petari::platform {

using Microsoft::WRL::ComPtr;
using winrt::Windows::UI::Core::CoreWindow;

bool D3D11Renderer::Initialize(
    CoreWindow const& window,
    RenderSize outputSize) {

    if (outputSize.width == 0 || outputSize.height == 0)
        return false;

    m_outputSize = outputSize;

    constexpr std::array<D3D_FEATURE_LEVEL, 3> levels{
        D3D_FEATURE_LEVEL_11_1,
        D3D_FEATURE_LEVEL_11_0,
        D3D_FEATURE_LEVEL_10_1
    };

    D3D_FEATURE_LEVEL obtained{};

    UINT flags = D3D11_CREATE_DEVICE_BGRA_SUPPORT;

#if defined(_DEBUG)
    flags |= D3D11_CREATE_DEVICE_DEBUG;
#endif

    HRESULT hr = D3D11CreateDevice(
        nullptr,
        D3D_DRIVER_TYPE_HARDWARE,
        nullptr,
        flags,
        levels.data(),
        static_cast<UINT>(levels.size()),
        D3D11_SDK_VERSION,
        m_device.GetAddressOf(),
        &obtained,
        m_context.GetAddressOf());

    if (hr == E_INVALIDARG) {
        hr = D3D11CreateDevice(
            nullptr,
            D3D_DRIVER_TYPE_HARDWARE,
            nullptr,
            flags,
            levels.data() + 1,
            static_cast<UINT>(levels.size() - 1),
            D3D11_SDK_VERSION,
            m_device.ReleaseAndGetAddressOf(),
            &obtained,
            m_context.ReleaseAndGetAddressOf());
    }

    if (FAILED(hr))
        return false;

    ComPtr<IDXGIDevice> dxgiDevice;
    ComPtr<IDXGIAdapter> adapter;
    ComPtr<IDXGIFactory2> factory;

    if (FAILED(m_device.As(&dxgiDevice)))
        return false;

    if (FAILED(dxgiDevice->GetAdapter(adapter.GetAddressOf())))
        return false;

    if (FAILED(adapter->GetParent(
        IID_PPV_ARGS(factory.GetAddressOf()))))
        return false;

    DXGI_SWAP_CHAIN_DESC1 desc{};

    desc.Width = outputSize.width;
    desc.Height = outputSize.height;
    desc.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
    desc.SampleDesc.Count = 1;
    desc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    desc.BufferCount = 2;
    desc.SwapEffect = DXGI_SWAP_EFFECT_FLIP_SEQUENTIAL;
    desc.Scaling = DXGI_SCALING_STRETCH;
    desc.AlphaMode = DXGI_ALPHA_MODE_IGNORE;

    hr = factory->CreateSwapChainForCoreWindow(
        m_device.Get(),
        reinterpret_cast<IUnknown*>(winrt::get_abi(window)),
        &desc,
        nullptr,
        m_swapChain.GetAddressOf());

    if (FAILED(hr))
        return false;

    if (!CreateBackBufferView())
        return false;

    if (!CreateScalerResources())
        return false;

    const auto defaultOption = ResolutionConfig::Default();

    if (!CreateSceneTarget(defaultOption.size))
        return false;

    return true;
}

bool D3D11Renderer::CreateBackBufferView() {
    ComPtr<ID3D11Texture2D> backBuffer;

    if (FAILED(m_swapChain->GetBuffer(
        0,
        IID_PPV_ARGS(backBuffer.GetAddressOf()))))
        return false;

    return SUCCEEDED(m_device->CreateRenderTargetView(
        backBuffer.Get(),
        nullptr,
        m_backBufferRTV.ReleaseAndGetAddressOf()));
}

bool D3D11Renderer::CreateSceneTarget(RenderSize size) noexcept {
    if (!m_device || size.width == 0 || size.height == 0)
        return false;

    D3D11_TEXTURE2D_DESC desc{};

    desc.Width = size.width;
    desc.Height = size.height;
    desc.MipLevels = 1;
    desc.ArraySize = 1;
    desc.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
    desc.SampleDesc.Count = 1;
    desc.Usage = D3D11_USAGE_DEFAULT;
    desc.BindFlags =
        D3D11_BIND_RENDER_TARGET |
        D3D11_BIND_SHADER_RESOURCE;

    ComPtr<ID3D11Texture2D> texture;
    ComPtr<ID3D11RenderTargetView> rtv;
    ComPtr<ID3D11ShaderResourceView> srv;

    if (FAILED(m_device->CreateTexture2D(
        &desc, nullptr, texture.GetAddressOf())))
        return false;

    if (FAILED(m_device->CreateRenderTargetView(
        texture.Get(), nullptr, rtv.GetAddressOf())))
        return false;

    if (FAILED(m_device->CreateShaderResourceView(
        texture.Get(), nullptr, srv.GetAddressOf())))
        return false;

    m_sceneTexture = texture;
    m_sceneRTV = rtv;
    m_sceneSRV = srv;
    m_internalSize = size;

    return true;
}

bool D3D11Renderer::CreateScalerResources() {
    static constexpr char shaderSource[] = R"(
        struct VSOutput {
            float4 position : SV_POSITION;
            float2 uv : TEXCOORD0;
        };

        VSOutput VSMain(uint vertexID : SV_VertexID) {
            VSOutput output;

            float2 positions[3] = {
                float2(-1.0, -1.0),
                float2(-1.0,  3.0),
                float2( 3.0, -1.0)
            };

            float2 coordinates[3] = {
                float2(0.0, 1.0),
                float2(0.0, -1.0),
                float2(2.0, 1.0)
            };

            output.position = float4(positions[vertexID], 0.0, 1.0);
            output.uv = coordinates[vertexID];

            return output;
        }

        Texture2D sceneTexture : register(t0);
        SamplerState sceneSampler : register(s0);

        float4 PSMain(VSOutput input) : SV_TARGET {
            return sceneTexture.Sample(sceneSampler, input.uv);
        }
    )";

    ComPtr<ID3DBlob> vsBlob;
    ComPtr<ID3DBlob> psBlob;
    ComPtr<ID3DBlob> errors;

    constexpr UINT compileFlags = D3DCOMPILE_ENABLE_STRICTNESS;

    HRESULT hr = D3DCompile(
        shaderSource,
        sizeof(shaderSource) - 1,
        nullptr,
        nullptr,
        nullptr,
        "VSMain",
        "vs_4_0",
        compileFlags,
        0,
        vsBlob.GetAddressOf(),
        errors.ReleaseAndGetAddressOf());

    if (FAILED(hr))
        return false;

    errors.Reset();

    hr = D3DCompile(
        shaderSource,
        sizeof(shaderSource) - 1,
        nullptr,
        nullptr,
        nullptr,
        "PSMain",
        "ps_4_0",
        compileFlags,
        0,
        psBlob.GetAddressOf(),
        errors.ReleaseAndGetAddressOf());

    if (FAILED(hr))
        return false;

    if (FAILED(m_device->CreateVertexShader(
        vsBlob->GetBufferPointer(),
        vsBlob->GetBufferSize(),
        nullptr,
        m_scaleVS.GetAddressOf())))
        return false;

    if (FAILED(m_device->CreatePixelShader(
        psBlob->GetBufferPointer(),
        psBlob->GetBufferSize(),
        nullptr,
        m_scalePS.GetAddressOf())))
        return false;

    D3D11_SAMPLER_DESC samplerDesc{};

    samplerDesc.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
    samplerDesc.AddressU = D3D11_TEXTURE_ADDRESS_CLAMP;
    samplerDesc.AddressV = D3D11_TEXTURE_ADDRESS_CLAMP;
    samplerDesc.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
    samplerDesc.MaxLOD = D3D11_FLOAT32_MAX;

    if (FAILED(m_device->CreateSamplerState(
        &samplerDesc,
        m_scaleSampler.GetAddressOf())))
        return false;

    D3D11_RASTERIZER_DESC rasterizerDesc{};

    rasterizerDesc.FillMode = D3D11_FILL_SOLID;
    rasterizerDesc.CullMode = D3D11_CULL_NONE;
    rasterizerDesc.DepthClipEnable = TRUE;

    if (FAILED(m_device->CreateRasterizerState(
        &rasterizerDesc,
        m_scaleRasterizer.GetAddressOf())))
        return false;

    return true;
}

bool D3D11Renderer::IsReady() const noexcept {
    return m_device &&
           m_context &&
           m_swapChain &&
           m_backBufferRTV &&
           m_sceneRTV &&
           m_sceneSRV &&
           m_scaleVS &&
           m_scalePS;
}

bool D3D11Renderer::SetInternalResolution(RenderSize size) noexcept {
    if (!m_device || !m_context ||
        size.width == 0 || size.height == 0)
        return false;

    // Unbind the scene texture before replacing its resources.
    ID3D11ShaderResourceView* nullSRV = nullptr;
    m_context->PSSetShaderResources(0, 1, &nullSRV);
    m_context->OMSetRenderTargets(0, nullptr, nullptr);

    return CreateSceneTarget(size);
}

bool D3D11Renderer::SetResolutionPreset(
    ResolutionPreset preset) noexcept {

    const auto option = ResolutionConfig::Get(preset);
    return SetInternalResolution(option.size);
}

void D3D11Renderer::Resize(RenderSize size) {
    if (!m_swapChain || size.width == 0 || size.height == 0)
        return;

    ID3D11ShaderResourceView* nullSRV = nullptr;
    m_context->PSSetShaderResources(0, 1, &nullSRV);
    m_context->OMSetRenderTargets(0, nullptr, nullptr);

    m_backBufferRTV.Reset();

    const HRESULT hr = m_swapChain->ResizeBuffers(
        0,
        size.width,
        size.height,
        DXGI_FORMAT_UNKNOWN,
        0);

    if (FAILED(hr))
        return;

    m_outputSize = size;

    if (!CreateBackBufferView())
        m_backBufferRTV.Reset();
}

void D3D11Renderer::BeginFrame(
    float r, float g, float b, float a) {

    if (!IsReady())
        return;

    ID3D11ShaderResourceView* nullSRV = nullptr;
    m_context->PSSetShaderResources(0, 1, &nullSRV);

    m_context->OMSetRenderTargets(
        1,
        m_sceneRTV.GetAddressOf(),
        nullptr);

    D3D11_VIEWPORT viewport{};

    viewport.Width = static_cast<float>(m_internalSize.width);
    viewport.Height = static_cast<float>(m_internalSize.height);
    viewport.MinDepth = 0.0f;
    viewport.MaxDepth = 1.0f;

    m_context->RSSetViewports(1, &viewport);

    const float color[4]{r, g, b, a};

    m_context->ClearRenderTargetView(
        m_sceneRTV.Get(),
        color);
}

void D3D11Renderer::Present() {
    if (!IsReady())
        return;

    m_context->OMSetRenderTargets(
        1,
        m_backBufferRTV.GetAddressOf(),
        nullptr);

    // Clear the output to black. This creates the 16:9 letterbox.
    const float black[4]{0.0f, 0.0f, 0.0f, 1.0f};

    m_context->ClearRenderTargetView(
        m_backBufferRTV.Get(),
        black);

    const float outputWidth =
        static_cast<float>(m_outputSize.width);

    const float outputHeight =
        static_cast<float>(m_outputSize.height);

    const float internalWidth =
        static_cast<float>(m_internalSize.width);

    const float internalHeight =
        static_cast<float>(m_internalSize.height);

    if (outputWidth <= 0.0f || outputHeight <= 0.0f ||
        internalWidth <= 0.0f || internalHeight <= 0.0f)
        return;

    const float outputAspect = outputWidth / outputHeight;
    const float internalAspect = internalWidth / internalHeight;

    D3D11_VIEWPORT viewport{};

    if (outputAspect > internalAspect) {
        viewport.Height = outputHeight;
        viewport.Width = outputHeight * internalAspect;
        viewport.TopLeftX = (outputWidth - viewport.Width) * 0.5f;
        viewport.TopLeftY = 0.0f;
    } else {
        viewport.Width = outputWidth;
        viewport.Height = outputWidth / internalAspect;
        viewport.TopLeftX = 0.0f;
        viewport.TopLeftY = (outputHeight - viewport.Height) * 0.5f;
    }

    viewport.MinDepth = 0.0f;
    viewport.MaxDepth = 1.0f;

    m_context->RSSetViewports(1, &viewport);
    m_context->RSSetState(m_scaleRasterizer.Get());

    m_context->IASetInputLayout(nullptr);
    m_context->IASetPrimitiveTopology(
        D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

    m_context->VSSetShader(m_scaleVS.Get(), nullptr, 0);
    m_context->PSSetShader(m_scalePS.Get(), nullptr, 0);

    ID3D11ShaderResourceView* sceneView = m_sceneSRV.Get();
    m_context->PSSetShaderResources(0, 1, &sceneView);

    ID3D11SamplerState* sampler = m_scaleSampler.Get();
    m_context->PSSetSamplers(0, 1, &sampler);

    // Full-screen triangle. The viewport preserves the scene aspect ratio.
    m_context->Draw(3, 0);

    // Unbind the SRV before the next frame uses the scene texture as an RTV.
    ID3D11ShaderResourceView* nullSRV = nullptr;
    m_context->PSSetShaderResources(0, 1, &nullSRV);

    const HRESULT hr = m_swapChain->Present(1, 0);

    if (FAILED(hr))
        return;
}

} // namespace petari::platform
