#pragma once

#include <glad/gl.h>
#include <vdd/vdd.h>

typedef struct {
    GLuint vao;
    GLuint vbo;

    GLuint TextVAO;
    GLuint TextVBO;

    GLuint framebuffer;
    GLuint texture;

    GLuint shaders[20];

    GLint projectionLoc;
    GLint colorLoc;


	GLuint TempTexture;
	unsigned int TempWidth;
	unsigned int TempHeight;
} VDD_GLData;

typedef struct {
    VDD_Font* face;
    int size;
    uint32_t codepoint;
    int16_t atlas_x, atlas_y, w, h;
    int16_t offset_x, offset_y;
    int32_t advance;
} VDD_GlyphEntry;

typedef struct {
    GLuint texture;
    int width, height;
    int shelf_x, shelf_y, shelf_h;
    VDD_GlyphEntry* glyphs;
    int nGlyphs;
} VDD_FontAtlas;