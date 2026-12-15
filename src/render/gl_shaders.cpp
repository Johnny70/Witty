// MODULE: render/gl_shaders
// RESPONSIBILITY: The GLSL sources, see gl_shaders.h.
// DEPENDS ON: render/gl_shaders.h
// EXPOSES: see gl_shaders.h
#include "render/gl_shaders.h"

namespace witty {

const char* const kQuadVertex = R"glsl(#version 330 core
layout(location = 0) in vec2 a_position;
layout(location = 1) in vec2 a_uv;
layout(location = 2) in vec4 a_color;
uniform vec2 u_size;
out vec2 v_uv;
out vec4 v_color;
void main() {
    v_uv = a_uv;
    v_color = a_color;
    gl_Position = vec4(a_position.x / u_size.x * 2.0 - 1.0, 1.0 - a_position.y / u_size.y * 2.0, 0.0, 1.0);
}
)glsl";

const char* const kQuadFragment = R"glsl(#version 330 core
in vec2 v_uv;
in vec4 v_color;
uniform sampler2D u_texture;
uniform int u_image;
out vec4 out_color;
void main() {
    vec4 texel = texture(u_texture, v_uv);
    if (u_image == 1) {
        out_color = texel;  // an image: already premultiplied
    } else {
        float alpha = texel.r * v_color.a;
        out_color = vec4(v_color.rgb * alpha, alpha);
    }
}
)glsl";

const char* const kFullscreenVertex = R"glsl(#version 330 core
void main() {
    vec2 corner = vec2(float((gl_VertexID << 1) & 2), float(gl_VertexID & 2));
    gl_Position = vec4(corner * 2.0 - 1.0, 0.0, 1.0);
}
)glsl";

const char* const kBlurFragment = R"glsl(#version 330 core
uniform sampler2D u_source;
uniform ivec2 u_direction;
out vec4 out_color;
void main() {
    ivec2 size = textureSize(u_source, 0);
    ivec2 here = ivec2(gl_FragCoord.xy);
    vec3 sum = vec3(0.0);
    for (int offset = -4; offset <= 4; ++offset) {
        float weight = float(5 - abs(offset));
        ivec2 at = clamp(here + u_direction * offset, ivec2(0), size - ivec2(1));
        sum += texelFetch(u_source, at, 0).rgb * weight;
    }
    out_color = vec4(sum / 25.0, 1.0);
}
)glsl";

const char* const kRetroFragment = R"glsl(#version 330 core
uniform sampler2D u_picture;
uniform sampler2D u_glow;
uniform vec3 u_outside;
uniform ivec2 u_shift;
uniform float u_strength;
uniform float u_calm;
uniform float u_flicker;
uniform float u_band_position;
out vec4 out_color;

const float kGlowGain = 0.6;
const float kVignetteStart = 0.55;
const float kBandHeightShare = 0.14;
const float kBandAlpha = 0.05;

void main() {
    ivec2 size = textureSize(u_picture, 0);
    ivec2 here = ivec2(gl_FragCoord.xy);
    int y_from_top = size.y - 1 - here.y;

    // The picture is shifted (wobble); what is uncovered shows the frame color.
    ivec2 source_from_top = ivec2(here.x - u_shift.x, y_from_top - u_shift.y);
    vec3 color = u_outside;
    if (source_from_top.x >= 0 && source_from_top.x < size.x && source_from_top.y >= 0 && source_from_top.y < size.y) {
        ivec2 source = ivec2(source_from_top.x, size.y - 1 - source_from_top.y);
        vec3 base = texelFetch(u_picture, source, 0).rgb;
        vec3 glow = texelFetch(u_glow, source, 0).rgb;
        color = vec3(1.0) - (vec3(1.0) - base) * (vec3(1.0) - kGlowGain * glow);  // screen blend
    }

    // Vignette and scanlines stay on the screen while the picture wobbles.
    vec2 half_size = vec2(size) * 0.5;
    vec2 delta = vec2(float(here.x) + 0.5, float(y_from_top) + 0.5) - half_size;
    float distance_from_middle = length(delta) / length(half_size);
    float ramp = clamp((distance_from_middle - kVignetteStart) / (1.0 - kVignetteStart), 0.0, 1.0);
    float vignette = ramp * min(1.0, mix(0.65, 0.4, u_calm) * u_strength);
    float scanline = (y_from_top % 3 == 1) ? min(1.0, mix(0.2, 0.14, u_calm) * u_strength) : 0.0;
    float darkness = 1.0 - (1.0 - vignette) * (1.0 - scanline);
    float keep = (1.0 - darkness) * (1.0 - u_flicker);

    // The rolling band of the old screens (not on the calm crt look).
    float band_height = float(size.y) * kBandHeightShare;
    float band_top = u_band_position * (float(size.y) + band_height) - band_height;
    float inside = (float(y_from_top) + 0.5 - band_top) / band_height;
    float white = 0.0;
    if (u_calm < 0.5 && inside >= 0.0 && inside <= 1.0) {
        white = kBandAlpha * (1.0 - abs(inside - 0.5) * 2.0);
    }
    out_color = vec4(min(color * keep + vec3(white), vec3(1.0)), 1.0);
}
)glsl";

const char* const kCrawlFragment = R"glsl(#version 330 core
uniform sampler2D u_layer;
uniform float u_depth;
uniform float u_far_share;
uniform float u_far_edge;
uniform float u_tilt;
uniform float u_fade_share;
out vec4 out_color;
void main() {
    ivec2 size = textureSize(u_layer, 0);
    float width = float(size.x);
    float height = float(size.y);
    float dest_y = height - gl_FragCoord.y;  // from the top, at the pixel center
    float depth = u_depth * u_tilt;
    float stretch = (1.0 - u_far_share) * (1.0 + depth);
    float s = 1.0 - dest_y / height;
    float divisor = stretch - s * depth;
    if (divisor <= 0.0) {
        discard;
    }
    float v = s / divisor;
    float w = 1.0 + depth * v;
    if (v < 0.0 || v > 1.0) {
        discard;
    }
    float center = width * 0.5;
    float layer_x = center + (gl_FragCoord.x - center) * w;
    if (layer_x < 0.0 || layer_x >= width) {
        discard;
    }
    float layer_y_from_top = height * (1.0 - v);
    float fade_end = u_far_edge + (height - u_far_edge) * u_fade_share;
    float opacity = fade_end > u_far_edge ? clamp((dest_y - u_far_edge) / (fade_end - u_far_edge), 0.0, 1.0) : 1.0;
    vec3 rgb = texture(u_layer, vec2(layer_x / width, 1.0 - layer_y_from_top / height)).rgb;
    out_color = vec4(rgb * opacity, opacity);
}
)glsl";

}  // namespace witty
