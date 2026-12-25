#include <vdd/vdd.h>
#include <stdlib.h>
VDD_Surface* VDD_CreateSurface(VDD_SurfaceType type, int init_w, int init_h) {
	if (!nBackends) {
		return NULL;
	}
	VDD_Backend* best_candidate = &backends[0];
	for (int i = 0; i < nBackends; i++) {
		if (backends[i].score > best_candidate->score) {
			best_candidate = &backends[i];
		}
	}
	VDD_Surface* surface = malloc(sizeof(VDD_Surface));
	*surface = (VDD_Surface){0};
	surface->backend = best_candidate;
	surface->type = type;
	surface->w = init_w;
	surface->h = init_h;
	best_candidate->Init(surface);
	return surface;
}
VDD_Surface* VDD_CreateSurfaceFromImage(VDD_SurfaceType type, VDD_Image* image) {
	if (!nBackends) {
		return NULL;
	}
	VDD_Backend* best_candidate = &backends[0];
	for (int i = 0; i < nBackends; i++) {
		if (backends[i].score > best_candidate->score) {
			best_candidate = &backends[i];
		}
	}
	VDD_Surface* surface = malloc(sizeof(VDD_Surface));
	*surface = (VDD_Surface){0};
	surface->backend = best_candidate;
	surface->type = type;
	surface->w = image->width;
	surface->h = image->height;
    surface->init_buffer = image->buffer;
	best_candidate->Init(surface);
	return surface;
}
void VDD_DestroySurface(VDD_Surface* surface){
    surface->backend->Destroy(surface);
    free(surface);
}
void VDD_PushOp(VDD_Surface* surface, VDD_Op* op) {
	if (!surface || !op)
		return;
	surface->PendingOPs = realloc(surface->PendingOPs,
								  sizeof(VDD_Op*) * (surface->nPendingOPs + 1));
	surface->PendingOPs[surface->nPendingOPs] = VDD_DupOp(op);
	surface->nPendingOPs++;
}
void VDD_DirectOp(VDD_Surface* surface, VDD_Op* op) {
	if (!surface || !op)
		return;
	surface->backend->Operation(surface, op);
}
void VDD_CommitSurface(VDD_Surface* surface) {
	if (!surface)
		return;
	if (!surface->nPendingOPs)
		return;
	for (int i = 0; i < surface->nPendingOPs; i++) {
		surface->backend->Operation(surface, surface->PendingOPs[i]);
		VDD_FreeOp(surface->PendingOPs[i]);
	}
	// TODO implement proper dirty rects
	VDD_Rect rect = {0, 0, surface->w, surface->h};
	if (surface->Update)
		surface->Update(surface, &rect);
	free(surface->PendingOPs);
	surface->PendingOPs = NULL;
	surface->nPendingOPs = 0;
}