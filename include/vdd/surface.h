#pragma once
#include <vdd/types.h>
VDD_Surface* VDD_CreateSurface(VDD_SurfaceType type, int init_w, int init_h);
VDD_Surface* VDD_CreateSurfaceFromImage(VDD_SurfaceType type, VDD_Image* image);
void VDD_DestroySurface(VDD_Surface* surface);
void VDD_PushOp(VDD_Surface* surface, VDD_Op* op);
void VDD_DirectOp(VDD_Surface* surface, VDD_Op* op);
void VDD_CommitSurface(VDD_Surface* surface);