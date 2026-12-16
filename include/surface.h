#pragma once
#include <types.h>
VDD_Surface* VDD_CreateSurface(int init_w, int init_h);
void VDD_PushOp(VDD_Surface* surface, VDD_Op* op);
void VDD_DirectOp(VDD_Surface* surface, VDD_Op* op);
void VDD_CommitSurface(VDD_Surface* surface);