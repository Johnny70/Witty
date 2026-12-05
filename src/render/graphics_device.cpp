// MODULE: render/graphics_device
// RESPONSIBILITY: Implementation of the Direct3D/DXGI/Direct2D setup.
// DEPENDS ON: render/graphics_device.h
// EXPOSES: see graphics_device.h
#include "render/graphics_device.h"

#include <algorithm>
#include <string>

#include "log/log.h"
#include "render/hresult_check.h"

namespace witty {

using Microsoft::WRL::ComPtr;

GraphicsDevice::GraphicsDevice(HWND window, int width_pixels, int height_pixels) {
    create_d3d_device();
    create_swap_chain(window, std::max(1, width_pixels), std::max(1, height_pixels));
    create_direct2d_context();
    create_target_bitmap();
}

ID2D1DeviceContext* GraphicsDevice::context() const { return context_.Get(); }

void GraphicsDevice::create_d3d_device() {
    UINT flags = D3D11_CREATE_DEVICE_BGRA_SUPPORT;
    HRESULT result = D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, flags, nullptr,
                                       0, D3D11_SDK_VERSION, &d3d_device_, nullptr, &d3d_context_);
    if (FAILED(result)) {
        log_error("graphics", "hardware Direct3D 11 device failed (hresult " +
                                  std::to_string(static_cast<long>(result)) +
                                  "), falling back to WARP");
        result = D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_WARP, nullptr, flags, nullptr, 0,
                                   D3D11_SDK_VERSION, &d3d_device_, nullptr, &d3d_context_);
    }
    throw_if_failed(result, "D3D11CreateDevice");
}

void GraphicsDevice::create_swap_chain(HWND window, int width_pixels, int height_pixels) {
    ComPtr<IDXGIDevice> dxgi_device;
    throw_if_failed(d3d_device_.As(&dxgi_device), "QueryInterface(IDXGIDevice)");
    ComPtr<IDXGIAdapter> adapter;
    throw_if_failed(dxgi_device->GetAdapter(&adapter), "IDXGIDevice::GetAdapter");
    ComPtr<IDXGIFactory2> factory;
    throw_if_failed(adapter->GetParent(IID_PPV_ARGS(&factory)), "IDXGIAdapter::GetParent");

    DXGI_SWAP_CHAIN_DESC1 description = {};
    description.Width = static_cast<UINT>(width_pixels);
    description.Height = static_cast<UINT>(height_pixels);
    description.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
    description.SampleDesc.Count = 1;
    description.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    description.BufferCount = 2;
    description.SwapEffect = DXGI_SWAP_EFFECT_FLIP_SEQUENTIAL;
    throw_if_failed(factory->CreateSwapChainForHwnd(d3d_device_.Get(), window, &description,
                                                    nullptr, nullptr, &swap_chain_),
                    "CreateSwapChainForHwnd");
    throw_if_failed(factory->MakeWindowAssociation(window, DXGI_MWA_NO_ALT_ENTER),
                    "MakeWindowAssociation");
}

void GraphicsDevice::create_direct2d_context() {
    ComPtr<ID2D1Factory1> factory;
    throw_if_failed(D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED, __uuidof(ID2D1Factory1),
                                      nullptr, reinterpret_cast<void**>(factory.GetAddressOf())),
                    "D2D1CreateFactory");
    ComPtr<IDXGIDevice> dxgi_device;
    throw_if_failed(d3d_device_.As(&dxgi_device), "QueryInterface(IDXGIDevice)");
    ComPtr<ID2D1Device> device;
    throw_if_failed(factory->CreateDevice(dxgi_device.Get(), &device), "ID2D1Factory1::CreateDevice");
    throw_if_failed(device->CreateDeviceContext(D2D1_DEVICE_CONTEXT_OPTIONS_NONE, &context_),
                    "CreateDeviceContext");
    context_->SetDpi(96.0f, 96.0f);
}

void GraphicsDevice::create_target_bitmap() {
    ComPtr<IDXGISurface> surface;
    throw_if_failed(swap_chain_->GetBuffer(0, IID_PPV_ARGS(&surface)), "IDXGISwapChain::GetBuffer");
    D2D1_BITMAP_PROPERTIES1 properties = D2D1::BitmapProperties1(
        D2D1_BITMAP_OPTIONS_TARGET | D2D1_BITMAP_OPTIONS_CANNOT_DRAW,
        D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_IGNORE), 96.0f, 96.0f);
    throw_if_failed(context_->CreateBitmapFromDxgiSurface(surface.Get(), &properties,
                                                          &target_bitmap_),
                    "CreateBitmapFromDxgiSurface");
    context_->SetTarget(target_bitmap_.Get());
}

void GraphicsDevice::resize(int width_pixels, int height_pixels) {
    context_->SetTarget(nullptr);
    target_bitmap_.Reset();
    throw_if_failed(swap_chain_->ResizeBuffers(0, static_cast<UINT>(std::max(1, width_pixels)),
                                               static_cast<UINT>(std::max(1, height_pixels)),
                                               DXGI_FORMAT_UNKNOWN, 0),
                    "ResizeBuffers");
    create_target_bitmap();
}

bool GraphicsDevice::present() {
    HRESULT result = swap_chain_->Present(1, 0);
    if (result == DXGI_ERROR_DEVICE_REMOVED || result == DXGI_ERROR_DEVICE_RESET) {
        return false;
    }
    throw_if_failed(result, "Present");
    return true;
}

bool GraphicsDevice::read_pixel(int x, int y, std::uint32_t& bgra) {
    ComPtr<ID3D11Texture2D> back_buffer;
    throw_if_failed(swap_chain_->GetBuffer(0, IID_PPV_ARGS(&back_buffer)), "GetBuffer");
    D3D11_TEXTURE2D_DESC description = {};
    back_buffer->GetDesc(&description);
    if (x < 0 || y < 0 || x >= static_cast<int>(description.Width) ||
        y >= static_cast<int>(description.Height)) {
        return false;
    }
    description.Usage = D3D11_USAGE_STAGING;
    description.BindFlags = 0;
    description.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
    description.MiscFlags = 0;
    ComPtr<ID3D11Texture2D> staging;
    throw_if_failed(d3d_device_->CreateTexture2D(&description, nullptr, &staging),
                    "CreateTexture2D(staging)");
    d3d_context_->CopyResource(staging.Get(), back_buffer.Get());
    D3D11_MAPPED_SUBRESOURCE mapped = {};
    throw_if_failed(d3d_context_->Map(staging.Get(), 0, D3D11_MAP_READ, 0, &mapped), "Map");
    const auto* row = static_cast<const std::uint8_t*>(mapped.pData) +
                      static_cast<size_t>(y) * mapped.RowPitch;
    bgra = reinterpret_cast<const std::uint32_t*>(row)[x];
    d3d_context_->Unmap(staging.Get(), 0);
    return true;
}

}  // namespace witty
