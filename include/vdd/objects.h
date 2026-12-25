#pragma once
#include <vdd/vdd.h>
VDD_TextStyle* VDD_DupTextStyle(VDD_TextStyle* in);

VDD_Border* VDD_DupBorderObject(VDD_Border* in);
void VDD_FreeBorderObject(VDD_Border* in);
VDD_Fill* VDD_DupFillObject(VDD_Fill* in);
void VDD_FreeFillObject(VDD_Fill* in);