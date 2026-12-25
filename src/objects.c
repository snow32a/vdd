#include <vdd/vdd.h>

VDD_TextStyle* VDD_DupTextStyle(VDD_TextStyle* in){
    VDD_TextStyle* heapstyle = malloc(sizeof(*heapstyle));
    *heapstyle=*in;
    return heapstyle;
}