#include <stdint.h>
#include <stdlib.h>
#include <gl_backend_types.h>
#include <glad/gl.h>
#include <vdd/vdd.h>
#include <stdio.h>
#include <math.h>
static VDD_FontAtlas* FontAtlas = NULL;

static void FontAtlas_Grow(void) {
	int new_h = FontAtlas->height * 2;

	GLuint new_tex;
	glGenTextures(1, &new_tex);
	glBindTexture(GL_TEXTURE_2D, new_tex);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_R8, FontAtlas->width, new_h, 0, GL_RED,
				 GL_UNSIGNED_BYTE, NULL);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);

	GLuint fbo_src, fbo_dst;
	glGenFramebuffers(1, &fbo_src);
	glGenFramebuffers(1, &fbo_dst);

	glBindFramebuffer(GL_READ_FRAMEBUFFER, fbo_src);
	glFramebufferTexture2D(GL_READ_FRAMEBUFFER, GL_COLOR_ATTACHMENT0,
						   GL_TEXTURE_2D, FontAtlas->texture, 0);

	glBindFramebuffer(GL_DRAW_FRAMEBUFFER, fbo_dst);
	glFramebufferTexture2D(GL_DRAW_FRAMEBUFFER, GL_COLOR_ATTACHMENT0,
						   GL_TEXTURE_2D, new_tex, 0);

	glBlitFramebuffer(0, 0, FontAtlas->width, FontAtlas->height, 0, 0,
					  FontAtlas->width, FontAtlas->height, GL_COLOR_BUFFER_BIT,
					  GL_NEAREST);

	glBindFramebuffer(GL_FRAMEBUFFER, 0);
	glDeleteFramebuffers(1, &fbo_src);
	glDeleteFramebuffers(1, &fbo_dst);
	glDeleteTextures(1, &FontAtlas->texture);

	FontAtlas->texture = new_tex;
	FontAtlas->height = new_h;
}
static void FontAtlas_Store(VDD_GlyphBitmap* bitmap, VDD_GlyphEntry* entry) {
	if (FontAtlas->shelf_x + bitmap->w > FontAtlas->width) {
		FontAtlas->shelf_x = 0;
		FontAtlas->shelf_y += FontAtlas->shelf_h;
		FontAtlas->shelf_h = 0;
		if (FontAtlas->shelf_y > FontAtlas->height) {
			FontAtlas_Grow();
		}
	}
	if (FontAtlas->shelf_h < bitmap->h) {
		FontAtlas->shelf_h = bitmap->h;
	}
	VDD_GlyphEntry proper_entry = *entry; // proper fields
	proper_entry.atlas_x = FontAtlas->shelf_x;
	proper_entry.atlas_y = FontAtlas->shelf_y;
	proper_entry.w = bitmap->w;
	proper_entry.h = bitmap->h;

	FontAtlas->glyphs = realloc(
		FontAtlas->glyphs, sizeof(VDD_GlyphEntry) * (FontAtlas->nGlyphs + 1));
	FontAtlas->glyphs[FontAtlas->nGlyphs] = proper_entry;

	glTexSubImage2D(GL_TEXTURE_2D, 0, proper_entry.atlas_x,
					proper_entry.atlas_y, bitmap->w, bitmap->h, GL_RED,
					GL_UNSIGNED_BYTE, bitmap->buffer);
	FontAtlas->shelf_x += bitmap->w;
	FontAtlas->nGlyphs++;
}
VDD_GlyphEntry* FontAtlas_Get(uint32_t codepoint, VDD_Font* face, int size) {
	for (int i = 0; i < FontAtlas->nGlyphs; i++) {
		if (FontAtlas->glyphs[i].codepoint == codepoint &&
			FontAtlas->glyphs[i].face == face &&
			FontAtlas->glyphs[i].size == size) {
			return &FontAtlas->glyphs[i];
		}
	}
	return NULL;
}
#define RGB_TO_FLOAT(c) ((c) / 255.0f)

