#include <vdd/vdd.h>
#include <stdlib.h>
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

void* VDD_DupDrawRectArgs(void* in){
    VDD_DrawRect_Args* heaparg = malloc(sizeof(VDD_DrawRect_Args));
    *heaparg=*(VDD_DrawRect_Args*)in;
    heaparg->border = VDD_DupBorderObject(heaparg->border);
    heaparg->fill = VDD_DupFillObject(heaparg->fill);
    return heaparg;
}
void VDD_FreeDrawRectArgs(void* in){
    VDD_FreeBorderObject(((VDD_DrawRect_Args*)in)->border);
    VDD_FreeFillObject(((VDD_DrawRect_Args*)in)->fill);
    free(in);
}

__attribute__((constructor)) void Register_VDD_DrawRect(){
    VDD_RegisterOP(&(VDD_Op_Entry){VDD_OP_DRAWRECT,VDD_DupDrawRectArgs,VDD_FreeDrawRectArgs});
}