#include <d3d11_renderer.hpp>

extern "C" {
#include <libavutil/imgutils.h>
}

#include <algorithm>


namespace
{

    const char* VERTEX_SHADER_SOURCE = R"(
        cbuffer ScaleBuffer : register(b0)
        {
            float2 scale;
            float2 pad;
        };

        struct VS_INPUT
        {
            float2 pos : POSITION;
            float2 uv  : TEXCOORD;
        };

        struct VS_OUTPUT
        {
            float4 pos : SV_POSITION;
            float2 uv  : TEXCOORD;
        };

        VS_OUTPUT main(VS_INPUT input)
        {
            VS_OUTPUT output;
            output.pos = float4(input.pos.x * scale.x,
                                input.pos.y * scale.y,
                                0.0f, 1.0f);
            output.uv  = input.uv;
            return output;
        }
    )";


    const char* PIXEL_SHADER_SOURCE = R"(
        Texture2D    videoTex : register(t0);
        SamplerState videoSam : register(s0);

        struct VS_OUTPUT
        {
            float4 pos : SV_POSITION;
            float2 uv  : TEXCOORD;
        };

        float4 main(VS_OUTPUT input) : SV_TARGET
        {
            return videoTex.Sample(videoSam, input.uv);
        }
    )";


    const D3D11Renderer::Vertex QUAD_VERTICES[] =
    {
        { -1.0f,  1.0f, 0.0f, 0.0f },
        {  1.0f,  1.0f, 1.0f, 0.0f },
        { -1.0f, -1.0f, 0.0f, 1.0f },
        {  1.0f, -1.0f, 1.0f, 1.0f },
    };

} // namespace


D3D11Renderer::D3D11Renderer(HWND hwnd)
    : hwnd_(hwnd)
    , device_             (nullptr)
    , context_            (nullptr)
    , swapChain_          (nullptr)
    , vertexShader_       (nullptr)
    , pixelShader_        (nullptr)
    , inputLayout_        (nullptr)
    , vertexBuffer_       (nullptr)
    , scaleConstantBuffer_(nullptr)
    , texture_            (nullptr)
    , textureSRV_         (nullptr)
    , samplerState_       (nullptr)
    , blendState_         (nullptr)
    , swsContext_         (nullptr)
    , bgraWidth_          (0)
    , bgraHeight_         (0)
    , textureWidth_       (0)
    , textureHeight_      (0)
    , screenWidth_        (0)
    , screenHeight_       (0)
    , currentScaleX_      (1.0f)
    , currentScaleY_      (1.0f)
    , scalingMode_        ("fit")
    , initialized_        (false)
{
}


D3D11Renderer::~D3D11Renderer()
{
    releaseResources();
}


bool D3D11Renderer::initialize()
{
    if (initialized_)
    {
        return true;
    }

    screenWidth_  = GetSystemMetrics(SM_CXVIRTUALSCREEN);
    screenHeight_ = GetSystemMetrics(SM_CYVIRTUALSCREEN);

    if (screenWidth_ <= 0)  screenWidth_  = 1920;
    if (screenHeight_ <= 0) screenHeight_ = 1080;

    if (!createDeviceAndSwapChain())
    {
        return false;
    }

    if (!createShaders())
    {
        releaseResources();
        return false;
    }

    if (!createQuadGeometry())
    {
        releaseResources();
        return false;
    }

    if (!createSamplerState())
    {
        releaseResources();
        return false;
    }

    if (!createBlendState())
    {
        releaseResources();
        return false;
    }

    if (!createConstantBuffer())
    {
        releaseResources();
        return false;
    }

    initialized_ = true;
    return true;
}


void D3D11Renderer::setScalingMode(const std::string& mode)
{
    if (mode == "fit" || mode == "fill")
    {
        scalingMode_ = mode;
    }
}