static GLuint CompileShader(GLenum type, const char* source) {
	GLuint shader = glCreateShader(type);
	glShaderSource(shader, 1, &source, NULL);
	glCompileShader(shader);

	GLint success;
	glGetShaderiv(shader, GL_COMPILE_STATUS, &success);

	if (!success) {
		char log[512];
		glGetShaderInfoLog(shader, sizeof(log), NULL, log);
		fprintf(stderr, "Shader compilation failed:\n%s\n", log);
		glDeleteShader(shader);
		return 0;
	}

	return shader;
}

static GLuint CreateRectShaderProgram(void) {
	const char* vs = "#version 330 core\n"
					 "layout(location = 0) in vec2 aPos;\n"
					 "uniform vec2 uResolution;\n"
					 "uniform vec4 uRect;\n"
					 "uniform vec2 uGrad;\n"
					 "out float vT;\n"
					 "out vec2 vFragPos;\n"
					 "void main() {\n"
					 "    vec2 pos = (aPos / uResolution) * 2.0 - 1.0;\n"
					 "    pos.y = -pos.y;\n"
					 "    gl_Position = vec4(pos, 0.0, 1.0);\n"
					 "    vec2 center = uRect.xy + uRect.zw * 0.5;\n"
					 "    vT = dot(aPos - center, uGrad) + 0.5;\n"
					 "    vFragPos = aPos;\n"
					 "}\n";

	const char* fs =
		"#version 330 core\n"
		"in float vT;\n"
		"in vec2 vFragPos;\n"
		"out vec4 FragColor;\n"
		"uniform samplerBuffer uColors;\n"
		"uniform samplerBuffer uOffsets;\n"
		"uniform int uNColors;\n"
		"uniform vec4 uRect;\n"
		"uniform vec4 uRadius;\n"
		"uniform float uBorderWidth;\n"
		"uniform vec4 uBorderColor;\n"
		"\n"
		"float sdRoundedBox(vec2 p, vec2 b, vec4 r) {\n"
		"    float rad;\n"
		"    if (p.x < 0.0) rad = (p.y < 0.0) ? r.x : r.z;\n"
		"    else           rad = (p.y < 0.0) ? r.y : r.w;\n"
		"    rad = min(rad, min(b.x, b.y));\n"
		"    vec2 q = abs(p) - b + rad;\n"
		"    return min(max(q.x, q.y), 0.0) + length(max(q, 0.0)) - rad;\n"
		"}\n"
		"\n"
		"void main() {\n"
		"    vec4 color = texelFetch(uColors, 0);\n"
		"    float prev = texelFetch(uOffsets, 0).r;\n"
		"    for (int i = 1; i < uNColors; i++) {\n"
		"        float next = texelFetch(uOffsets, i).r;\n"
		"        float f = clamp((vT - prev) / max(next - prev, "
		"1e-6), 0.0, 1.0);\n"
		"        color = mix(color, texelFetch(uColors, i), f);\n"
		"        prev = next;\n"
		"    }\n"
		"\n"
		"    vec2 center = uRect.xy + uRect.zw * 0.5;\n"
		"    vec2 halfSize = uRect.zw * 0.5;\n"
		"    vec2 p = vFragPos - center;\n"
		"\n"
		"    float dOuter = sdRoundedBox(p, halfSize, uRadius);\n"
		"    float aaO = fwidth(dOuter) * 0.5 + 1e-5;\n"
		"    float outerAlpha = 1.0 - smoothstep(-aaO, aaO, dOuter);\n"
		"\n"
		"    float fillCov = outerAlpha;\n"
		"    float borderCov = 0.0;\n"
		"    if (uBorderWidth > 0.0) {\n"
		"        vec4 rInner = max(uRadius - uBorderWidth, 0.0);\n"
		"        vec2 halfInner = max(halfSize - uBorderWidth, 0.0);\n"
		"        float dInner = sdRoundedBox(p, halfInner, rInner);\n"
		"        float aaI = fwidth(dInner) * 0.5 + 1e-5;\n"
		"        float innerAlpha = 1.0 - smoothstep(-aaI, aaI, dInner);\n"
		"        fillCov = innerAlpha;\n"
		"        borderCov = clamp(outerAlpha - innerAlpha, 0.0, 1.0);\n"
		"    }\n"
		"\n"
		"    float borderA = uBorderColor.a * borderCov;\n"
		"    float fillA = color.a * fillCov;\n"
		"    float outA = borderA + fillA * (1.0 - borderA);\n"
		"    vec3 outRGB = (uBorderColor.rgb * borderA + color.rgb * fillA * "
		"(1.0 - borderA)) / max(outA, 1e-5);\n"
		"    FragColor = vec4(outRGB, outA);\n"
		"}\n";

	GLuint vert = CompileShader(GL_VERTEX_SHADER, vs);
	GLuint frag = CompileShader(GL_FRAGMENT_SHADER, fs);

	if (!vert || !frag) {
		glDeleteShader(vert);
		glDeleteShader(frag);
		return 0;
	}

	GLuint program = glCreateProgram();
	glAttachShader(program, vert);
	glAttachShader(program, frag);
	glLinkProgram(program);

	GLint success;
	glGetProgramiv(program, GL_LINK_STATUS, &success);

	glDeleteShader(vert);
	glDeleteShader(frag);

	if (!success) {
		char log[512];
		glGetProgramInfoLog(program, sizeof(log), NULL, log);
		fprintf(stderr, "Program linking failed:\n%s\n", log);
		glDeleteProgram(program);
		return 0;
	}

	return program;
}
static GLuint CreateTextShaderProgram(void) {
	const char* vs = "#version 330 core\n"
					 "layout(location = 0) in vec2 aPos;\n"
					 "layout(location = 1) in vec2 aUV;\n"
					 "uniform vec2 uResolution;\n"
					 "out vec2 vUV;\n"
					 "void main() {\n"
					 "    vec2 pos = (aPos / uResolution) * 2.0 - 1.0;\n"
					 "    pos.y = -pos.y;\n"
					 "    gl_Position = vec4(pos, 0.0, 1.0);\n"
					 "    vUV = aUV;\n"
					 "}\n";

	const char* fs = "#version 330 core\n"
					 "in vec2 vUV;\n"
					 "out vec4 FragColor;\n"
					 "uniform sampler2D uAtlas;\n"
					 "uniform vec4 uColor;\n"
					 "void main() {\n"
					 "    float a = texture(uAtlas, vUV).r;\n"
					 "    FragColor = vec4(uColor.rgb, uColor.a * a);\n"
					 "}\n";

	GLuint vert = CompileShader(GL_VERTEX_SHADER, vs);
	GLuint frag = CompileShader(GL_FRAGMENT_SHADER, fs);
	if (!vert || !frag) {
		glDeleteShader(vert);
		glDeleteShader(frag);
		return 0;
	}

	GLuint program = glCreateProgram();
	glAttachShader(program, vert);
	glAttachShader(program, frag);
	glLinkProgram(program);

	GLint success;
	glGetProgramiv(program, GL_LINK_STATUS, &success);
	glDeleteShader(vert);
	glDeleteShader(frag);

	if (!success) {
		char log[512];
		glGetProgramInfoLog(program, sizeof(log), NULL, log);
		fprintf(stderr, "Text program linking failed:\n%s\n", log);
		glDeleteProgram(program);
		return 0;
	}
	return program;
}

