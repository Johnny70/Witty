// MODULE: render/software_frame_painter
// RESPONSIBILITY: Implementation of paint_frame_software.
// DEPENDS ON: render/software_frame_painter.h, render/software_scene_painter.h, render/software_crawl_effect.h,
//             render/software_retro_effect.h, render/software_rain_effect.h
// EXPOSES: see software_frame_painter.h
#include "render/software_frame_painter.h"

#include "render/software_crawl_effect.h"
#include "render/software_rain_effect.h"
#include "render/software_retro_effect.h"
#include "render/software_scene_painter.h"

namespace witty {

void paint_frame_software(PixelCanvas& canvas, PixelCanvas& scratch, GlyphSource& font, const SceneView& scene) {
    switch (scene.theme.effect) {
        case ScreenEffect::Crawl:
            paint_scene_crawl_software(canvas, scratch, font, scene);
            break;
        case ScreenEffect::Retro:
        case ScreenEffect::Crt:
            paint_scene_software(canvas, font, scene);
            apply_retro_effect(canvas, scene);
            break;
        case ScreenEffect::None:
            paint_scene_software(canvas, font, scene);
            break;
    }
    if (scene.screensaver_running) {
        apply_rain_effect(canvas, font, scene.effect_time_ms);
    }
}

}  // namespace witty