bool D3D11Renderer::createDeviceAndSwapChain()
{
    UINT width  = static_cast<UINT>(screenWidth_);
    UINT height = static_cast<UINT>(screenHeight_);

    DXGI_SWAP_CHAIN_DESC scDesc = {};
    scDesc.BufferCount       = 2;
    scDesc.BufferDesc.Width  = width;
    scDesc.BufferDesc.Height = height;
    scDesc.BufferDesc.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
    scDesc.BufferDesc.RefreshRate.Numerator   = 0;
    scDesc.BufferDesc.RefreshRate.Denominator = 0;
    scDesc.BufferUsage       = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    scDesc.OutputWindow      = hwnd_;
    scDesc.SampleDesc.Count  = 1;
    scDesc.SampleDesc.Quality = 0;
    scDesc.Windowed          = TRUE;
    scDesc.SwapEffect        = DXGI_SWAP_EFFECT_FLIP_DISCARD;
    scDesc.Flags             = 0;

    D3D_FEATURE_LEVEL featureLevels[] =
    {
        D3D_FEATURE_LEVEL_11_1,
        D3D_FEATURE_LEVEL_11_0,
    };

    UINT createDeviceFlags = 0;
#ifdef _DEBUG
    createDeviceFlags |= D3D11_CREATE_DEVICE_DEBUG;
#endif

    HRESULT hr = D3D11CreateDeviceAndSwapChain(
        nullptr,
        D3D_DRIVER_TYPE_HARDWARE,
        nullptr,
        createDeviceFlags,
        featureLevels,
        ARRAYSIZE(featureLevels),
        D3D11_SDK_VERSION,
        &scDesc,
        &swapChain_,
        &device_,
        nullptr,
        &context_
    );

    if (FAILED(hr))
    {
        hr = D3D11CreateDeviceAndSwapChain(
            nullptr,
            D3D_DRIVER_TYPE_WARP,
            nullptr,
            createDeviceFlags,
            featureLevels,
            ARRAYSIZE(featureLevels),
            D3D11_SDK_VERSION,
            &scDesc,
            &swapChain_,
            &device_,
            nullptr,
            &context_
        );
    }

    return SUCCEEDED(hr);
}


bool D3D11Renderer::createShaders()
{
    ID3DBlob* vsBlob = nullptr;
    ID3DBlob* psBlob = nullptr;
    ID3DBlob* errorBlob = nullptr;

    HRESULT hr = D3DCompile(
        VERTEX_SHADER_SOURCE,
        strlen(VERTEX_SHADER_SOURCE),
        "vertex_shader",
        nullptr,
        nullptr,
        "main",
        "vs_4_0",
        D3DCOMPILE_ENABLE_STRICTNESS | D3DCOMPILE_OPTIMIZATION_LEVEL3,
        0,
        &vsBlob,
        &errorBlob
    );

    if (FAILED(hr))
    {
        if (errorBlob) errorBlob->Release();
        return false;
    }

    hr = D3DCompile(
        PIXEL_SHADER_SOURCE,
        strlen(PIXEL_SHADER_SOURCE),
        "pixel_shader",
        nullptr,
        nullptr,
        "main",
        "ps_4_0",
        D3DCOMPILE_ENABLE_STRICTNESS | D3DCOMPILE_OPTIMIZATION_LEVEL3,
        0,
        &psBlob,
        &errorBlob
    );

    if (FAILED(hr))
    {
        if (errorBlob) errorBlob->Release();
        vsBlob->Release();
        return false;
    }

    hr = device_->CreateVertexShader(
        vsBlob->GetBufferPointer(),
        vsBlob->GetBufferSize(),
        nullptr,
        &vertexShader_
    );

    if (FAILED(hr))
    {
        psBlob->Release();
        vsBlob->Release();
        return false;
    }

    hr = device_->CreatePixelShader(
        psBlob->GetBufferPointer(),
        psBlob->GetBufferSize(),
        nullptr,
        &pixelShader_
    );

    if (FAILED(hr))
    {
        psBlob->Release();
        vsBlob->Release();
        return false;
    }

    D3D11_INPUT_ELEMENT_DESC layoutDesc[] =
    {
        {
            "POSITION", 0, DXGI_FORMAT_R32G32_FLOAT,
            0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0
        },
        {
            "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT,
            0, D3D11_APPEND_ALIGNED_ELEMENT,
            D3D11_INPUT_PER_VERTEX_DATA, 0
        },
    };

    hr = device_->CreateInputLayout(
        layoutDesc,
        ARRAYSIZE(layoutDesc),
        vsBlob->GetBufferPointer(),
        vsBlob->GetBufferSize(),
        &inputLayout_
    );

    psBlob->Release();
    vsBlob->Release();

    return SUCCEEDED(hr);
}


bool D3D11Renderer::createQuadGeometry()
{
    D3D11_BUFFER_DESC bufferDesc = {};
    bufferDesc.Usage          = D3D11_USAGE_DEFAULT;
    bufferDesc.ByteWidth      = sizeof(QUAD_VERTICES);
    bufferDesc.BindFlags      = D3D11_BIND_VERTEX_BUFFER;
    bufferDesc.CPUAccessFlags = 0;

    D3D11_SUBRESOURCE_DATA initData = {};
    initData.pSysMem = QUAD_VERTICES;

    HRESULT hr = device_->CreateBuffer(
        &bufferDesc,
        &initData,
        &vertexBuffer_
    );

    return SUCCEEDED(hr);
}


