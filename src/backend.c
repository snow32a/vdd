#pragma once
#include <vdd/vdd.h>
#include <stdlib.h>
VDD_Backend* backends = NULL;
int nBackends = 0;
void VDD_RegisterBackend(VDD_Backend* backend){
    backends = realloc(backends,(nBackends+1)*sizeof(VDD_Backend));
    backends[nBackends]=*backend;
    nBackends++;
}