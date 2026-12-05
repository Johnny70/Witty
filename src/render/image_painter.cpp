// MODULE: render/image_painter
// RESPONSIBILITY: Implementation of paint_images.
// DEPENDS ON: render/image_painter.h
// EXPOSES: see image_painter.h
#include "render/image_painter.h"

namespace witty {

void paint_images(const Painter& painter, ImageBitmapCache& cache,
                  const std::vector<VisiblePlacement>& placements, bool below_text) {
    float cell_width = painter.font->cell_width();
    float cell_height = painter.font->cell_height();
    for (const VisiblePlacement& placement : placements) {
        if ((placement.z_index < 0) != below_text) {
            continue;
        }
        ID2D1Bitmap* bitmap = cache.get(painter.context, placement.image);
        if (bitmap == nullptr) {
            continue;
        }
        float left = static_cast<float>(placement.column) * cell_width + static_cast<float>(placement.offset_x);
        float top = static_cast<float>(placement.row) * cell_height + static_cast<float>(placement.offset_y);
        D2D1_RECT_F destination = D2D1::RectF(left, top, left + static_cast<float>(placement.display_width),
                                              top + static_cast<float>(placement.display_height));
        D2D1_RECT_F source =
            D2D1::RectF(static_cast<float>(placement.source_x), static_cast<float>(placement.source_y),
                        static_cast<float>(placement.source_x + placement.source_width),
                        static_cast<float>(placement.source_y + placement.source_height));
        painter.context->DrawBitmap(bitmap, &destination, 1.0f, D2D1_INTERPOLATION_MODE_LINEAR, &source,
                                    nullptr);
    }
}

}  // namespace witty
