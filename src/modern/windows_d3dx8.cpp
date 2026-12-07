// Windows services for the shared D3DX8 replacement: images are decoded by the
// system Windows Imaging Component and surfaces are mapped through Direct3D 8.
#include "modern/d3dx8/d3dx8_platform.hpp"

#include <objbase.h>
#include <wincodec.h>

namespace
{
template <class T> void ReleaseObject(T *object)
{
    if (object != NULL) object->Release();
}

bool DecodeWithFactory(IWICImagingFactory *factory, LPCVOID data, UINT size, std::vector<BYTE> *rgba,
                       UINT *width, UINT *height)
{
    IWICStream *stream = NULL;
    IWICBitmapDecoder *decoder = NULL;
    IWICBitmapFrameDecode *frame = NULL;
    IWICFormatConverter *converter = NULL;
    bool decoded = false;
    // 32bppBGRA keeps straight alpha and is available on every WIC version.
    if (SUCCEEDED(factory->CreateStream(&stream)) &&
        SUCCEEDED(stream->InitializeFromMemory(static_cast<BYTE *>(const_cast<void *>(data)), size)) &&
        SUCCEEDED(factory->CreateDecoderFromStream(stream, NULL, WICDecodeMetadataCacheOnDemand, &decoder)) &&
        SUCCEEDED(decoder->GetFrame(0, &frame)) && SUCCEEDED(factory->CreateFormatConverter(&converter)) &&
        SUCCEEDED(converter->Initialize(frame, GUID_WICPixelFormat32bppBGRA, WICBitmapDitherTypeNone, NULL, 0.0,
                                        WICBitmapPaletteTypeCustom)) &&
        SUCCEEDED(converter->GetSize(width, height)) && *width > 0 && *height > 0)
    {
        rgba->resize(*width * *height * 4);
        decoded = SUCCEEDED(converter->CopyPixels(NULL, *width * 4, static_cast<UINT>(rgba->size()), &(*rgba)[0]));
        for (size_t index = 0; decoded && index < rgba->size(); index += 4)
        {
            BYTE blue = (*rgba)[index];
            (*rgba)[index] = (*rgba)[index + 2];
            (*rgba)[index + 2] = blue;
        }
    }
    ReleaseObject(converter);
    ReleaseObject(frame);
    ReleaseObject(decoder);
    ReleaseObject(stream);
    return decoded;
}
} // namespace

bool th08_d3dx_decode_image(LPCVOID data, UINT size, std::vector<BYTE> *rgba, UINT *width, UINT *height)
{
    if (data == NULL || size == 0) return false;
    HRESULT com = CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);
    IWICImagingFactory *factory = NULL;
    bool decoded = SUCCEEDED(CoCreateInstance(CLSID_WICImagingFactory, NULL, CLSCTX_INPROC_SERVER,
                                              IID_IWICImagingFactory, reinterpret_cast<void **>(&factory))) &&
                   DecodeWithFactory(factory, data, size, rgba, width, height);
    ReleaseObject(factory);
    if (SUCCEEDED(com)) CoUninitialize();
    return decoded;
}

bool th08_d3dx_begin_surface(IDirect3DSurface8 *surface, D3dxSurfaceAccess *access, bool source)
{
    D3DSURFACE_DESC description;
    D3DLOCKED_RECT locked;
    if (surface == NULL || FAILED(surface->GetDesc(&description)) ||
        FAILED(surface->LockRect(&locked, NULL, source ? D3DLOCK_READONLY : 0)))
        return false;
    access->pixels = static_cast<BYTE *>(locked.pBits);
    access->width = description.Width;
    access->height = description.Height;
    access->pitch = locked.Pitch;
    access->format = description.Format;
    return true;
}

void th08_d3dx_end_surface(IDirect3DSurface8 *surface, bool)
{
    surface->UnlockRect();
}
