#include <vdd/vdd.h>
#include <stdlib.h>
#include <string.h>
VDD_Image* VDD_DupImageObject(VDD_Image* image){
    if(!image){
        return NULL;
    }
    VDD_Image* img = malloc(sizeof(VDD_Image));
    *img = *image;
    img->buffer = malloc(sizeof(VDD_Color)*image->width*image->height);
    memcpy(img->buffer,image->buffer,img->width*img->height*sizeof(VDD_Image));
    return img;
}
void VDD_FreeImageObject(VDD_Image* img){
    free(img->buffer);
    free(img);
}