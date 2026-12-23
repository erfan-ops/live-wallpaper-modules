#pragma once

#include <Windows.h>
#include <video_frame.hpp>

#include <d3d11.h>
#include <dxgi.h>
#include <d3dcompiler.h>

extern "C" {
#include <libswscale/swscale.h>
}

#include <vector>
#include <cstdint>
#include <string>

class D3D11Renderer
{
public:

    explicit D3D11Renderer(HWND hwnd);

    ~D3D11Renderer();

    D3D11Renderer(const D3D11Renderer&) = delete;
    D3D11Renderer& operator=(const D3D11Renderer&) = delete;
    D3D11Renderer(D3D11Renderer&&) = delete;
    D3D11Renderer& operator=(D3D11Renderer&&) = delete;

    bool initialize();

    void setScalingMode(const std::string& mode);

    void render(const VideoFrame& frame);

    void resize();

    struct Vertex
    {
        float x, y;
        float u, v;
    };

private:

    struct ScaleConstantBuffer
    {
        float scaleX;
        float scaleY;
        float padding[2];
    };

    bool createDeviceAndSwapChain();

    bool createShaders();

    bool createQuadGeometry();

    bool createSamplerState();

    bool createBlendState();

    bool createConstantBuffer();

    bool convertFrameToBGRA(const VideoFrame& frame);

    bool updateTexture(int width, int height);

    void computeScaleFactors(const VideoFrame& frame,
                             float& outScaleX, float& outScaleY) const;

    int chooseSwscaleFlags(int srcWidth, int srcHeight,
                           int dstWidth,  int dstHeight) const;

    void releaseResources();

    HWND hwnd_;

    ID3D11Device*           device_;
    ID3D11DeviceContext*    context_;
    IDXGISwapChain*         swapChain_;

    ID3D11VertexShader*     vertexShader_;
    ID3D11PixelShader*      pixelShader_;
    ID3D11InputLayout*      inputLayout_;

    ID3D11Buffer*           vertexBuffer_;
    ID3D11Buffer*           scaleConstantBuffer_;

    ID3D11Texture2D*        texture_;
    ID3D11ShaderResourceView* textureSRV_;

    ID3D11SamplerState*     samplerState_;
    ID3D11BlendState*       blendState_;

    SwsContext*             swsContext_;
    std::vector<uint8_t>    bgraBuffer_;
    int                     bgraWidth_;
    int                     bgraHeight_;

    int                     textureWidth_;
    int                     textureHeight_;

    int                     screenWidth_;
    int                     screenHeight_;

    float                   currentScaleX_;
    float                   currentScaleY_;

    std::string             scalingMode_;

    bool                    initialized_;
};
