#include <vdd/vdd.h>
#include <stdlib.h>

void VDD_Clear(VDD_Surface* surface, VDD_Color* color){
	if (!surface || !color)
		return;

	VDD_PushOp(surface,
			   &(VDD_Op){.endpoint = VDD_OP_CLEAR,
						 .arg = &(VDD_Clear_Args){.color = *color}});
}

void* VDD_DupClearArgs(void* in){
    VDD_Clear_Args* heaparg = malloc(sizeof(VDD_Clear_Args));
    *heaparg=*(VDD_Clear_Args*)in;
    return heaparg;
}
void VDD_FreeClearArgs(void* in){
    free(in);
}

__attribute__((constructor)) void Register_VDD_Clear(){
    VDD_RegisterOP(&(VDD_Op_Entry){VDD_OP_CLEAR,VDD_DupClearArgs,VDD_FreeClearArgs});
}