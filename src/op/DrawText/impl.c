#include <vdd/vdd.h>
#include <stdlib.h>
void VDD_DrawText(VDD_Surface* surface, char* text, VDD_Font* font, VDD_Rect* rect, VDD_TextStyle* style) {
	if (!surface || !text || !font || !style)
		return;

	VDD_PushOp(surface,
			   &(VDD_Op){.endpoint = VDD_OP_DRAWTEXT,
						 .arg = &(VDD_DrawText_Args){text,font,*rect,style}});
}

void* VDD_DupDrawTextArgs(void* in){
    VDD_DrawText_Args* src = in;
    VDD_DrawText_Args* heaparg = malloc(sizeof *heaparg);
    *heaparg = *src;
    heaparg->str = strdup(src->str);
    heaparg->style = malloc(sizeof *heaparg->style);
    *heaparg->style = *src->style;
    return heaparg;
}

void VDD_FreeDrawTextArgs(void* in){
    VDD_DrawText_Args* a = in;
    free(a->str);
    free(a->style);
    free(a);
}

__attribute__((constructor)) void Register_VDD_VDD_DrawText(){
    VDD_RegisterOP(&(VDD_Op_Entry){VDD_OP_DRAWTEXT,VDD_DupDrawTextArgs,VDD_FreeDrawTextArgs});
}