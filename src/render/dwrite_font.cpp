// MODULE: render/dwrite_font
// RESPONSIBILITY: Implementation of font selection and measuring.
// DEPENDS ON: render/dwrite_font.h
// EXPOSES: see dwrite_font.h
#include "render/dwrite_font.h"

#include <stdexcept>

#include "log/log.h"
#include "render/hresult_check.h"

namespace witty {

namespace {

const wchar_t* const kFallbackFamilies[] = {L"Cascadia Mono", L"Consolas"};

bool family_exists(IDWriteFontCollection* collection, const std::wstring& family) {
    UINT32 index = 0;
    BOOL exists = FALSE;
    throw_if_failed(collection->FindFamilyName(family.c_str(), &index, &exists), "FindFamilyName");
    return exists != FALSE;
}

std::wstring find_installed_family(IDWriteFactory* factory, const std::wstring& preferred) {
    Microsoft::WRL::ComPtr<IDWriteFontCollection> collection;
    throw_if_failed(factory->GetSystemFontCollection(&collection, FALSE),
                    "GetSystemFontCollection");
    if (!preferred.empty()) {
        if (family_exists(collection.Get(), preferred)) {
            return preferred;
        }
        log_error("font", "font_family from witty.conf is not installed, using fallback");
    }
    for (const wchar_t* family : kFallbackFamilies) {
        if (family_exists(collection.Get(), family)) {
            return family;
        }
    }
    throw std::runtime_error("no terminal font found (tried Cascadia Mono, Consolas)");
}

}  // namespace

Microsoft::WRL::ComPtr<IDWriteTextFormat> DwriteFont::create_format(DWRITE_FONT_WEIGHT weight,
                                                                    DWRITE_FONT_STYLE style,
                                                                    float size) const {
    Microsoft::WRL::ComPtr<IDWriteTextFormat> format;
    throw_if_failed(factory_->CreateTextFormat(family_.c_str(), nullptr, weight, style,
                                               DWRITE_FONT_STRETCH_NORMAL, size, L"en-us",
                                               &format),
                    "CreateTextFormat");
    throw_if_failed(format->SetWordWrapping(DWRITE_WORD_WRAPPING_NO_WRAP), "SetWordWrapping");
    return format;
}

DwriteFont::DwriteFont(float font_size_pixels, const std::wstring& preferred_family) {
    if (font_size_pixels <= 0.0f) {
        throw std::invalid_argument("font size must be positive");
    }
    throw_if_failed(DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED, __uuidof(IDWriteFactory),
                                        reinterpret_cast<IUnknown**>(factory_.GetAddressOf())),
                    "DWriteCreateFactory");
    family_ = find_installed_family(factory_.Get(), preferred_family);
    regular_ = create_format(DWRITE_FONT_WEIGHT_NORMAL, DWRITE_FONT_STYLE_NORMAL, font_size_pixels);
    bold_ = create_format(DWRITE_FONT_WEIGHT_BOLD, DWRITE_FONT_STYLE_NORMAL, font_size_pixels);
    italic_ = create_format(DWRITE_FONT_WEIGHT_NORMAL, DWRITE_FONT_STYLE_ITALIC, font_size_pixels);
    bold_italic_ = create_format(DWRITE_FONT_WEIGHT_BOLD, DWRITE_FONT_STYLE_ITALIC, font_size_pixels);

    Microsoft::WRL::ComPtr<IDWriteTextLayout> layout;
    throw_if_failed(factory_->CreateTextLayout(L"M", 1, regular_.Get(), 1000.0f, 1000.0f, &layout),
                    "CreateTextLayout");
    DWRITE_TEXT_METRICS metrics = {};
    throw_if_failed(layout->GetMetrics(&metrics), "GetMetrics");
    cell_width_ = metrics.widthIncludingTrailingWhitespace;
    cell_height_ = metrics.height;
    if (cell_width_ <= 0.0f || cell_height_ <= 0.0f) {
        throw std::runtime_error("font metrics are not positive");
    }
}

HRESULT DwriteFont::create_layout(const std::wstring& text, bool is_bold, float width, float height,
                                  Microsoft::WRL::ComPtr<IDWriteTextLayout>& layout) const {
    return factory_->CreateTextLayout(text.c_str(), static_cast<UINT32>(text.size()), format_for(is_bold, false), width,
                                      height, &layout);
}

IDWriteTextFormat* DwriteFont::regular() const { return regular_.Get(); }
IDWriteTextFormat* DwriteFont::bold() const { return bold_.Get(); }
IDWriteTextFormat* DwriteFont::italic() const { return italic_.Get(); }
IDWriteTextFormat* DwriteFont::bold_italic() const { return bold_italic_.Get(); }

IDWriteTextFormat* DwriteFont::format_for(bool is_bold, bool is_italic) const {
    if (is_bold) {
        return is_italic ? bold_italic() : bold();
    }
    return is_italic ? italic() : regular();
}

float DwriteFont::cell_width() const { return cell_width_; }
float DwriteFont::cell_height() const { return cell_height_; }

}  // namespace witty