bool D3D11Renderer::createSamplerState()
{
    D3D11_SAMPLER_DESC samplerDesc = {};
    samplerDesc.Filter         = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
    samplerDesc.AddressU       = D3D11_TEXTURE_ADDRESS_CLAMP;
    samplerDesc.AddressV       = D3D11_TEXTURE_ADDRESS_CLAMP;
    samplerDesc.AddressW       = D3D11_TEXTURE_ADDRESS_CLAMP;
    samplerDesc.ComparisonFunc = D3D11_COMPARISON_NEVER;
    samplerDesc.MinLOD         = 0.0f;
    samplerDesc.MaxLOD         = D3D11_FLOAT32_MAX;

    HRESULT hr = device_->CreateSamplerState(&samplerDesc, &samplerState_);

    return SUCCEEDED(hr);
}


bool D3D11Renderer::createBlendState()
{
    D3D11_BLEND_DESC blendDesc = {};
    blendDesc.AlphaToCoverageEnable  = FALSE;
    blendDesc.IndependentBlendEnable = FALSE;

    blendDesc.RenderTarget[0].BlendEnable           = FALSE;
    blendDesc.RenderTarget[0].RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;

    HRESULT hr = device_->CreateBlendState(&blendDesc, &blendState_);

    return SUCCEEDED(hr);
}


bool D3D11Renderer::createConstantBuffer()
{
    D3D11_BUFFER_DESC bufferDesc = {};
    bufferDesc.Usage          = D3D11_USAGE_DYNAMIC;
    bufferDesc.ByteWidth      = sizeof(ScaleConstantBuffer);
    bufferDesc.BindFlags      = D3D11_BIND_CONSTANT_BUFFER;
    bufferDesc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;

    HRESULT hr = device_->CreateBuffer(&bufferDesc, nullptr, &scaleConstantBuffer_);

    if (FAILED(hr))
    {
        return false;
    }

    D3D11_MAPPED_SUBRESOURCE mapped = {};
    hr = context_->Map(
        scaleConstantBuffer_, 0,
        D3D11_MAP_WRITE_DISCARD, 0, &mapped
    );

    if (SUCCEEDED(hr))
    {
        auto* cb = static_cast<ScaleConstantBuffer*>(mapped.pData);
        cb->scaleX     = 1.0f;
        cb->scaleY     = 1.0f;
        cb->padding[0] = 0.0f;
        cb->padding[1] = 0.0f;
        context_->Unmap(scaleConstantBuffer_, 0);
    }

    return true;
}


void D3D11Renderer::render(const VideoFrame& frame)
{
    if (!initialized_)
    {
        return;
    }

    if (!frame.valid())
    {
        return;
    }

    float scaleX, scaleY;
    computeScaleFactors(frame, scaleX, scaleY);

    if (!convertFrameToBGRA(frame))
    {
        return;
    }

    if (bgraWidth_ != textureWidth_ || bgraHeight_ != textureHeight_)
    {
        if (!updateTexture(bgraWidth_, bgraHeight_))
        {
            return;
        }
    }

    D3D11_BOX box = {};
    box.left   = 0;
    box.top    = 0;
    box.front  = 0;
    box.right  = bgraWidth_;
    box.bottom = bgraHeight_;
    box.back   = 1;

    UINT rowPitch = bgraWidth_ * 4;

    context_->UpdateSubresource(
        texture_,
        0,
        &box,
        bgraBuffer_.data(),
        rowPitch,
        0
    );

    {
        D3D11_MAPPED_SUBRESOURCE mapped = {};
        HRESULT hr = context_->Map(
            scaleConstantBuffer_, 0,
            D3D11_MAP_WRITE_DISCARD, 0, &mapped
        );

        if (SUCCEEDED(hr))
        {
            auto* cb = static_cast<ScaleConstantBuffer*>(mapped.pData);
            cb->scaleX     = scaleX;
            cb->scaleY     = scaleY;
            cb->padding[0] = 0.0f;
            cb->padding[1] = 0.0f;
            context_->Unmap(scaleConstantBuffer_, 0);
        }
    }

    float clearColor[4] = { 0.0f, 0.0f, 0.0f, 1.0f };

    ID3D11Texture2D* backBuffer = nullptr;
    HRESULT hr = swapChain_->GetBuffer(
        0, __uuidof(ID3D11Texture2D),
        reinterpret_cast<void**>(&backBuffer)
    );

    if (FAILED(hr) || !backBuffer)
    {
        return;
    }

    ID3D11RenderTargetView* rtv = nullptr;
    hr = device_->CreateRenderTargetView(backBuffer, nullptr, &rtv);
    backBuffer->Release();

    if (FAILED(hr) || !rtv)
    {
        return;
    }

    context_->OMSetRenderTargets(1, &rtv, nullptr);
    context_->ClearRenderTargetView(rtv, clearColor);

    D3D11_VIEWPORT viewport = {};
    viewport.Width    = static_cast<float>(screenWidth_);
    viewport.Height   = static_cast<float>(screenHeight_);
    viewport.MinDepth = 0.0f;
    viewport.MaxDepth = 1.0f;
    viewport.TopLeftX = 0.0f;
    viewport.TopLeftY = 0.0f;

    context_->RSSetViewports(1, &viewport);

    context_->IASetInputLayout(inputLayout_);
    context_->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);

    UINT stride = sizeof(Vertex);
    UINT offset = 0;
    context_->IASetVertexBuffers(0, 1, &vertexBuffer_, &stride, &offset);

    context_->VSSetShader(vertexShader_, nullptr, 0);
    context_->VSSetConstantBuffers(0, 1, &scaleConstantBuffer_);
    context_->PSSetShader(pixelShader_, nullptr, 0);
    context_->PSSetShaderResources(0, 1, &textureSRV_);
    context_->PSSetSamplers(0, 1, &samplerState_);

    context_->OMSetBlendState(blendState_, nullptr, 0xFFFFFFFF);

    context_->Draw(4, 0);

    rtv->Release();

    swapChain_->Present(1, 0);
}


