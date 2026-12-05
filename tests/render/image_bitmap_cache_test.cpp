// MODULE: tests/render/image_bitmap_cache_test
// RESPONSIBILITY: Test that bitmaps are created once per image, released when unused and cleared.
// DEPENDS ON: render/image_bitmap_cache.h, Direct3D 11 (WARP), Direct2D
// EXPOSES: main
#include <d2d1_1.h>
#include <d3d11.h>
#include <dxgi.h>
#include <wrl/client.h>

#include <memory>
#include <string>

#include "check.h"
#include "render/image_bitmap_cache.h"

namespace {

using Microsoft::WRL::ComPtr;

// A Direct2D context on a WARP device: enough to create bitmaps, no window needed.
bool create_context(ComPtr<ID2D1DeviceContext>& context) {
    ComPtr<ID3D11Device> d3d_device;
    if (FAILED(D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_WARP, nullptr, D3D11_CREATE_DEVICE_BGRA_SUPPORT,
                                 nullptr, 0, D3D11_SDK_VERSION, &d3d_device, nullptr, nullptr))) {
        return false;
    }
    ComPtr<IDXGIDevice> dxgi_device;
    ComPtr<ID2D1Factory1> factory;
    ComPtr<ID2D1Device> d2d_device;
    return SUCCEEDED(d3d_device.As(&dxgi_device)) &&
           SUCCEEDED(D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED, factory.GetAddressOf())) &&
           SUCCEEDED(factory->CreateDevice(dxgi_device.Get(), &d2d_device)) &&
           SUCCEEDED(d2d_device->CreateDeviceContext(D2D1_DEVICE_CONTEXT_OPTIONS_NONE, &context));
}

std::shared_ptr<const witty::Image> rgba_image(int id) {
    auto image = std::make_shared<witty::Image>();
    image->id = id;
    image->width = 2;
    image->height = 1;
    image->data = std::string("\xff\x00\x00\xff\x00\xff\x00\x80", 8);
    return image;
}

std::shared_ptr<const witty::Image> broken_png_image() {
    auto image = std::make_shared<witty::Image>();
    image->id = 9;
    image->width = 2;
    image->height = 1;
    image->format = witty::ImageFormat::Png;
    image->data = "not a png";
    return image;
}

int test_bitmap_is_created_once_and_released_when_unused() {
    ComPtr<ID2D1DeviceContext> context;
    CHECK(create_context(context));
    witty::ImageBitmapCache cache;
    std::shared_ptr<const witty::Image> image = rgba_image(1);

    cache.begin_frame();
    ID2D1Bitmap* first = cache.get(context.Get(), image);
    CHECK(first != nullptr && first->GetPixelSize().width == 2);
    CHECK(cache.get(context.Get(), image) == first);  // same bitmap within and across frames
    cache.end_frame();
    CHECK(cache.size() == 1);

    cache.begin_frame();
    CHECK(cache.get(context.Get(), image) == first);
    cache.end_frame();
    CHECK(cache.size() == 1);

    cache.begin_frame();  // the image is not drawn in this frame
    cache.end_frame();
    CHECK(cache.size() == 0);
    return 0;
}

int test_undecodable_image_gives_null_and_clear_empties_the_cache() {
    ComPtr<ID2D1DeviceContext> context;
    CHECK(create_context(context));
    witty::ImageBitmapCache cache;
    cache.begin_frame();
    CHECK(cache.get(context.Get(), broken_png_image()) == nullptr);
    CHECK(cache.get(context.Get(), rgba_image(2)) != nullptr);
    cache.end_frame();
    CHECK(cache.size() == 2);  // a failed image stays cached as null so it is logged only once
    cache.clear();
    CHECK(cache.size() == 0);
    return 0;
}

}  // namespace

int main() {
    int failures = test_bitmap_is_created_once_and_released_when_unused() +
                   test_undecodable_image_gives_null_and_clear_empties_the_cache();
    return failures == 0 ? 0 : 1;
}
