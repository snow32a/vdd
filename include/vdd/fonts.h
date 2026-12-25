#pragma once
#include <vdd/types.h>
VDD_Font* VDD_LoadFontFromBytes(unsigned char* data, uint32_t size);
void VDD_FreeFont(VDD_Font* in);
void VDD_SetFontSize_Px(VDD_Font* font, int px);
void VDD_SetFontSize_Pt(VDD_Font* font, float pt, int hdpi, int vdpi);


typedef struct {
    unsigned char* buffer;
    int w, h;
    int bitmap_left, bitmap_top;
    int32_t advance; // 26.6 fixed point (FT2 compatible)
} VDD_GlyphBitmap;
int VDD_RasterizeGlyph(VDD_Font* font, uint32_t codepoint, VDD_GlyphBitmap* out);