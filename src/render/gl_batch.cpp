// MODULE: render/gl_batch
// RESPONSIBILITY: Implementation of GlBatch.
// DEPENDS ON: render/gl_batch.h
// EXPOSES: see gl_batch.h
#include "render/gl_batch.h"

#include <algorithm>
#include <cmath>
#include <cstddef>

namespace witty {

namespace {

std::uint8_t to_byte(float channel) {
    return static_cast<std::uint8_t>(std::lround(std::clamp(channel, 0.0f, 1.0f) * 255.0f));
}

}  // namespace

GlBatch::~GlBatch() {
    if (vertex_buffer_ != 0) {
        gl_.glDeleteBuffers(1, &vertex_buffer_);
    }
    if (index_buffer_ != 0) {
        gl_.glDeleteBuffers(1, &index_buffer_);
    }
    if (vertex_array_ != 0) {
        gl_.glDeleteVertexArrays(1, &vertex_array_);
    }
}

bool GlBatch::create(GLuint program) {
    program_ = program;
    size_location_ = gl_.glGetUniformLocation(program, "u_size");
    texture_location_ = gl_.glGetUniformLocation(program, "u_texture");
    image_location_ = gl_.glGetUniformLocation(program, "u_image");
    gl_.glGenVertexArrays(1, &vertex_array_);
    gl_.glGenBuffers(1, &vertex_buffer_);
    gl_.glGenBuffers(1, &index_buffer_);
    gl_.glBindVertexArray(vertex_array_);
    gl_.glBindBuffer(GL_ARRAY_BUFFER, vertex_buffer_);
    gl_.glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, index_buffer_);
    gl_.glEnableVertexAttribArray(0);
    gl_.glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), reinterpret_cast<const void*>(offsetof(Vertex, x)));
    gl_.glEnableVertexAttribArray(1);
    gl_.glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), reinterpret_cast<const void*>(offsetof(Vertex, u)));
    gl_.glEnableVertexAttribArray(2);
    gl_.glVertexAttribPointer(2, 4, GL_UNSIGNED_BYTE, GL_TRUE, sizeof(Vertex), reinterpret_cast<const void*>(offsetof(Vertex, rgba)));
    gl_.glBindVertexArray(0);
    return gl_.glGetError() == GL_NO_ERROR;
}

void GlBatch::clear() {
    vertices_.clear();
    commands_.clear();
    clip_on_ = false;
}

void GlBatch::set_clip(int left, int top, int right, int bottom) {
    clip_on_ = true;
    clip_[0] = left;
    clip_[1] = top;
    clip_[2] = right;
    clip_[3] = bottom;
}

void GlBatch::clear_clip() { clip_on_ = false; }

void GlBatch::add_quad(GLuint texture, float left, float top, float right, float bottom, float u0, float v0, float u1,
                       float v1, const ColorF& color) {
    bool same_clip = !commands_.empty() && commands_.back().clipped == clip_on_ &&
                     (!clip_on_ || std::equal(clip_, clip_ + 4, commands_.back().clip));
    if (commands_.empty() || commands_.back().texture != texture || !same_clip) {
        Command command = {};
        command.texture = texture;
        command.clipped = clip_on_;
        std::copy(clip_, clip_ + 4, command.clip);
        command.first_quad = vertices_.size() / 4;
        command.quad_count = 0;
        commands_.push_back(command);
    }
    ++commands_.back().quad_count;
    std::uint8_t r = to_byte(color.r);
    std::uint8_t g = to_byte(color.g);
    std::uint8_t b = to_byte(color.b);
    std::uint8_t a = to_byte(color.a);
    vertices_.push_back({left, top, u0, v0, {r, g, b, a}});
    vertices_.push_back({right, top, u1, v0, {r, g, b, a}});
    vertices_.push_back({right, bottom, u1, v1, {r, g, b, a}});
    vertices_.push_back({left, bottom, u0, v1, {r, g, b, a}});
}