void D3D11Renderer::computeScaleFactors(const VideoFrame& frame,
                                         float& outScaleX,
                                         float& outScaleY) const
{
    (void)frame;

    double screenW = static_cast<double>(screenWidth_);
    double screenH = static_cast<double>(screenHeight_);

    if (screenW <= 0.0 || screenH <= 0.0)
    {
        outScaleX = 1.0f;
        outScaleY = 1.0f;
        return;
    }

    double texW = static_cast<double>(bgraWidth_);
    double texH = static_cast<double>(bgraHeight_);

    if (texW <= 0.0 || texH <= 0.0)
    {
        outScaleX = 1.0f;
        outScaleY = 1.0f;
        return;
    }

    outScaleX = static_cast<float>(texW / screenW);
    outScaleY = static_cast<float>(texH / screenH);
}


int D3D11Renderer::chooseSwscaleFlags(int srcWidth,  int srcHeight,
                                       int dstWidth,  int dstHeight) const
{
    bool downscaling = (srcWidth > dstWidth) || (srcHeight > dstHeight);

    if (downscaling)
    {
        return SWS_LANCZOS;
    }

    return SWS_BICUBIC;
}


bool D3D11Renderer::convertFrameToBGRA(const VideoFrame& frame)
{
    int srcWidth  = frame.width();
    int srcHeight = frame.height();
    AVPixelFormat srcFormat = frame.pixelFormat();

    if (srcWidth <= 0 || srcHeight <= 0 || srcFormat == AV_PIX_FMT_NONE)
    {
        return false;
    }

    if (screenWidth_ <= 0)  screenWidth_  = srcWidth;
    if (screenHeight_ <= 0) screenHeight_ = srcHeight;

    int dstWidth  = 0;
    int dstHeight = 0;

    if (scalingMode_ == "fill")
    {
        double scale = std::max(
            static_cast<double>(screenWidth_)  / static_cast<double>(srcWidth),
            static_cast<double>(screenHeight_) / static_cast<double>(srcHeight)
        );

        dstWidth  = static_cast<int>(srcWidth  * scale + 0.5);
        dstHeight = static_cast<int>(srcHeight * scale + 0.5);
    }
    else
    {
        double scale = std::min(
            static_cast<double>(screenWidth_)  / static_cast<double>(srcWidth),
            static_cast<double>(screenHeight_) / static_cast<double>(srcHeight)
        );

        dstWidth  = static_cast<int>(srcWidth  * scale + 0.5);
        dstHeight = static_cast<int>(srcHeight * scale + 0.5);
    }

    if (dstWidth  < 1) dstWidth  = 1;
    if (dstHeight < 1) dstHeight = 1;

    int flags = chooseSwscaleFlags(srcWidth, srcHeight, dstWidth, dstHeight);

    swsContext_ = sws_getCachedContext(
        swsContext_,
        srcWidth,
        srcHeight,
        srcFormat,
        dstWidth,
        dstHeight,
        AV_PIX_FMT_BGRA,
        flags,
        nullptr,
        nullptr,
        nullptr
    );

    if (!swsContext_)
    {
        return false;
    }

    if (bgraWidth_ != dstWidth || bgraHeight_ != dstHeight)
    {
        bgraWidth_  = dstWidth;
        bgraHeight_ = dstHeight;
        bgraBuffer_.resize(
            static_cast<size_t>(bgraWidth_) * bgraHeight_ * 4
        );
    }

    uint8_t* dstData[4]    = { bgraBuffer_.data(), nullptr, nullptr, nullptr };
    int      dstLinesize[4] = { bgraWidth_ * 4, 0, 0, 0 };

    const uint8_t* const* srcData = reinterpret_cast<const uint8_t* const*>(
        frame.frame()->data
    );

    int result = sws_scale(
        swsContext_,
        srcData,
        frame.frame()->linesize,
        0,
        srcHeight,
        dstData,
        dstLinesize
    );

    return result > 0;
}


