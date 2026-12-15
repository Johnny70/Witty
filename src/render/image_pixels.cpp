// MODULE: render/image_pixels
// RESPONSIBILITY: Implementation of decoded_image_pixels.
// DEPENDS ON: render/image_pixels.h, render/png_decoder.h, log/log.h
// EXPOSES: see image_pixels.h
#include "render/image_pixels.h"

#include <list>
#include <string>

#include "log/log.h"
#include "render/png_decoder.h"

namespace witty {

namespace {

constexpr size_t kCachedImages = 16;

struct Decoded {
    std::shared_ptr<const Image> image;  // keeps the key address from being reused
    std::vector<std::uint8_t> bgra;      // premultiplied; empty when the image cannot be shown
};

std::list<Decoded>& cache() {
    static std::list<Decoded> entries;
    return entries;
}

// The decoded pixels of `image` (most recently used first in the cache); null when it cannot be decoded.
const std::vector<std::uint8_t>* decoded_pixels_cached(const std::shared_ptr<const Image>& image) {
    std::list<Decoded>& entries = cache();
    for (auto entry = entries.begin(); entry != entries.end(); ++entry) {
        if (entry->image == image) {
            entries.splice(entries.begin(), entries, entry);
            return entries.front().bgra.empty() ? nullptr : &entries.front().bgra;
        }
    }
    Decoded decoded;
    decoded.image = image;
    std::string error;
    if (image->format == ImageFormat::Png) {
        if (!decode_png_to_bgra(image->data, image->width, image->height, decoded.bgra, error)) {
            log_error("graphics", "image " + std::to_string(image->id) + ": " + error);
            decoded.bgra.clear();
        }
    } else if (image->data.size() == static_cast<size_t>(image->width) * static_cast<size_t>(image->height) * 4) {
        decoded.bgra.resize(image->data.size());
        for (size_t offset = 0; offset + 3 < image->data.size(); offset += 4) {
            unsigned alpha = static_cast<std::uint8_t>(image->data[offset + 3]);
            for (size_t channel = 0; channel < 3; ++channel) {
                unsigned value = static_cast<std::uint8_t>(image->data[offset + channel]);
                decoded.bgra[offset + 2 - channel] = static_cast<std::uint8_t>((value * alpha + 127) / 255);
            }
            decoded.bgra[offset + 3] = static_cast<std::uint8_t>(alpha);
        }
    }
    entries.push_front(std::move(decoded));
    while (entries.size() > kCachedImages) {
        entries.pop_back();
    }
    return entries.front().bgra.empty() ? nullptr : &entries.front().bgra;
}

}  // namespace

const std::vector<std::uint8_t>* decoded_image_pixels(const std::shared_ptr<const Image>& image) {
    return decoded_pixels_cached(image);
}

}  // namespace witty
