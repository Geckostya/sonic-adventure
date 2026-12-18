#include <kamui.h>
#include <ninja.h>
#include <sg_xpt.h>

/* the bits cleared for the surface's address, in 8-byte units: the 21-bit
 * address field, bits 0 to 20, and bits 21 and 22, the low end of the palette
 * bank field, which param doesn't hold where the mask clears them */
#define TEX_ADDRESS_BITS 0x007fffff

Uint32 ConvertUVnum(Uint32 size);

/* the TSP size code for a texture side of size pixels: log2(size) - 3, from 0
 * for 8 to 7 for 1024. any other size is returned unchanged */
Uint32 ConvertUVnum(Uint32 size)
{
    if (size == 8) {
        size = 0;
    } else if (size == 16) {
        size = 1;
    } else if (size == 32) {
        size = 2;
    } else if (size == 64) {
        size = 3;
    } else if (size == 128) {
        size = 4;
    } else if (size == 256) {
        size = 5;
    } else if (size == 512) {
        size = 6;
    } else if (size == 1024) {
        size = 7;
    }
    return size;
}

void njSetTextureParam(NJS_TEXMEMLIST *tex)
{
    NJS_TEXSURFACE *surface = &tex->texinfo.texsurface;
    Uint32 width;
    /* @hack redundant: register on param, which builds both words in R4 (OR
     * R0,R4 at 0x8c66aa4c for the first); without it, the second goes through
     * R5 and 32 of 67 words differ */
    register Uint32 param;
#ifdef SA_US
    Uint32 category;
    /* @hack register: without it, tex and surface trade R12 and R13
     * (0x8c64df66 in the US 1ST_READ.BIN) */
    register Sint32 palette;
#endif

    width = ConvertUVnum(surface->nWidth) << 3;
    /* @hack redundant: a second mask of bits already clear, the AND at
     * 0x8c66aa40, which keeps width in R14 across the call; without it, width
     * goes to the frame and 29 of 67 words differ */
    width = width & ~TSP_V_SIZE;
    param = width | ConvertUVnum(surface->nHeight);
    tex->tspparambuffer = param;
    param = (surface->fSurfaceFlags & KM_SURFACEFLAGS_MIPMAPED) << 31;
    param = (param & ~TEX_VQ) |
            ((surface->fSurfaceFlags & KM_SURFACEFLAGS_VQ) << 27);
    param = (param & ~TEX_FORMAT) | (surface->PixelFormat & TEX_FORMAT);
    param = (param & ~TEX_NOT_TWIDDLED) |
            ((~(surface->fSurfaceFlags & KM_SURFACEFLAGS_TWIDDLED) &
              KM_SURFACEFLAGS_TWIDDLED)
             << 24);
    param = (param & ~TEX_STRIDE) |
            ((surface->fSurfaceFlags & KM_SURFACEFLAGS_STRIDE) << 21);
    param = (param & ~TEX_ADDRESS_BITS) | ((Uint32)surface->pSurface >> 3);
#ifdef SA_US
    /* the US library gives a palettized texture its palette from the bank:
     * any of the 64 16-color palettes, or one of the 4 256-color ones */
    category = (tex->texinfo.texsurface.Type >> 16) & NJD_TEXFMT_TYPE_MASK;
    switch (category) {
    case KM_TEXTURE_PALETTIZE4:
    case KM_TEXTURE_PALETTIZE4_MM:
        palette = tex->bank & 0x3f;
        break;
    case KM_TEXTURE_PALETTIZE8:
    case KM_TEXTURE_PALETTIZE8_MM:
        palette = tex->bank & 0x30;
        break;
    default:
        goto store;
    }
    param = (param & ~TEX_PALETTE) | (palette << TEX_PALETTE_SHIFT);
store:
#endif
    tex->texparambuffer = param;
}
