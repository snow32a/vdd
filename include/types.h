#pragma once
#include <stdint.h>
typedef struct {
    unsigned char b;
    unsigned char g;
    unsigned char r;
    unsigned char a;
} VDD_Color;

typedef struct { int32_t x, y; } VDD_Point;
typedef struct { int32_t x, y, w, h; } VDD_Rect;

typedef enum {VDD_FILL_NONE, VDD_FILL_SOLID, VDD_FILL_LINEAR_GRADIENT, VDD_FILL_RADIAL_GRADIENT} VDD_FillType;
typedef struct {
    VDD_Color color;
    float stop;
} VDD_GradientStop;
typedef struct {
    VDD_FillType type;
    float angle;
    VDD_Color* colors;
    float* stops;
    int nColors;
} VDD_Fill;

typedef enum {VDD_BORDER_NONE, VDD_BORDER_SOLID} VDD_BorderStyle;
typedef struct {
    VDD_BorderStyle style;
    int width;
    int radius[4];
    VDD_Color color;
} VDD_Border;

#define VDD_OP_DRAWRECT 0
#define VDD_OP_DRAWLINE 1
typedef struct {
    VDD_Rect rect;
    VDD_Border* border;
    VDD_Fill* fill;
} VDD_DrawRect_Args;
typedef struct {
    VDD_Point points[2];
    VDD_Border* border;
} VDD_DrawLine_Args;

typedef struct {
    uint64_t endpoint;
    void* arg;
} VDD_Op;

typedef struct VDD_Surface VDD_Surface;

typedef struct {
    int score;

    int (*Init)(VDD_Surface *s);
    void (*Operation)(VDD_Surface *s, VDD_Op* op);
    void (*Resize)(VDD_Surface *s, uint32_t w, uint32_t h);
    void (*Destroy)(VDD_Surface *s);
} VDD_Backend;

struct VDD_Surface{
    VDD_Backend* backend;
    uint32_t w;
    uint32_t h;
    VDD_Op** PendingOPs;
    int nPendingOPs;
    void* data1;
    void* data2;
    void* data3;
    void* data4;
    void (*Update)(VDD_Surface *s, VDD_Rect* rect);
};