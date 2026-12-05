// MODULE: render/render_layer
// RESPONSIBILITY: An offscreen bitmap the size of the window that the screen effects draw the flat picture into first.
// DEPENDS ON: Direct2D
// EXPOSES: RenderLayer
#pragma once

#include <d2d1_1.h>
#include <wrl/client.h>

namespace witty {

class RenderLayer {
public:
    // Makes sure the layer exists and has `size` (pixels); a new bitmap replaces one of another size.
    HRESULT ensure(ID2D1DeviceContext* context, D2D1_SIZE_U size);

    // Starts drawing into the layer (transparent at first). Every begin() needs an end().
    void begin(ID2D1DeviceContext* context);

    // Ends the drawing and gives the context its window target back. Returns EndDraw's HRESULT.
    HRESULT end(ID2D1DeviceContext* context);

    ID2D1Bitmap1* bitmap() const { return bitmap_.Get(); }

    // Forgets the GPU object (the device is gone).
    void clear();

private:
    Microsoft::WRL::ComPtr<ID2D1Bitmap1> bitmap_;
    Microsoft::WRL::ComPtr<ID2D1Image> window_target_;
    D2D1_SIZE_U size_ = {0, 0};
};

}  // namespace witty
