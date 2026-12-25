#pragma once
#include <stdint.h>
#include <ft2build.h>
#include FT_FREETYPE_H


typedef struct {
	unsigned char b;
	unsigned char g;
	unsigned char r;
	unsigned char a;
} VDD_Color;

typedef struct {
	int32_t x, y;
} VDD_Point;
typedef struct {
	int32_t x, y, w, h;
} VDD_Rect;

typedef enum {
	VDD_FILL_NONE,
	VDD_FILL_SOLID,
	VDD_FILL_LINEAR_GRADIENT,
	VDD_FILL_RADIAL_GRADIENT
} VDD_FillType;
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

typedef enum { VDD_BORDER_NONE, VDD_BORDER_SOLID } VDD_BorderStyle;
typedef struct {
	VDD_BorderStyle style;
	int width;
	int radius[4];
	VDD_Color color;
} VDD_Border;

typedef struct {
	VDD_Color* buffer;
	uint32_t width;
	uint32_t height;
} VDD_Image;

#define VDD_TEXT_DECOR_ITALIC 1
#define VDD_TEXT_DECOR_UNDERLINE (1 << 1)
#define VDD_TEXT_DECOR_OVERSTRIKE (1 << 2)

// left and top are 0 so if you pass 0 in a bitmask it'll default to them
// check the others instead
#define VDD_HALIGN_LEFT 0
#define VDD_HALIGN_CENTER 1
#define VDD_HALIGN_RIGHT 2
#define VDD_VALIGN_TOP 0
#define VDD_VALIGN_CENTER 4
#define VDD_VALIGN_BOTTOM 8

typedef int VDD_TextDecor;
typedef int VDD_Align;

typedef struct {
	VDD_Color color;
	float weight;
	VDD_TextDecor decorations;
	VDD_Align align;
	float LetterSpacing;
	int SizeOverride;
} VDD_TextStyle;

typedef struct {
	FT_Face face;
} VDD_Font;

#define VDD_OP_DRAWRECT 0
#define VDD_OP_DRAWLINE 1
#define VDD_OP_DRAWELLIPSE 2
#define VDD_OP_DRAWPOLYGON 3
#define VDD_OP_DRAWSPLINE 4
#define VDD_OP_CLEAR 5
#define VDD_OP_DRAWIMAGE 6
#define VDD_OP_DRAWTEXT 7
#define VDD_OP_DRAWSURFACE 8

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
	VDD_Color color;
} VDD_Clear_Args;
typedef struct {
	char* str;
	VDD_Font* font;
	VDD_Rect rect;
	VDD_TextStyle* style;
} VDD_DrawText_Args;

typedef struct {
	uint64_t endpoint;
	void* arg;
} VDD_Op;

typedef struct {
	uint64_t endpoint;
	void* (*DupArgs)(void* in);
	void (*FreeArgs)(void* in);
} VDD_Op_Entry;

typedef struct VDD_Surface VDD_Surface;

typedef struct {
	int score;

	int (*Init)(VDD_Surface* s);
	void (*Operation)(VDD_Surface* s, VDD_Op* op);
	void (*Resize)(VDD_Surface* s, uint32_t w, uint32_t h);
	void (*Destroy)(VDD_Surface* s);
} VDD_Backend;

// required for the fb0 logic in OpenGL
typedef enum { VDD_SURFACE_MAIN, VDD_SURFACE_OFFSCREEN } VDD_SurfaceType;

struct VDD_Surface {
	VDD_SurfaceType type;
	VDD_Backend* backend;
	VDD_Color* init_buffer;
	uint32_t w;
	uint32_t h;
	VDD_Op** PendingOPs;
	int nPendingOPs;
	void* data1;
	void* data2;
	void* data3;
	void* data4;
	void (*Update)(VDD_Surface* s, VDD_Rect* rect);
};
typedef struct {
	VDD_Surface* target;
	VDD_Surface* src;
	VDD_Rect src_rect;
	VDD_Rect dest_rect;
} VDD_BlitSurface_Args;
typedef struct {
	VDD_Surface* target;
	VDD_Image* src;
	VDD_Rect dest_rect;
} VDD_DrawImage_Args;