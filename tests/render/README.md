# tests/render

**Responsibility:** Tests for `src/render`. `d3d_renderer_test` draws to a hidden window and reads back pixels (needs a Direct3D 11 device; WARP is used if there is no GPU).

**Contents:** Test executables registered in the root `CMakeLists.txt`.

**Contents:** `png_decoder_test` (WIC decode to BGRA, failures), `image_bitmap_cache_test` (bitmap per image, release, clear; WARP device), `d3d_renderer_test` (also the crawl theme), `crawl_geometry_test` (matrix, far edge, star field), `rain_geometry_test` (columns, head, fade and glyphs are deterministic and in range), `retro_motion_test` (motion is deterministic, small and keeps moving), `color_resolver_test`, `dwrite_font_test`.

**Allowed dependencies:** `src/render`, `src/window` and `tests/check.h`.

**Linux (phase 3):** `pixel_canvas_test`, `software_scene_painter_test` (portable, fake square font), `software_renderer_test` (Linux only: real fontconfig/FreeType font, no window).

**Phase 4:** `software_frame_painter_test` (no effect equals the flat scene; Crt scanlines, dark corners and no motion; Retro deterministic with glow; rain dims and draws green; crawl keeps the typing line in front).
