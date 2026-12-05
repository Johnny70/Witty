// MODULE: render/image_bitmap_cache
// RESPONSIBILITY: Implementation of ImageBitmapCache.
// DEPENDS ON: render/image_bitmap_cache.h
// EXPOSES: see image_bitmap_cache.h
#include "render/image_bitmap_cache.h"

#include <cstdint>
#include <vector>

#include "log/log.h"
#include "render/png_decoder.h"

namespace witty {

namespace {

// Direct2D wants premultiplied BGRA; the protocol delivers straight RGBA.
std::vector<std::uint8_t> premultiplied_bgra_from_rgba(const std::string& rgba) {
    std::vector<std::uint8_t> pixels(rgba.size());
    for (size_t offset = 0; offset + 3 < rgba.size(); offset += 4) {
        unsigned alpha = static_cast<std::uint8_t>(rgba[offset + 3]);
        for (size_t channel = 0; channel < 3; ++channel) {
            unsigned value = static_cast<std::uint8_t>(rgba[offset + channel]);
            pixels[offset + 2 - channel] = static_cast<std::uint8_t>((value * alpha + 127) / 255);
        }
        pixels[offset + 3] = static_cast<std::uint8_t>(alpha);
    }
    return pixels;
}

Microsoft::WRL::ComPtr<ID2D1Bitmap> create_bitmap(ID2D1DeviceContext* context, const Image& image) {
    std::vector<std::uint8_t> pixels;
    std::string error;
    if (image.format == ImageFormat::Png) {
        if (!decode_png_to_bgra(image.data, image.width, image.height, pixels, error)) {
            log_error("graphics", "image " + std::to_string(image.id) + ": " + error);
            return nullptr;
        }
    } else {
        pixels = premultiplied_bgra_from_rgba(image.data);
    }
    D2D1_BITMAP_PROPERTIES properties = D2D1::BitmapProperties(
        D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED));
    Microsoft::WRL::ComPtr<ID2D1Bitmap> bitmap;
    HRESULT result = context->CreateBitmap(
        D2D1::SizeU(static_cast<UINT32>(image.width), static_cast<UINT32>(image.height)),
        pixels.data(), static_cast<UINT32>(image.width) * 4, properties, &bitmap);
    if (FAILED(result)) {
        log_error("graphics", "image " + std::to_string(image.id) + ": CreateBitmap failed (hresult " +
                                  std::to_string(static_cast<long>(result)) + ")");
        return nullptr;
    }
    return bitmap;
}

}  // namespace

void ImageBitmapCache::begin_frame() {
    for (auto& entry : entries_) {
        entry.second.used = false;
    }
}

ID2D1Bitmap* ImageBitmapCache::get(ID2D1DeviceContext* context,
                                   const std::shared_ptr<const Image>& image) {
    auto found = entries_.find(image.get());
    if (found == entries_.end()) {
        Entry entry;
        entry.image = image;
        entry.bitmap = create_bitmap(context, *image);  // a failed image stays cached as null
        found = entries_.emplace(image.get(), std::move(entry)).first;
    }
    found->second.used = true;
    return found->second.bitmap.Get();
}

void ImageBitmapCache::end_frame() {
    for (auto entry = entries_.begin(); entry != entries_.end();) {
        entry = entry->second.used ? std::next(entry) : entries_.erase(entry);
    }
}

void ImageBitmapCache::clear() { entries_.clear(); }

size_t ImageBitmapCache::size() const { return entries_.size(); }

}  // namespace witty
