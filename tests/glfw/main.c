#include <glad/gl.h>
#include <GLFW/glfw3.h>
#include <vdd.h>
#include <stdio.h>
#include "fonts.h"

void framebuffer_size_callback(GLFWwindow* window, int width, int height);
void processInput(GLFWwindow* window);
GLFWwindow* window = NULL;
void OnSurfaceRefresh(VDD_Surface* surface, VDD_Rect* rect) {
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
	VDD_Clear(surface,&(VDD_Color){40,40,40,255});
	VDD_Font* font = VDD_LoadFontFromBytes(dejavu_sans_bold_ttf,dejavu_sans_bold_ttf_len);
	VDD_SetFontSize_Pt(font, 10,96,96);

	VDD_DrawRect(surface, &(VDD_Rect){60, 60, 120, 80},
				 &(VDD_Border){.style = VDD_BORDER_SOLID,.width = 1,.radius = {4,4,4,4},.color = (VDD_Color){20,20,20,255}},
				 &(VDD_Fill){.type = VDD_FILL_SOLID,
							 .angle = 90.0f,
							 .colors = (VDD_Color[]){40, 40, 40, 255,30,30,30,255},
							 .stops = (float[]){0.0f,1.0f},
							 .nColors = 2});
	VDD_DrawText(surface,"Test Button",font,&(VDD_Rect){60,60,120,80},&(VDD_TextStyle){.color={255,255,255,255},.align=VDD_VALIGN_CENTER|VDD_HALIGN_CENTER});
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