static GLuint CreateImageShaderProgram(void) {
	const char* vs = "#version 330 core\n"
					 "layout(location = 0) in vec2 aPos;\n"
					 "layout(location = 1) in vec2 aUV;\n"
					 "uniform vec2 uResolution;\n"
					 "out vec2 vUV;\n"
					 "void main() {\n"
					 "    vec2 pos = (aPos / uResolution) * 2.0 - 1.0;\n"
					 "    pos.y = -pos.y;\n"
					 "    gl_Position = vec4(pos, 0.0, 1.0);\n"
					 "    vUV = aUV;\n"
					 "}\n";

	const char* fs = "#version 330 core\n"
					 "in vec2 vUV;\n"
					 "out vec4 FragColor;\n"
					 "uniform sampler2D src;\n"
					 "void main() {\n"
					 "    FragColor = texture(src, vUV);\n"
					 "}\n";

	GLuint vert = CompileShader(GL_VERTEX_SHADER, vs);
	GLuint frag = CompileShader(GL_FRAGMENT_SHADER, fs);
	if (!vert || !frag) {
		glDeleteShader(vert);
		glDeleteShader(frag);
		return 0;
	}

	GLuint program = glCreateProgram();
	glAttachShader(program, vert);
	glAttachShader(program, frag);
	glLinkProgram(program);

	GLint success;
	glGetProgramiv(program, GL_LINK_STATUS, &success);
	glDeleteShader(vert);
	glDeleteShader(frag);

	if (!success) {
		char log[512];
		glGetProgramInfoLog(program, sizeof(log), NULL, log);
		fprintf(stderr, "Text program linking failed:\n%s\n", log);
		glDeleteProgram(program);
		return 0;
	}
	return program;
}