bool D3D11Renderer::updateTexture(int width, int height)
{
    if (texture_)
    {
        texture_->Release();
        texture_ = nullptr;
    }

    if (textureSRV_)
    {
        textureSRV_->Release();
        textureSRV_ = nullptr;
    }

    D3D11_TEXTURE2D_DESC texDesc = {};
    texDesc.Width            = width;
    texDesc.Height           = height;
    texDesc.MipLevels        = 1;
    texDesc.ArraySize        = 1;
    texDesc.Format           = DXGI_FORMAT_B8G8R8A8_UNORM;
    texDesc.SampleDesc.Count = 1;
    texDesc.Usage            = D3D11_USAGE_DEFAULT;
    texDesc.BindFlags        = D3D11_BIND_SHADER_RESOURCE;
    texDesc.CPUAccessFlags   = 0;

    HRESULT hr = device_->CreateTexture2D(&texDesc, nullptr, &texture_);
    if (FAILED(hr))
    {
        return false;
    }

    hr = device_->CreateShaderResourceView(texture_, nullptr, &textureSRV_);
    if (FAILED(hr))
    {
        texture_->Release();
        texture_ = nullptr;
        return false;
    }

    textureWidth_  = width;
    textureHeight_ = height;

    return true;
}


void D3D11Renderer::resize()
{
    if (!initialized_ || !swapChain_)
    {
        return;
    }

    screenWidth_  = GetSystemMetrics(SM_CXVIRTUALSCREEN);
    screenHeight_ = GetSystemMetrics(SM_CYVIRTUALSCREEN);

    if (screenWidth_ <= 0)  screenWidth_  = 1920;
    if (screenHeight_ <= 0) screenHeight_ = 1080;

    if (textureSRV_)
    {
        ID3D11ShaderResourceView* nullSRV = nullptr;
        context_->PSSetShaderResources(0, 1, &nullSRV);
    }

    HRESULT hr = swapChain_->ResizeBuffers(0, 0, 0, DXGI_FORMAT_UNKNOWN, 0);

    if (FAILED(hr))
    {
        releaseResources();
    }
}


void D3D11Renderer::releaseResources()
{
    if (scaleConstantBuffer_)
    {
        scaleConstantBuffer_->Release();
        scaleConstantBuffer_ = nullptr;
    }

    if (swsContext_)
    {
        sws_freeContext(swsContext_);
        swsContext_ = nullptr;
    }

    if (blendState_)
    {
        blendState_->Release();
        blendState_ = nullptr;
    }

    if (samplerState_)
    {
        samplerState_->Release();
        samplerState_ = nullptr;
    }

    if (textureSRV_)
    {
        textureSRV_->Release();
        textureSRV_ = nullptr;
    }

    if (texture_)
    {
        texture_->Release();
        texture_ = nullptr;
    }

    if (vertexBuffer_)
    {
        vertexBuffer_->Release();
        vertexBuffer_ = nullptr;
    }

    if (inputLayout_)
    {
        inputLayout_->Release();
        inputLayout_ = nullptr;
    }

    if (pixelShader_)
    {
        pixelShader_->Release();
        pixelShader_ = nullptr;
    }

    if (vertexShader_)
    {
        vertexShader_->Release();
        vertexShader_ = nullptr;
    }

    if (swapChain_)
    {
        swapChain_->Release();
        swapChain_ = nullptr;
    }

    if (context_)
    {
        context_->ClearState();
        context_->Flush();
        context_->Release();
        context_ = nullptr;
    }

    if (device_)
    {
        device_->Release();
        device_ = nullptr;
    }

    initialized_ = false;
}
