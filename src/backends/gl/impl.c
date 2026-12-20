#include <stdint.h>
#include <stdlib.h>
#include <gl_backend_types.h>
#include <glad/gl.h>
#include <vdd.h>
#include <stdio.h>
#include <math.h>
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

static GLuint CreateShaderProgram(void) {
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

int VDD_GL_Init(VDD_Surface* s) {
	VDD_GLData* gl = calloc(1, sizeof(*gl));
	if (!gl)
		return 0;

	glGenVertexArrays(1, &gl->vao);
	glGenBuffers(1, &gl->vbo);

	glBindVertexArray(gl->vao);
	glBindBuffer(GL_ARRAY_BUFFER, gl->vbo);

	glBufferData(GL_ARRAY_BUFFER, sizeof(float) * 12, NULL, GL_DYNAMIC_DRAW);

	glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float),
						  (void*)0);
	glEnableVertexAttribArray(0);

	gl->shader = CreateShaderProgram();

	if (!gl->shader) {
		glDeleteBuffers(1, &gl->vbo);
		glDeleteVertexArrays(1, &gl->vao);
		free(gl);
		return 0;
	}

	s->data1 = gl;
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

void VDD_GL_Operation(VDD_Surface* s, VDD_Op* op) {
	VDD_GLData* gl = s->data1;

	switch (op->endpoint) {
	case VDD_OP_DRAWRECT: {
		VDD_DrawRect_Args* args = op->arg;

		float x = args->rect.x;
		float y = args->rect.y;
		float w = args->rect.w;
		float h = args->rect.h;
		int n = args->fill->nColors;

		if (n < 1 || w <= 0 || h <= 0)
			break;

		float vertices[] = {x, y, x + w, y,		x + w, y + h,

							x, y, x + w, y + h, x,	   y + h};

		uint8_t colors[n][4];
		float offsets[n];
		for (int i = 0; i < n; i++) {
			colors[i][0] = args->fill->colors[i].r;
			colors[i][1] = args->fill->colors[i].g;
			colors[i][2] = args->fill->colors[i].b;
			colors[i][3] = args->fill->colors[i].a;
			offsets[i] = args->fill->stops[i];
		}

		glUseProgram(gl->shader);
		glBindVertexArray(gl->vao);
		glBindBuffer(GL_ARRAY_BUFFER, gl->vbo);
		glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(vertices), vertices);

		GLuint buf[2], tex[2];
		BindBufferTexture(0, GL_RGBA8, colors, sizeof(colors), &buf[0],
						  &tex[0]);
		BindBufferTexture(1, GL_R32F, offsets, sizeof(offsets), &buf[1],
						  &tex[1]);

		glUniform1i(glGetUniformLocation(gl->shader, "uColors"), 0);
		glUniform1i(glGetUniformLocation(gl->shader, "uOffsets"), 1);
		glUniform1i(glGetUniformLocation(gl->shader, "uNColors"), n);
		glUniform4f(glGetUniformLocation(gl->shader, "uRect"), x, y, w, h);
		glUniform2f(glGetUniformLocation(gl->shader, "uResolution"),
					(float)s->w, (float)s->h);

		float c = cosf(args->fill->angle * M_PI / 180);
		float sn = sinf(args->fill->angle * M_PI / 180);
		float len = fabsf(w * c) + fabsf(h * sn);
		glUniform2f(glGetUniformLocation(gl->shader, "uGrad"), c / len,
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

		glUniform4f(glGetUniformLocation(gl->shader, "uRadius"), radius[0],
					radius[1], radius[2], radius[3]);
		glUniform1f(glGetUniformLocation(gl->shader, "uBorderWidth"),
					borderWidth);
		glUniform4f(glGetUniformLocation(gl->shader, "uBorderColor"),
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
		glClearColor(RGB_TO_FLOAT(args->color.r),RGB_TO_FLOAT(args->color.g),RGB_TO_FLOAT(args->color.b),RGB_TO_FLOAT(args->color.a));
		glClear(GL_COLOR_BUFFER_BIT);
		break;
	}
	case VDD_OP_DRAWTEXT: {
		
	}
	}
}

const VDD_Backend GL_Backend = {
	.score = 5,
	.Init = VDD_GL_Init,
	.Destroy = NULL,
	.Resize = NULL,
	.Operation = VDD_GL_Operation,
};

__attribute__((constructor)) void Load_VDD_GL_Backend() {
	VDD_RegisterBackend(&GL_Backend);
}