void GlBatch::fill_rect(float left, float top, float right, float bottom, const ColorF& color) {
    float l = std::round(left);
    float t = std::round(top);
    float r = std::round(right);
    float b = std::round(bottom);
    if (r <= l || b <= t) {
        return;
    }
    add_quad(0, l, t, r, b, atlas_.white_u(), atlas_.white_v(), atlas_.white_u(), atlas_.white_v(), color);
}

void GlBatch::glyph(float origin_x, float origin_y, const AtlasGlyph& glyph, const ColorF& color) {
    if (glyph.empty) {
        return;
    }
    float left = origin_x + static_cast<float>(glyph.left);
    float top = origin_y - static_cast<float>(glyph.top);
    add_quad(0, left, top, left + static_cast<float>(glyph.width), top + static_cast<float>(glyph.height), glyph.u0,
             glyph.v0, glyph.u1, glyph.v1, color);
}

void GlBatch::image(GLuint texture, float left, float top, float right, float bottom, float u0, float v0, float u1,
                    float v1) {
    add_quad(texture, left, top, right, bottom, u0, v0, u1, v1, make_color_f(1.0f, 1.0f, 1.0f, 1.0f));
}

void GlBatch::ensure_indices(std::size_t quads) {
    if (quads <= index_capacity_quads_) {
        return;
    }
    std::size_t capacity = std::max<std::size_t>(quads, std::max<std::size_t>(index_capacity_quads_ * 2, 4096));
    std::vector<std::uint32_t> indices;
    indices.reserve(capacity * 6);
    for (std::size_t quad = 0; quad < capacity; ++quad) {
        std::uint32_t base = static_cast<std::uint32_t>(quad * 4);
        indices.insert(indices.end(), {base, base + 1, base + 2, base, base + 2, base + 3});
    }
    gl_.glBindVertexArray(vertex_array_);
    gl_.glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, index_buffer_);
    gl_.glBufferData(GL_ELEMENT_ARRAY_BUFFER, static_cast<GLsizeiptr>(indices.size() * sizeof(std::uint32_t)), indices.data(),
                     GL_STATIC_DRAW);
    index_capacity_quads_ = capacity;
}

void GlBatch::draw(int width, int height) {
    if (commands_.empty()) {
        return;
    }
    ensure_indices(vertices_.size() / 4);
    gl_.glUseProgram(program_);
    gl_.glUniform2f(size_location_, static_cast<float>(width), static_cast<float>(height));
    gl_.glUniform1i(texture_location_, 0);
    gl_.glActiveTexture(GL_TEXTURE0);
    gl_.glBindVertexArray(vertex_array_);
    gl_.glBindBuffer(GL_ARRAY_BUFFER, vertex_buffer_);
    gl_.glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(vertices_.size() * sizeof(Vertex)), vertices_.data(), GL_STREAM_DRAW);
    gl_.glEnable(GL_BLEND);
    gl_.glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);  // every shader output is premultiplied
    bool scissor_on = false;
    for (const Command& command : commands_) {
        if (command.clipped) {
            int left = std::clamp(command.clip[0], 0, width);
            int right = std::clamp(command.clip[2], left, width);
            int top = std::clamp(command.clip[1], 0, height);
            int bottom = std::clamp(command.clip[3], top, height);
            gl_.glEnable(GL_SCISSOR_TEST);
            gl_.glScissor(left, height - bottom, right - left, bottom - top);
            scissor_on = true;
        } else if (scissor_on) {
            gl_.glDisable(GL_SCISSOR_TEST);
            scissor_on = false;
        }
        gl_.glBindTexture(GL_TEXTURE_2D, command.texture == 0 ? atlas_.texture() : command.texture);
        gl_.glUniform1i(image_location_, command.texture == 0 ? 0 : 1);
        gl_.glDrawElements(GL_TRIANGLES, static_cast<GLsizei>(command.quad_count * 6), GL_UNSIGNED_INT,
                           reinterpret_cast<const void*>(command.first_quad * 6 * sizeof(std::uint32_t)));
    }
    if (scissor_on) {
        gl_.glDisable(GL_SCISSOR_TEST);
    }
    gl_.glBindVertexArray(0);
}

}  // namespace witty
