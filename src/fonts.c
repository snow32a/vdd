#include <vdd.h>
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
    FT_Set_Pixel_Sizes(ret->face,-1,12);
    return ret;
}

void VDD_SetFontSize_Px(VDD_Font* font, int px){
    FT_Set_Pixel_Sizes(font->face,-1,px);
}

void VDD_SetFontSize_Pt(VDD_Font* font, float pt, int hdpi, int vdpi){
    FT_Set_Char_Size(font->face,-1,pt*64,hdpi,vdpi);
}