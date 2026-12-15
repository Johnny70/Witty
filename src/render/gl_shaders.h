// MODULE: render/gl_shaders
// RESPONSIBILITY: The GLSL sources of every pass: quads, blur, retro screen, tilted crawl, plain copy.
// DEPENDS ON: standard library
// EXPOSES: kQuadVertex, kQuadFragment, kFullscreenVertex, kBlurFragment, kRetroFragment, kCrawlFragment
#pragma once

namespace witty {

// Quads of the batch: positions in pixels from the top left, premultiplied output.
extern const char* const kQuadVertex;
extern const char* const kQuadFragment;
// One triangle that covers the screen; the fragment shaders work from gl_FragCoord.
extern const char* const kFullscreenVertex;
// Separable 9 tap triangle blur (the same as two box blurs of 5 taps), direction in u_direction.
extern const char* const kBlurFragment;
// Glow, scanlines, vignette, wobble, flicker and the rolling band of the retro and crt looks.
extern const char* const kRetroFragment;
// The picture tilted away like the Star Wars crawl, blended over what is already there.
extern const char* const kCrawlFragment;

}  // namespace witty
