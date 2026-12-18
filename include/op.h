#include <types.h>
void VDD_DrawRect(VDD_Surface* surface, VDD_Rect* rect, VDD_Border* border,
				  VDD_Fill* fill);
VDD_Op* VDD_DupOp(VDD_Op* in);
void VDD_FreeOp(VDD_Op* in);