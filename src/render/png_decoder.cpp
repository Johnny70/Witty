// MODULE: render/png_decoder
// RESPONSIBILITY: Implementation of decode_png_to_bgra.
// DEPENDS ON: render/png_decoder.h
// EXPOSES: see png_decoder.h
#include "render/png_decoder.h"

#include <windows.h>
#include <wincodec.h>
#include <wrl/client.h>

namespace witty {

namespace {

using Microsoft::WRL::ComPtr;

// COM stays initialised for the life of the process; a thread that already chose another
// apartment model is fine too.
bool ensure_com() {
    HRESULT result = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    return SUCCEEDED(result) || result == RPC_E_CHANGED_MODE;
}

std::string hresult_text(const char* step, HRESULT result) {
    return std::string(step) + " failed (hresult " + std::to_string(static_cast<long>(result)) + ")";
}

}  // namespace

bool decode_png_to_bgra(const std::string& png, int width, int height,
                        std::vector<std::uint8_t>& pixels, std::string& error) {
    pixels.clear();
    if (!ensure_com()) {
        error = "COM could not be initialised";
        return false;
    }
    ComPtr<IWICImagingFactory> factory;
    HRESULT result = CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER,
                                      IID_PPV_ARGS(&factory));
    if (FAILED(result)) {
        error = hresult_text("creating the imaging factory", result);
        return false;
    }
    ComPtr<IWICStream> stream;
    result = factory->CreateStream(&stream);
    if (SUCCEEDED(result)) {
        result = stream->InitializeFromMemory(
            reinterpret_cast<BYTE*>(const_cast<char*>(png.data())), static_cast<DWORD>(png.size()));
    }
    ComPtr<IWICBitmapDecoder> decoder;
    if (SUCCEEDED(result)) {
        result = factory->CreateDecoderFromStream(stream.Get(), nullptr,
                                                  WICDecodeMetadataCacheOnDemand, &decoder);
    }
    ComPtr<IWICBitmapFrameDecode> frame;
    if (SUCCEEDED(result)) {
        result = decoder->GetFrame(0, &frame);
    }
    ComPtr<IWICFormatConverter> converter;
    if (SUCCEEDED(result)) {
        result = factory->CreateFormatConverter(&converter);
    }
    if (SUCCEEDED(result)) {
        result = converter->Initialize(frame.Get(), GUID_WICPixelFormat32bppPBGRA,
                                       WICBitmapDitherTypeNone, nullptr, 0.0,
                                       WICBitmapPaletteTypeCustom);
    }
    UINT decoded_width = 0;
    UINT decoded_height = 0;
    if (SUCCEEDED(result)) {
        result = converter->GetSize(&decoded_width, &decoded_height);
    }
    if (FAILED(result)) {
        error = hresult_text("decoding the PNG", result);
        return false;
    }
    if (decoded_width != static_cast<UINT>(width) || decoded_height != static_cast<UINT>(height)) {
        error = "decoded PNG size differs from its header";
        return false;
    }
    pixels.resize(static_cast<size_t>(width) * static_cast<size_t>(height) * 4);
    result = converter->CopyPixels(nullptr, static_cast<UINT>(width) * 4,
                                   static_cast<UINT>(pixels.size()), pixels.data());
    if (FAILED(result)) {
        pixels.clear();
        error = hresult_text("copying PNG pixels", result);
        return false;
    }
    return true;
}

}  // namespace witty
