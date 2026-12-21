#include <vdd.h>
#include <stdlib.h>
void VDD_DrawText(VDD_Surface* surface, char* text, VDD_Font* font, VDD_Rect* rect, VDD_TextStyle* style) {
	if (!surface || !text || !font || !style)
		return;

	VDD_PushOp(surface,
			   &(VDD_Op){.endpoint = VDD_OP_DRAWTEXT,
						 .arg = &(VDD_DrawText_Args){text,font,*rect,style}});
}

void* VDD_DupDrawTextArgs(void* in){
    VDD_DrawText_Args* heaparg = malloc(sizeof(VDD_DrawText_Args));
    *heaparg=*(VDD_DrawText_Args*)in;
    heaparg->str = strdup(heaparg->str);
    return heaparg;
}
void VDD_FreeDrawTextArgs(void* in){
    free(((VDD_DrawText_Args*)in)->str);
    free(in);
}

__attribute__((constructor)) void Register_VDD_VDD_DrawText(){
    VDD_RegisterOP(&(VDD_Op_Entry){VDD_OP_DRAWTEXT,VDD_DupDrawTextArgs,VDD_FreeDrawTextArgs});
}