int VDD_GL_Init(VDD_Surface* s) {
	VDD_GLData* gl = calloc(1, sizeof(*gl));
	if (!gl)
		return 0;

	if (s->type == VDD_SURFACE_OFFSCREEN) {
		glGenTextures(1, &gl->texture);
		glBindTexture(GL_TEXTURE_2D, gl->texture);

		glTexImage2D(
			GL_TEXTURE_2D, 0, GL_RGBA8, s->w, s->h, 0, GL_RGBA,
			GL_UNSIGNED_BYTE,
			s->init_buffer); // init_buffer can be NULL but glTexImage2D
							 // supports NULL here, so works as intended!

		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

		glGenFramebuffers(1, &gl->framebuffer);
		glBindFramebuffer(GL_FRAMEBUFFER, gl->framebuffer);

		glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0,
							   GL_TEXTURE_2D, gl->texture, 0);
	} else if (s->type == VDD_SURFACE_MAIN) {
		gl->framebuffer = 0;
	}

	glGenTextures(1, &gl->TempTexture);
	glBindTexture(GL_TEXTURE_2D, gl->TempTexture);

	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

	glGenVertexArrays(1, &gl->vao);
	glGenBuffers(1, &gl->vbo);

	glBindVertexArray(gl->vao);
	glBindBuffer(GL_ARRAY_BUFFER, gl->vbo);

	glBufferData(GL_ARRAY_BUFFER, sizeof(float) * 12, NULL, GL_DYNAMIC_DRAW);

	glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float),
						  (void*)0);
	glEnableVertexAttribArray(0);

	gl->shaders[0] = CreateRectShaderProgram();
	gl->shaders[1] = CreateTextShaderProgram();
	gl->shaders[2] = CreateImageShaderProgram();

	if (!gl->shaders[0] || !gl->shaders[1]) {
		glDeleteBuffers(1, &gl->vbo);
		glDeleteVertexArrays(1, &gl->vao);
		free(gl);
		return 0;
	}

	glGenVertexArrays(1, &gl->TextVAO);
	glGenBuffers(1, &gl->TextVBO);
	glBindVertexArray(gl->TextVAO);
	glBindBuffer(GL_ARRAY_BUFFER, gl->TextVBO);
	glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float),
						  (void*)0);
	glEnableVertexAttribArray(0);
	glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float),
						  (void*)(2 * sizeof(float)));
	glEnableVertexAttribArray(1);


	s->data1 = gl;
	glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
	return 1;
}

