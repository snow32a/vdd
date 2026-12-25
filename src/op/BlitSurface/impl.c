#include <vdd/vdd.h>
#include <stdlib.h>
void VDD_BlitSurface(VDD_Surface* target, VDD_Surface* src, VDD_Rect* src_rect, VDD_Rect* dest_rect) {
	if (!target || !src)
		return;

	VDD_PushOp(target,
			   &(VDD_Op){.endpoint = VDD_OP_DRAWSURFACE,
						 .arg = &(VDD_BlitSurface_Args){.target = target,
														.src = src,
														.src_rect = *src_rect,
                                                        .dest_rect = *dest_rect}});
}

void* VDD_DupBlitSurfaceArgs(void* in) {
	VDD_BlitSurface_Args* heaparg = malloc(sizeof(VDD_BlitSurface_Args));
	*heaparg = *(VDD_BlitSurface_Args*)in;
	return heaparg;
}
void VDD_FreeBlitSurfaceArgs(void* in) {
	free(in);
}

__attribute__((constructor)) void Register_VDD_BlitSurface() {
	VDD_RegisterOP(&(VDD_Op_Entry){VDD_OP_DRAWSURFACE, VDD_DupBlitSurfaceArgs,
								   VDD_FreeBlitSurfaceArgs});
}