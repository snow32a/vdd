#pragma once
#include <vdd.h>
VDD_Font* VDD_LoadFontFromBytes(unsigned char* data, uint32_t size);
void VDD_SetFontSize_Px(VDD_Font* font, int px);
void VDD_SetFontSize_Pt(VDD_Font* font, float pt, int hdpi, int vdpi);