static void BindBufferTexture(int unit, GLenum format, const void* data,
							  GLsizeiptr size, GLuint* buf, GLuint* tex) {
	glGenBuffers(1, buf);
	glBindBuffer(GL_TEXTURE_BUFFER, *buf);
	glBufferData(GL_TEXTURE_BUFFER, size, data, GL_STREAM_DRAW);

	glGenTextures(1, tex);
	glActiveTexture(GL_TEXTURE0 + unit);
	glBindTexture(GL_TEXTURE_BUFFER, *tex);
	glTexBuffer(GL_TEXTURE_BUFFER, format, *buf);
}
uint32_t UTF8_Next(char** s) {
	const uint8_t* p = (const uint8_t*)*s;
	uint8_t b0 = p[0];

	if (b0 < 0x80) {
		*s += 1;
		return b0;
	}

	if ((b0 & 0xE0) == 0xC0) {
		if ((p[1] & 0xC0) != 0x80)
			goto invalid;
		uint32_t cp = ((b0 & 0x1F) << 6) | (p[1] & 0x3F);
		if (cp < 0x80)
			goto invalid;
		*s += 2;
		return cp;
	}

	if ((b0 & 0xF0) == 0xE0) {
		if ((p[1] & 0xC0) != 0x80 || (p[2] & 0xC0) != 0x80)
			goto invalid;
		uint32_t cp =
			((b0 & 0x0F) << 12) | ((p[1] & 0x3F) << 6) | (p[2] & 0x3F);
		if (cp < 0x800)
			goto invalid;
		if (cp >= 0xD800 && cp <= 0xDFFF)
			goto invalid;
		*s += 3;
		return cp;
	}

	if ((b0 & 0xF8) == 0xF0) {
		if ((p[1] & 0xC0) != 0x80 || (p[2] & 0xC0) != 0x80 ||
			(p[3] & 0xC0) != 0x80)
			goto invalid;
		uint32_t cp = ((b0 & 0x07) << 18) | ((p[1] & 0x3F) << 12) |
					  ((p[2] & 0x3F) << 6) | (p[3] & 0x3F);
		if (cp < 0x10000 || cp > 0x10FFFF)
			goto invalid;
		*s += 4;
		return cp;
	}

invalid:
	*s += 1;
	return 0xFFFD;
}

void VDD_GL_Destroy(VDD_Surface* s) {
	if (!s || !s->data1)
		return;

	VDD_GLData* gl = s->data1;

	glDeleteBuffers(1, &gl->vbo);
	glDeleteVertexArrays(1, &gl->vao);

	glDeleteBuffers(1, &gl->TextVBO);
	glDeleteVertexArrays(1, &gl->TextVAO);

	glDeleteProgram(gl->shaders[0]);
	glDeleteProgram(gl->shaders[1]);

	if (s->type == VDD_SURFACE_OFFSCREEN) {
		glDeleteFramebuffers(1, &gl->framebuffer);
		glDeleteTextures(1, &gl->texture);
	}

	free(gl);
	s->data1 = NULL;
}

