#include <vdd/vdd.h>
#include <stdlib.h>
void VDD_DrawImage(VDD_Surface* target, VDD_Image* src, VDD_Rect* dest_rect) {
	if (!target || !src)
		return;

	VDD_PushOp(target,
			   &(VDD_Op){.endpoint = VDD_OP_DRAWIMAGE,
						 .arg = &(VDD_DrawImage_Args){.target = target,
														.src = src,
                                                        .dest_rect = *dest_rect}});
}

void* VDD_DupDrawImageArgs(void* in) {
	VDD_DrawImage_Args* heaparg = malloc(sizeof(VDD_DrawImage_Args));
    heaparg->src = VDD_DupImageObject(heaparg->src);
	*heaparg = *(VDD_DrawImage_Args*)in;
	return heaparg;
}
void VDD_FreeDrawImageArgs(void* in) {
	VDD_DrawImage_Args* arg = in;
    VDD_FreeImageObject(arg->src);
	free(in);
}

__attribute__((constructor)) void Register_VDD_DrawImage() {
	VDD_RegisterOP(&(VDD_Op_Entry){VDD_OP_DRAWIMAGE, VDD_DupDrawImageArgs,
								   VDD_FreeDrawImageArgs});
}