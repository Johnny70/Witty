// MODULE: render/graphics_device
// RESPONSIBILITY: Direct3D 11 device, DXGI swap chain and the Direct2D context drawing into it.
// DEPENDS ON: Direct3D 11, DXGI, Direct2D, render/hresult_check.h, log/log.h
// EXPOSES: GraphicsDevice
#pragma once

#include <d2d1_1.h>
#include <d3d11.h>
#include <dxgi1_2.h>
#include <wrl/client.h>

#include <cstdint>

namespace witty {

class GraphicsDevice {
public:
    // Hardware device with WARP (software) fallback. Throws std::runtime_error on failure.
    GraphicsDevice(HWND window, int width_pixels, int height_pixels);

    // Valid for as long as this object lives. Draw between BeginDraw and EndDraw.
    ID2D1DeviceContext* context() const;
    // Throws std::runtime_error on failure.
    void resize(int width_pixels, int height_pixels);
    // Returns false when the device was lost and the GraphicsDevice must be recreated.
    bool present();
    // Reads one pixel (B | G << 8 | R << 16 | A << 24) of the frame drawn since the last
    // present(). Used by tests and diagnostics. Returns false if outside the frame.
    bool read_pixel(int x, int y, std::uint32_t& bgra);

private:
    void create_d3d_device();
    void create_swap_chain(HWND window, int width_pixels, int height_pixels);
    void create_direct2d_context();
    void create_target_bitmap();

    Microsoft::WRL::ComPtr<ID3D11Device> d3d_device_;
    Microsoft::WRL::ComPtr<ID3D11DeviceContext> d3d_context_;
    Microsoft::WRL::ComPtr<IDXGISwapChain1> swap_chain_;
    Microsoft::WRL::ComPtr<ID2D1DeviceContext> context_;
    Microsoft::WRL::ComPtr<ID2D1Bitmap1> target_bitmap_;
};

}  // namespace witty