void VDD_GL_Operation(VDD_Surface* s, VDD_Op* op) {
	VDD_GLData* gl = s->data1;

	glBindFramebuffer(GL_FRAMEBUFFER, gl->framebuffer);
	glViewport(0, 0, s->w, s->h);

	switch (op->endpoint) {
	case VDD_OP_DRAWRECT: {
		VDD_DrawRect_Args* args = op->arg;

		float x = args->rect.x;
		float y = args->rect.y;
		float w = args->rect.w;
		float h = args->rect.h;
		int n = args->fill->type == VDD_FILL_SOLID ? 1 : args->fill->nColors;
		if (n < 1 || w <= 0 || h <= 0)
			break;

		float vertices[] = {x, y, x + w, y,		x + w, y + h,

							x, y, x + w, y + h, x,	   y + h};

		unsigned char colors[n][4];
		float offsets[n];
		for (int i = 0; i < n; i++) {
			colors[i][0] = args->fill->colors[i].r;
			colors[i][1] = args->fill->colors[i].g;
			colors[i][2] = args->fill->colors[i].b;
			colors[i][3] = args->fill->colors[i].a;
			offsets[i] =
				(n > 1 && args->fill->stops) ? args->fill->stops[i] : 0.0f;
		}

		glUseProgram(gl->shaders[0]);
		glBindVertexArray(gl->vao);
		glBindBuffer(GL_ARRAY_BUFFER, gl->vbo);
		glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(vertices), vertices);

		GLuint buf[2], tex[2];
		BindBufferTexture(0, GL_RGBA8, colors, sizeof(colors), &buf[0],
						  &tex[0]);
		BindBufferTexture(1, GL_R32F, offsets, sizeof(offsets), &buf[1],
						  &tex[1]);

		glUniform1i(glGetUniformLocation(gl->shaders[0], "uColors"), 0);
		glUniform1i(glGetUniformLocation(gl->shaders[0], "uOffsets"), 1);
		glUniform1i(glGetUniformLocation(gl->shaders[0], "uNColors"), n);
		glUniform4f(glGetUniformLocation(gl->shaders[0], "uRect"), x, y, w, h);
		glUniform2f(glGetUniformLocation(gl->shaders[0], "uResolution"),
					(float)s->w, (float)s->h);

		float c = cosf(args->fill->angle * M_PI / 180);
		float sn = sinf(args->fill->angle * M_PI / 180);
		float len = fabsf(w * c) + fabsf(h * sn);
		glUniform2f(glGetUniformLocation(gl->shaders[0], "uGrad"), c / len,
					sn / len);


		VDD_Border* border = args->border;
		float radius[4] = {0, 0, 0, 0};
		float borderWidth = 0.0f;
		VDD_Color borderColor = {0};

		if (border) {
			radius[0] = (float)border->radius[0];
			radius[1] = (float)border->radius[1];
			radius[2] = (float)border->radius[2];
			radius[3] = (float)border->radius[3];

			if (border->style == VDD_BORDER_SOLID)
				borderWidth = (float)border->width;
			borderColor = border->color;
		}

		glUniform4f(glGetUniformLocation(gl->shaders[0], "uRadius"), radius[0],
					radius[1], radius[2], radius[3]);
		glUniform1f(glGetUniformLocation(gl->shaders[0], "uBorderWidth"),
					borderWidth);
		glUniform4f(glGetUniformLocation(gl->shaders[0], "uBorderColor"),
					borderColor.r / 255.0f, borderColor.g / 255.0f,
					borderColor.b / 255.0f, borderColor.a / 255.0f);
		glEnable(GL_BLEND);
		glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ONE,
							GL_ONE_MINUS_SRC_ALPHA);
		glDrawArrays(GL_TRIANGLES, 0, 6);

		glDeleteTextures(2, tex);
		glDeleteBuffers(2, buf);
		glActiveTexture(GL_TEXTURE0);
		break;
	}
	case VDD_OP_CLEAR: {
		VDD_Clear_Args* args = op->arg;
		glClearColor(RGB_TO_FLOAT(args->color.r), RGB_TO_FLOAT(args->color.g),
					 RGB_TO_FLOAT(args->color.b), RGB_TO_FLOAT(args->color.a));
		glClear(GL_COLOR_BUFFER_BIT);
		break;
	}
	case VDD_OP_DRAWTEXT: {
		VDD_DrawText_Args* args = op->arg;
		int ppem = args->font->face->size->metrics.y_ppem;
		float lineHeight = args->font->face->size->metrics.height / 64.0f;
		float ascender = args->font->face->size->metrics.ascender / 64.0f;
		float descender = args->font->face->size->metrics.descender / 64.0f;

		float inkHeight = ascender - descender;
		float halfLeading = (lineHeight - inkHeight) / 2.0f;

		if (!FontAtlas) {
			FontAtlas = malloc(sizeof(*FontAtlas));
			*FontAtlas = (VDD_FontAtlas){0};
			FontAtlas->width = 1024;
			FontAtlas->height = 1024;
			glGenTextures(1, &FontAtlas->texture);

			glBindTexture(GL_TEXTURE_2D, FontAtlas->texture);
			glTexImage2D(GL_TEXTURE_2D, 0, GL_R8, FontAtlas->width,
						 FontAtlas->height, 0, GL_RED, GL_UNSIGNED_BYTE, NULL);
			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
		}

		int nGlyphs = 0;
		char* c = args->str;
		while (*c) {
			if (*c == '\n') {
				c++;
				continue;
			}
			uint32_t cp = UTF8_Next(&c);
			if (!FontAtlas_Get(cp, args->font, ppem)) {
				VDD_GlyphBitmap bmp;
				if (VDD_RasterizeGlyph(args->font, cp, &bmp)) {
					VDD_GlyphEntry entry = {
						.advance = bmp.advance,
						.face = args->font,
						.offset_x = bmp.bitmap_left,
						.offset_y = bmp.bitmap_top,
						.codepoint = cp,
						.size = ppem,
					};
					FontAtlas_Store(&bmp, &entry);
					if (bmp.buffer)
						free(bmp.buffer);
				}
			}
			nGlyphs++;
		}

		if (nGlyphs == 0)
			break;

		// measure pass
		int nLines = 1;
		for (char* p = args->str; *p; p++)
			if (*p == '\n')
				nLines++;

		float* line_widths = calloc(nLines, sizeof(float));
		int li = 0;
		float curLineW = 0;
		c = args->str;
		while (*c) {
			if (*c == '\n') {
				line_widths[li++] = curLineW;
				curLineW = 0;
				c++;
			} else {
				uint32_t cp = UTF8_Next(&c);
				VDD_GlyphEntry* entry = FontAtlas_Get(cp, args->font, ppem);
				curLineW += entry->advance / 64.0f;
			}
		}
		line_widths[li] = curLineW;

		float* verts = malloc(sizeof(float) * 4 * 6 * nGlyphs);
		int vi = 0;
		int line = 0;

		float line_start_x;
		if (args->style->align & VDD_HALIGN_RIGHT)
			line_start_x = (args->rect.x + args->rect.w) - line_widths[0];
		else if (args->style->align & VDD_HALIGN_CENTER)
			line_start_x =
				(args->rect.x + args->rect.w / 2) - (line_widths[0] / 2);
		else
			line_start_x = args->rect.x;

		// made them ints to ensure they ALWAYS line up at pixels
		int pen_x = line_start_x;
		int pen_y = 0;

		if (args->style->align & VDD_VALIGN_BOTTOM)
			pen_y = (args->rect.y + args->rect.h) - lineHeight * nLines;
		else if (args->style->align & VDD_VALIGN_CENTER)
			pen_y =
				(args->rect.y + args->rect.h / 2) - ((lineHeight * nLines) / 2);
		else
			pen_y = args->rect.y;

		pen_y += ascender + halfLeading;

		c = args->str;
		while (*c) {
			if (*c == '\n') {
				c++;
				line++;

				pen_y += lineHeight;
				if (args->style->align & VDD_HALIGN_RIGHT)
					line_start_x =
						(args->rect.x + args->rect.w) - line_widths[line];
				else if (args->style->align & VDD_HALIGN_CENTER)
					line_start_x = (args->rect.x + args->rect.w / 2) -
								   (line_widths[line] / 2);
				else
					line_start_x = args->rect.x;

				pen_x = line_start_x;
				continue;
			}
			uint32_t cp = UTF8_Next(&c);
			VDD_GlyphEntry* g = FontAtlas_Get(cp, args->font, ppem);
			if (!g)
				continue;

			float gx = pen_x + g->offset_x;
			float gy = pen_y - g->offset_y;

			float gw = (float)g->w;
			float gh = (float)g->h;

			float u0 = (float)g->atlas_x / FontAtlas->width;
			float v0 = (float)g->atlas_y / FontAtlas->height;
			float u1 = (float)(g->atlas_x + g->w) / FontAtlas->width;
			float v1 = (float)(g->atlas_y + g->h) / FontAtlas->height;


			float quad[24] = {
				gx, gy, u0,		 v0,	  gx + gw, gy,
				u1, v0, gx + gw, gy + gh, u1,	   v1,

				gx, gy, u0,		 v0,	  gx + gw, gy + gh,
				u1, v1, gx,		 gy + gh, u0,	   v1,
			};
			memcpy(&verts[vi], quad, sizeof(quad));
			vi += 24;

			pen_x += g->advance / 64.0f;
		}
		free(line_widths);


		glUseProgram(gl->shaders[1]);
		glBindVertexArray(gl->TextVAO);
		glBindBuffer(GL_ARRAY_BUFFER, gl->TextVBO);
		glBufferData(GL_ARRAY_BUFFER, sizeof(float) * vi, verts,
					 GL_STREAM_DRAW);
		free(verts);

		glActiveTexture(GL_TEXTURE0);
		glBindTexture(GL_TEXTURE_2D, FontAtlas->texture);
		glUniform1i(glGetUniformLocation(gl->shaders[1], "uAtlas"), 0);
		glUniform2f(glGetUniformLocation(gl->shaders[1], "uResolution"),
					(float)s->w, (float)s->h);
		glUniform4f(glGetUniformLocation(gl->shaders[1], "uColor"),
					RGB_TO_FLOAT(args->style->color.r),
					RGB_TO_FLOAT(args->style->color.g),
					RGB_TO_FLOAT(args->style->color.b),
					RGB_TO_FLOAT(args->style->color.a));

		glEnable(GL_BLEND);
		glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ONE,
							GL_ONE_MINUS_SRC_ALPHA);
		glDrawArrays(GL_TRIANGLES, 0, vi / 4);

		break;
	}
	case VDD_OP_DRAWSURFACE: {
		VDD_BlitSurface_Args* args = op->arg;

		if (args->src->backend == args->target->backend) {
			VDD_GLData* src = args->src->data1;
			VDD_GLData* dst = args->target->data1;

			int src_y0 = args->src->h - args->src_rect.y - args->src_rect.h;
			int src_y1 = args->src->h - args->src_rect.y;

			int dst_y0 =
				args->target->h - args->dest_rect.y - args->dest_rect.h;
			int dst_y1 = args->target->h - args->dest_rect.y;

			glBindFramebuffer(GL_READ_FRAMEBUFFER, src->framebuffer);
			glBindFramebuffer(GL_DRAW_FRAMEBUFFER, dst->framebuffer);

			glBlitFramebuffer(args->src_rect.x, src_y0,
							  args->src_rect.x + args->src_rect.w, src_y1,

							  args->dest_rect.x, dst_y0,
							  args->dest_rect.x + args->dest_rect.w, dst_y1,

							  GL_COLOR_BUFFER_BIT, GL_LINEAR);
		} else {
			// TODO cross-backend CPU buffer transfer
		}
		break;
	}
	case VDD_OP_DRAWIMAGE: {
		VDD_DrawImage_Args* args = op->arg;

		if (!args->src || !args->src->buffer || !args->src->width ||
			!args->src->height || args->dest_rect.w <= 0 ||
			args->dest_rect.h <= 0)
			break;

		glActiveTexture(GL_TEXTURE0);
		glBindTexture(GL_TEXTURE_2D, gl->TempTexture);

		glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, args->src->width,
					 args->src->height, 0, GL_RGBA, GL_UNSIGNED_BYTE,
					 args->src->buffer);

		float x = args->dest_rect.x;
		float y = args->dest_rect.y;
		float w = args->dest_rect.w;
		float h = args->dest_rect.h;

		float quad[24] = {x,	y,	  0.0f,	 0.0f,	x + w, y,
						  1.0f, 0.0f, x + w, y + h, 1.0f,  1.0f,

						  x,	y,	  0.0f,	 0.0f,	x + w, y + h,
						  1.0f, 1.0f, x,	 y + h, 0.0f,  1.0f};

		glUseProgram(gl->shaders[2]);

		glBindVertexArray(gl->TextVAO);
		glBindBuffer(GL_ARRAY_BUFFER, gl->TextVBO);

		glBufferData(GL_ARRAY_BUFFER, sizeof(quad), quad, GL_STREAM_DRAW);

		glUniform1i(glGetUniformLocation(gl->shaders[2], "src"), 0);

		glUniform2f(glGetUniformLocation(gl->shaders[2], "uResolution"),
					(float)s->w, (float)s->h);

		glEnable(GL_BLEND);
		glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ONE,
							GL_ONE_MINUS_SRC_ALPHA);

		glDrawArrays(GL_TRIANGLES, 0, 6);

		break;
	}
	}
}

const VDD_Backend GL_Backend = {
	.score = 5,
	.Init = VDD_GL_Init,
	.Destroy = VDD_GL_Destroy,
	.Resize = NULL,
	.Operation = VDD_GL_Operation,
};

__attribute__((constructor)) void Load_VDD_GL_Backend() {
	VDD_RegisterBackend(&GL_Backend);
}