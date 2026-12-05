// MODULE: render/render_layer
// RESPONSIBILITY: Implementation of the render layer.
// DEPENDS ON: render/render_layer.h
// EXPOSES: see render_layer.h
#include "render/render_layer.h"

namespace witty {

HRESULT RenderLayer::ensure(ID2D1DeviceContext* context, D2D1_SIZE_U size) {
    if (bitmap_ != nullptr && size_.width == size.width && size_.height == size.height) {
        return S_OK;
    }
    clear();
    float dpi_x = 96.0f;
    float dpi_y = 96.0f;
    context->GetDpi(&dpi_x, &dpi_y);
    D2D1_BITMAP_PROPERTIES1 properties = D2D1::BitmapProperties1(
        D2D1_BITMAP_OPTIONS_TARGET, D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED),
        dpi_x, dpi_y);
    HRESULT result = context->CreateBitmap(size, nullptr, 0, &properties, &bitmap_);
    if (FAILED(result)) {
        clear();
        return result;
    }
    size_ = size;
    return S_OK;
}

void RenderLayer::begin(ID2D1DeviceContext* context) {
    context->GetTarget(&window_target_);
    context->SetTarget(bitmap_.Get());
    context->BeginDraw();
    context->Clear(D2D1::ColorF(0.0f, 0.0f, 0.0f, 0.0f));
}

HRESULT RenderLayer::end(ID2D1DeviceContext* context) {
    HRESULT result = context->EndDraw();
    context->SetTarget(window_target_.Get());
    window_target_.Reset();
    return result;
}

void RenderLayer::clear() {
    bitmap_.Reset();
    window_target_.Reset();
    size_ = {0, 0};
}

}  // namespace witty
