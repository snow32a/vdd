#include <stdlib.h>
#include <gl_backend_types.h>
#include <glad/gl.h>
#include <vdd.h>
#include <stdio.h>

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
					 "void main() {\n"
					 "    vec2 pos = (aPos / uResolution) * 2.0 - 1.0;\n"
					 "    pos.y = -pos.y;\n"
					 "    gl_Position = vec4(pos, 0.0, 1.0);\n"
					 "}\n";

	const char* fs = "#version 330 core\n"
					 "out vec4 FragColor;\n"
					 "uniform vec4 uColor;\n"
					 "void main() {\n"
					 "    FragColor = uColor;\n"
					 "}\n";

	GLuint vert = CompileShader(GL_VERTEX_SHADER, vs);
	GLuint frag = CompileShader(GL_FRAGMENT_SHADER, fs);

	if (!vert || !frag)
		return 0;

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
		free(gl);
		return 0;
	}

	s->data1 = gl;
	return 1;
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

		float vertices[] = {x, y, x + w, y,		x + w, y + h,

							x, y, x + w, y + h, x,	   y + h};

		glUseProgram(gl->shader);
		glBindVertexArray(gl->vao);
		glBindBuffer(GL_ARRAY_BUFFER, gl->vbo);

		glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(vertices), vertices);

		glUniform4f(glGetUniformLocation(gl->shader, "uColor"), 1.0f, 1.0f,
					1.0f, 1.0f);
		glUniform2f(glGetUniformLocation(gl->shader, "uResolution"),
					(float)s->w, (float)s->h);
		glDrawArrays(GL_TRIANGLES, 0, 6);
		break;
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