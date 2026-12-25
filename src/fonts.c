#include <vdd/vdd.h>
static FT_Library global_freetype = NULL;

VDD_Font* VDD_LoadFontFromBytes(unsigned char* data, uint32_t size){
    if(!global_freetype){
        FT_Init_FreeType(&global_freetype);
    }
    VDD_Font* ret = malloc(sizeof(*ret));
    int error = FT_New_Memory_Face(global_freetype, data, size, 0, &ret->face);
    if(error){
        free(ret);
        return NULL;
    }
    FT_Set_Pixel_Sizes(ret->face,0,12);
    return ret;
}

void VDD_FreeFont(VDD_Font* in) {
    FT_Done_Face(in->face);
    free(in);
}

void VDD_SetFontSize_Px(VDD_Font* font, int px){
    FT_Set_Pixel_Sizes(font->face,0,px);
}

void VDD_SetFontSize_Pt(VDD_Font* font, float pt, int hdpi, int vdpi){
    FT_Set_Char_Size(font->face,0,pt*64,hdpi,vdpi);
}

// By the way, you might be wondering why we don't have an Atlas helper too
// That's because stuff like OpenGL uses GPU buffers, wasting the CPU buffer overhead, so we make the backend do it however it wants to do it
int VDD_RasterizeGlyph(VDD_Font* font, uint32_t codepoint, VDD_GlyphBitmap* out){
    if(!font || !out)
        return 0;
 
    FT_UInt glyph_index = FT_Get_Char_Index(font->face, codepoint);
    if(!glyph_index)
        return 0; // no such codepoint in this face
 
    if(FT_Load_Glyph(font->face, glyph_index, FT_LOAD_RENDER))
        return 0;
 
    FT_GlyphSlot slot = font->face->glyph;
    FT_Bitmap* bmp = &slot->bitmap;
 
    out->w = bmp->width;
    out->h = bmp->rows;
    out->bitmap_left = slot->bitmap_left;
    out->bitmap_top = slot->bitmap_top;
    out->advance = slot->advance.x;
 
    if(bmp->width == 0 || bmp->rows == 0){
        out->buffer = NULL;
        return 1;
    }
 
    out->buffer = malloc((size_t)bmp->width * bmp->rows);
    if(!out->buffer)
        return 0;
 
    unsigned long stride = bmp->pitch;
    const unsigned char* src = bmp->buffer;
 
    for(unsigned int row = 0; row < bmp->rows; row++){
        memcpy(out->buffer + row * bmp->width,
               src + row * stride,
               bmp->width);
    }
 
    return 1;
}