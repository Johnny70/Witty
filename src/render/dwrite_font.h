// MODULE: render/dwrite_font
// RESPONSIBILITY: Choose the terminal font with DirectWrite and measure its cell size.
// DEPENDS ON: DirectWrite, render/hresult_check.h
// EXPOSES: DwriteFont
#pragma once

#include <dwrite.h>
#include <wrl/client.h>

#include <string>

namespace witty {

class DwriteFont {
public:
    // Throws std::runtime_error if
    // neither exists or DirectWrite fails.
    // `preferred_family` (may be empty) is tried first, then Cascadia Mono, then Consolas.
    DwriteFont(float font_size_pixels, const std::wstring& preferred_family);

    IDWriteTextFormat* regular() const;
    IDWriteTextFormat* bold() const;
    IDWriteTextFormat* italic() const;
    IDWriteTextFormat* bold_italic() const;
    // The format for a bold/italic combination.
    IDWriteTextFormat* format_for(bool is_bold, bool is_italic) const;
    // Builds a layout of `text` once, so a glyph drawn many times does not pay for text shaping each time.
    // The layout is as wide and high as the box given and does not wrap. Fails with the DirectWrite HRESULT.
    HRESULT create_layout(const std::wstring& text, bool is_bold, float width, float height,
                          Microsoft::WRL::ComPtr<IDWriteTextLayout>& layout) const;
    // Advance of one monospaced character and the line height, in pixels (fractional).
    float cell_width() const;
    float cell_height() const;

private:
    Microsoft::WRL::ComPtr<IDWriteTextFormat> create_format(DWRITE_FONT_WEIGHT weight,
                                                            DWRITE_FONT_STYLE style,
                                                            float size) const;

    Microsoft::WRL::ComPtr<IDWriteFactory> factory_;
    std::wstring family_;
    Microsoft::WRL::ComPtr<IDWriteTextFormat> regular_;
    Microsoft::WRL::ComPtr<IDWriteTextFormat> bold_;
    Microsoft::WRL::ComPtr<IDWriteTextFormat> italic_;
    Microsoft::WRL::ComPtr<IDWriteTextFormat> bold_italic_;
    float cell_width_ = 0.0f;
    float cell_height_ = 0.0f;
};

}  // namespace witty
