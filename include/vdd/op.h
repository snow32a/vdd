#pragma once
#include <vdd/types.h>
// Any helpers of an OP gets put here
void VDD_DrawRect(VDD_Surface* surface, VDD_Rect* rect, VDD_Border* border,
				  VDD_Fill* fill);
void VDD_Clear(VDD_Surface* surface, VDD_Color* color);
void VDD_DrawText(VDD_Surface* surface, char* text, VDD_Font* font, VDD_Rect* rect, VDD_TextStyle* style);
void VDD_BlitSurface(VDD_Surface* target, VDD_Surface* src, VDD_Rect* src_rect, VDD_Rect* dest_rect);
void VDD_DrawImage(VDD_Surface* target, VDD_Image* src, VDD_Rect* dest_rect);

VDD_Op* VDD_DupOp(VDD_Op* in);
void VDD_FreeOp(VDD_Op* in);

void VDD_RegisterOP(VDD_Op_Entry* op);