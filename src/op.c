#include <types.h>
#include <vdd.h>
#include <stdlib.h>
#include <string.h>

void VDD_DrawRect(VDD_Surface* surface, VDD_Rect* rect, VDD_Border* border,
				  VDD_Fill* fill) {
	if (!surface || !rect)
		return;

	VDD_Border* used_border =
		border ? border : &(VDD_Border){.style = VDD_BORDER_NONE};
	VDD_Fill* used_fill = fill ? fill : &(VDD_Fill){.type = VDD_FILL_NONE};
	VDD_PushOp(surface,
			   &(VDD_Op){.endpoint = VDD_OP_DRAWRECT,
						 .arg = &(VDD_DrawRect_Args){.rect = *rect,
													 .border = used_border,
													 .fill = used_fill}});
}
VDD_Border* VDD_DupBorderObject(VDD_Border* in){
    VDD_Border* heapborder = malloc(sizeof(VDD_Border));
    *heapborder=*in;
    return heapborder;
}
void VDD_FreeBorderObject(VDD_Border* in){
    free(in);
}
VDD_Fill* VDD_DupFillObject(VDD_Fill* in){
    VDD_Fill* heapfill = malloc(sizeof(VDD_Fill));
    *heapfill=*in;
    heapfill->colors = malloc(sizeof(VDD_Color)*heapfill->nColors);
    memcpy(heapfill->colors,in->colors,sizeof(VDD_Color)*heapfill->nColors);
    return heapfill;
}
void VDD_FreeFillObject(VDD_Fill* in){
    free(in->colors);
    free(in);
}
VDD_DrawRect_Args* VDD_DupDrawRectArgs(VDD_DrawRect_Args* in){
    VDD_DrawRect_Args* heaparg = malloc(sizeof(VDD_DrawRect_Args));
    *heaparg=*in;
    heaparg->border = VDD_DupBorderObject(in->border);
    heaparg->fill = VDD_DupFillObject(in->fill);
    return heaparg;
}
void VDD_FreeDrawRectArgs(VDD_DrawRect_Args* in){
    VDD_FreeBorderObject(in->border);
    VDD_FreeFillObject(in->fill);
    free(in);
}
VDD_Op* VDD_DupOp(VDD_Op* in){
    VDD_Op* heapop = malloc(sizeof(VDD_Op));
    *heapop=*in;
    switch (in->endpoint){
        case VDD_OP_DRAWRECT:{
            heapop->arg = VDD_DupDrawRectArgs(in->arg);
        }
    }
    return heapop;
}
void VDD_FreeOp(VDD_Op* in){
    switch (in->endpoint){
        case VDD_OP_DRAWRECT:{
            VDD_FreeDrawRectArgs(in->arg);
        }
    }
}