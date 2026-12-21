#include <types.h>
#include <vdd.h>
#include <stdlib.h>
#include <string.h>

// OP Entry registry (allows for a constructor-based more organized management
// of the OPs) the OP's register constructors immediately loads it prior to
// main()
VDD_Op_Entry* RegisteredOPs = NULL;
int nRegisteredOPs = 0;
void VDD_RegisterOP(VDD_Op_Entry* op) {
	RegisteredOPs =
		realloc(RegisteredOPs, (nRegisteredOPs + 1) * sizeof(VDD_Op_Entry));
	RegisteredOPs[nRegisteredOPs] = *op;
	nRegisteredOPs++;
}

// Object memory management
VDD_Border* VDD_DupBorderObject(VDD_Border* in) {
	VDD_Border* heapborder = malloc(sizeof(VDD_Border));
	*heapborder = *in;
	return heapborder;
}
void VDD_FreeBorderObject(VDD_Border* in) { free(in); }
VDD_Fill* VDD_DupFillObject(VDD_Fill* in) {
	VDD_Fill* heapfill = malloc(sizeof(VDD_Fill));
	*heapfill = *in;
	heapfill->colors = malloc(sizeof(VDD_Color) * heapfill->nColors);
	memcpy(heapfill->colors, in->colors, sizeof(VDD_Color) * heapfill->nColors);
	if (in->stops && ((heapfill->type != VDD_FILL_LINEAR_GRADIENT) || (heapfill->type != VDD_FILL_RADIAL_GRADIENT))) {
		heapfill->stops = malloc(sizeof *in->stops * in->nColors);
		memcpy(heapfill->stops, in->stops, sizeof *in->stops * in->nColors);
	}
	return heapfill;
}
void VDD_FreeFillObject(VDD_Fill* in) {
	free(in->colors);
    free(in->stops);
	free(in);
}

VDD_Op* VDD_DupOp(VDD_Op* in) {
	VDD_Op* heapop = malloc(sizeof(VDD_Op));
	*heapop = *in;
	void* arg = heapop->arg;
	for (int i = 0; i < nRegisteredOPs; i++) {
		if (RegisteredOPs[i].endpoint == in->endpoint) {
			arg = RegisteredOPs[i].DupArgs(in->arg);
		}
	}
	heapop->arg = arg;
	return heapop;
}
void VDD_FreeOp(VDD_Op* in) {
	for (int i = 0; i < nRegisteredOPs; i++) {
		if (RegisteredOPs[i].endpoint == in->endpoint) {
			RegisteredOPs[i].FreeArgs(in->arg);
			break;
		}
	}
}