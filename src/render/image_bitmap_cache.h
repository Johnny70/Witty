// MODULE: render/image_bitmap_cache
// RESPONSIBILITY: Keep one GPU bitmap per terminal image and drop bitmaps no frame uses any more.
// DEPENDS ON: Direct2D, render/png_decoder.h, vt/graphics/image.h, log/log.h
// EXPOSES: ImageBitmapCache
#pragma once

#include <d2d1_1.h>
#include <wrl/client.h>

#include <map>
#include <memory>

#include "vt/graphics/image.h"

namespace witty {

// Bitmaps belong to one Direct2D device: call clear() whenever the device is recreated.
class ImageBitmapCache {
public:
    void begin_frame();
    // Returns nullptr when the image cannot be turned into a bitmap (logged once per image).
    ID2D1Bitmap* get(ID2D1DeviceContext* context, const std::shared_ptr<const Image>& image);
    // Releases bitmaps that were not requested since begin_frame().
    void end_frame();
    void clear();
    size_t size() const;

private:
    struct Entry {
        std::shared_ptr<const Image> image;  // keeps the key address from being reused
        Microsoft::WRL::ComPtr<ID2D1Bitmap> bitmap;
        bool used = false;
    };

    std::map<const Image*, Entry> entries_;
};

}  // namespace witty
