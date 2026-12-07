#include "d3d8_internal.hpp"
#include "modern/d3dx8/d3dx8_platform.hpp"

#include <SDL.h>
#include <SDL_image.h>

#include <string.h>

bool th08_d3dx_decode_image(LPCVOID data, UINT size, std::vector<BYTE> *rgba, UINT *width, UINT *height)
{
    if (data == NULL || size == 0) return false;
    SDL_RWops *stream = SDL_RWFromConstMem(data, size);
    if (stream == NULL) return false;
    SDL_Surface *loaded = IMG_Load_RW(stream, 1);
    if (loaded == NULL) return false;
    SDL_Surface *image = SDL_ConvertSurfaceFormat(loaded, SDL_PIXELFORMAT_RGBA32, 0);
    SDL_FreeSurface(loaded);
    if (image == NULL) return false;
    bool decoded = image->w > 0 && image->h > 0;
    if (decoded)
    {
        *width = image->w; *height = image->h;
        rgba->resize(*width * *height * 4);
        for (UINT y = 0; y < *height; ++y)
            memcpy(&(*rgba)[y * *width * 4], static_cast<const BYTE *>(image->pixels) + y * image->pitch, *width * 4);
    }
    SDL_FreeSurface(image); return decoded;
}

bool th08_d3dx_begin_surface(IDirect3DSurface8 *surface, D3dxSurfaceAccess *access, bool source)
{
    LinuxSurfaceAccess linuxAccess;
    if (!th08_linux_surface_access(surface, &linuxAccess, source)) return false;
    access->pixels = linuxAccess.pixels; access->width = linuxAccess.width; access->height = linuxAccess.height;
    access->pitch = linuxAccess.pitch; access->format = linuxAccess.format; return true;
}

void th08_d3dx_end_surface(IDirect3DSurface8 *surface, bool changed)
{
    if (changed) th08_linux_surface_changed(surface);
}
