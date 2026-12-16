#pragma once

#include <glad/gl.h>

typedef struct {
    GLuint vao;
    GLuint vbo;
    GLuint shader;

    GLint projectionLoc;
    GLint colorLoc;
} VDD_GLData;