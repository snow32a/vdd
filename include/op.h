#include <types.h>
// Any helpers of an OP gets put here
void VDD_DrawRect(VDD_Surface* surface, VDD_Rect* rect, VDD_Border* border,
				  VDD_Fill* fill);
void VDD_Clear(VDD_Surface* surface, VDD_Color* color);

VDD_Op* VDD_DupOp(VDD_Op* in);
void VDD_FreeOp(VDD_Op* in);

void VDD_RegisterOP(VDD_Op_Entry* op);