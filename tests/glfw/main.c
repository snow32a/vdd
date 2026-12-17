#include <glad/gl.h>
#include <GLFW/glfw3.h>
#include <vdd.h>
#include <stdio.h>

void framebuffer_size_callback(GLFWwindow* window, int width, int height);
void processInput(GLFWwindow* window);
GLFWwindow* window = NULL;
void OnSurfaceRefresh(VDD_Surface* surface, VDD_Rect* rect){
	glfwSwapBuffers(window);
}
int main(void) {
	glfwInit();
	glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
	glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
	glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

	window = glfwCreateWindow(800, 600, "VDD", NULL, NULL);
	glfwMakeContextCurrent(window);

	gladLoadGL((GLADloadfunc)glfwGetProcAddress);

	VDD_Surface* surface = VDD_CreateSurface(800, 600);
	surface->Update = OnSurfaceRefresh;

	if (surface) {
		printf("Creating the surface, successful!\n");
	} else {
		printf("Failure creating the surface!\n");
	}


	glViewport(0, 0, 800, 600);
	glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
	glClear(GL_COLOR_BUFFER_BIT);

	VDD_PushOp(surface,
			   &(VDD_Op){.endpoint = VDD_OP_DRAWRECT,
						 .arg = &(VDD_DrawRect_Args){
							 .rect = {20, 60, 75, 25},
							 .border = &(VDD_Border){.style = VDD_BORDER_NONE},
							 .fill = &(VDD_Fill){
								 .type = VDD_FILL_SOLID,
								 .colors = (VDD_Color[]){255, 255, 0, 255},
								 .stops = (float[]){0.0f},
								 .nColors = 1}}});

	VDD_PushOp(surface,
			   &(VDD_Op){.endpoint = VDD_OP_DRAWRECT,
						 .arg = &(VDD_DrawRect_Args){
							 .rect = {20, 140, 75, 25},
							 .border = &(VDD_Border){.style = VDD_BORDER_NONE},
							 .fill = &(VDD_Fill){
								 .type = VDD_FILL_LINEAR_GRADIENT,
								 .angle = 45.0f,
								 .colors = (VDD_Color[]){{40, 40, 40, 255},
														 {20, 20, 20, 255}},
								 .stops = (float[]){0.0f, 1.0f},
								 .nColors = 2}}});

	VDD_CommitSurface(surface);
	while (!glfwWindowShouldClose(window)) {
		processInput(window);
   		glfwWaitEvents();
	}
	glfwTerminate();
	return 0;
}

void processInput(GLFWwindow* window) {
	if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
		glfwSetWindowShouldClose(window, 1);
}

void framebuffer_size_callback(GLFWwindow* window, int width, int height) {
	glViewport(0, 0, width, height);
}