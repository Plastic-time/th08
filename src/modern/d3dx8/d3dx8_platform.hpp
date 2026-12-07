#pragma once

#include <d3d8.h>

#include <vector>

// Platform services used by the shared D3DX8 replacement. Each modern backend
// supplies image decoding and CPU access to its surfaces.
struct D3dxSurfaceAccess
{
    BYTE *pixels;
    UINT width;
    UINT height;
    UINT pitch;
    D3DFORMAT format;
};

// Decodes a complete image file to tightly packed 8-bit R, G, B, A bytes.
bool th08_d3dx_decode_image(LPCVOID data, UINT size, std::vector<BYTE> *rgba, UINT *width, UINT *height);

// Maps a whole surface for reading (source) or writing. Every successful
// begin call is paired with an end call; changed commits written pixels.
bool th08_d3dx_begin_surface(IDirect3DSurface8 *surface, D3dxSurfaceAccess *access, bool source);
void th08_d3dx_end_surface(IDirect3DSurface8 *surface, bool changed);
