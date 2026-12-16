#pragma once
#include <types.h>
void VDD_RegisterBackend(VDD_Backend* backend);
extern VDD_Backend* backends;
extern int nBackends;