#include <glad/gl.h>
#include <GLFW/glfw3.h>
#include <vdd/vdd.h>
#include <stdio.h>
#include <stdbool.h>
#include "fonts.h"
#include <math.h>

void framebuffer_size_callback(GLFWwindow* window, int width, int height);
void cursor_pos_callback(GLFWwindow* window, double xpos, double ypos);
void mouse_button_callback(GLFWwindow* window, int button, int action,
						   int mods);
void scroll_callback(GLFWwindow* window, double xoffset, double yoffset);
void processInput(GLFWwindow* window);

GLFWwindow* window = NULL;
VDD_Surface* surface = NULL;
VDD_Font* font = NULL;

static const VDD_Rect button_rect = {60, 60, 120, 80};
static int button_hovered = 0;
static int button_pressed = 0;

void OnSurfaceRefresh(VDD_Surface* surface, VDD_Rect* rect) {
	glfwSwapBuffers(window);
}

static bool point_in_rect(double x, double y, const VDD_Rect* r) {
	return x >= r->x && x < r->x + r->w && y >= r->y && y < r->y + r->h;
}


#define MAX_TRANSITIONS 4

typedef struct {
	VDD_Color* target;
	VDD_Color from;
	VDD_Color to;
	double start_time;
	double duration;
	bool active;
} ColorTransition;

static ColorTransition transitions[MAX_TRANSITIONS];

static VDD_Color lerp_color(VDD_Color a, VDD_Color b, float t) {
	return (VDD_Color){
		.r = (uint8_t)(a.r + (b.r - a.r) * t),
		.g = (uint8_t)(a.g + (b.g - a.g) * t),
		.b = (uint8_t)(a.b + (b.b - a.b) * t),
		.a = (uint8_t)(a.a + (b.a - a.a) * t),
	};
}

static void StartTransitions(VDD_Color* target, VDD_Color to, double duration) {
	ColorTransition* slot = NULL;
	for (int i = 0; i < MAX_TRANSITIONS; i++) {
		if (transitions[i].active && transitions[i].target == target) {
			slot = &transitions[i];
			break;
		}
	}
	if (!slot) {
		for (int i = 0; i < MAX_TRANSITIONS; i++) {
			if (!transitions[i].active) {
				slot = &transitions[i];
				break;
			}
		}
	}
	if (!slot)
		return;

	slot->target = target;
	slot->from = *target;
	slot->to = to;
	slot->start_time = glfwGetTime();
	slot->duration = duration;
	slot->active = true;
}

static int TickTransitions(void) {
	int any_active = 0;
	for (int i = 0; i < MAX_TRANSITIONS; i++) {
		ColorTransition* tr = &transitions[i];
		if (!tr->active)
			continue;

		double elapsed = glfwGetTime() - tr->start_time;
		float t = (float)(elapsed / tr->duration);
		if (t >= 1.0f) {
			t = 1.0f;
			tr->active = 0;
		} else {
			any_active = 1;
		}
		*tr->target = lerp_color(tr->from, tr->to, t);
	}
	return any_active;
}

static VDD_Color current_top = {40, 40, 40, 255};
static VDD_Color current_bottom = {30, 30, 30, 255};

static void target_colors_for_state(VDD_Color* top, VDD_Color* bottom) {
	if (button_pressed) {
		*top = (VDD_Color){20, 20, 20, 255};
		*bottom = (VDD_Color){10, 10, 10, 255};
	} else if (button_hovered) {
		*top = (VDD_Color){55, 55, 55, 255};
		*bottom = (VDD_Color){45, 45, 45, 255};
	} else {
		*top = (VDD_Color){40, 40, 40, 255};
		*bottom = (VDD_Color){30, 30, 30, 255};
	}
}

static void update_button_transition(void) {
	VDD_Color target_top, target_bottom;
	target_colors_for_state(&target_top, &target_bottom);
	StartTransitions(&current_top, target_top, 0.1);
	StartTransitions(&current_bottom, target_bottom, 0.1);
}

void RedrawBtn(void) {
	VDD_DrawRect(
		surface, (VDD_Rect*)&button_rect,
		&(VDD_Border){.style = VDD_BORDER_SOLID,
					  .width = 1,
					  .radius = {4, 4, 4, 4},
					  .color = (VDD_Color){20, 20, 20, 255}},
		&(VDD_Fill){.type = VDD_FILL_LINEAR_GRADIENT,
					.angle = 90.0f,
					.colors = (VDD_Color[]){current_top, current_bottom},
					.stops = (float[]){0.0f, 1.0f},
					.nColors = 2});

	VDD_DrawText(
		surface, "Test Button", font, (VDD_Rect*)&button_rect,
		&(VDD_TextStyle){.color = {255, 255, 255, 255},
						 .align = VDD_VALIGN_CENTER | VDD_HALIGN_CENTER});
}
void cursor_pos_callback(GLFWwindow* window, double xpos, double ypos) {

	bool was_hovered = button_hovered;
	button_hovered = point_in_rect(xpos, ypos, &button_rect);
	if (button_hovered != was_hovered) {
		update_button_transition();
	}
}

void mouse_button_callback(GLFWwindow* window, int button, int action,
						   int mods) {
	if (button != GLFW_MOUSE_BUTTON_LEFT)
		return;

	if (action == GLFW_PRESS && button_hovered) {
		button_pressed = true;
		update_button_transition();
	} else if (action == GLFW_RELEASE) {
		bool was_pressed = button_pressed;
		button_pressed = false;
		if (was_pressed && button_hovered) {
			printf("Button clicked!\n");
		}
		update_button_transition();
	}
}

void scroll_callback(GLFWwindow* window, double xoffset, double yoffset) {
	printf("Scroll %i, %i\n", (int)xoffset, (int)yoffset);
}

int main(void) {
	glfwInit();
	glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
	glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
	glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

	window = glfwCreateWindow(800, 600, "VDD", NULL, NULL);
	if (!window) {
		fprintf(stderr, "Failed to create GLFW window\n");
		glfwTerminate();
		return -1;
	}
	glfwMakeContextCurrent(window);

	if (!gladLoadGL((GLADloadfunc)glfwGetProcAddress)) {
		fprintf(stderr, "Failed to initialize GLAD\n");
		return -1;
	}

	glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
	glfwSetCursorPosCallback(window, cursor_pos_callback);
	glfwSetMouseButtonCallback(window, mouse_button_callback);
	glfwSetScrollCallback(window, scroll_callback);

	surface = VDD_CreateSurface(VDD_SURFACE_MAIN, 800, 600);

	if (surface) {
		printf("Creating the surface, successful!\n");
	} else {
		printf("Failure creating the surface!\n");
		return -1;
	}
	surface->Update = OnSurfaceRefresh;

	glViewport(0, 0, 800, 600);
	VDD_Clear(surface, &(VDD_Color){40, 40, 40, 255});
	font = VDD_LoadFontFromBytes(dejavusans, dejavusans_len);
	VDD_SetFontSize_Px(font, 12);


	RedrawBtn();


	VDD_Surface* offscreen_surface =
		VDD_CreateSurface(VDD_SURFACE_OFFSCREEN, 320, 240);

	int blit_h_timer = 0;
	while (!glfwWindowShouldClose(window)) {
		glfwPollEvents();
		processInput(window);

		TickTransitions();

		VDD_Clear(surface, &(VDD_Color){40, 40, 40, 255});

		RedrawBtn();

		blit_h_timer++;

		VDD_Clear(offscreen_surface, &(VDD_Color){0, 0, 0, 255});

		VDD_DrawRect(
			offscreen_surface,
			&(VDD_Rect){20 + sin((float)blit_h_timer / 8) * 20,
						20 + sin((float)blit_h_timer / 8) * 20, 100, 80},
			NULL,
			&(VDD_Fill){
				.type = VDD_FILL_SOLID,
				.colors =
					(VDD_Color[]){
						{0, 0, ((sin((float)blit_h_timer / 50) + 1) / 2) * 255,
						 255}},
				.nColors = 1});
		VDD_DrawRect(
			offscreen_surface,
			&(VDD_Rect){40 + cos((float)blit_h_timer / 8) * 20,
						40 - cos((float)blit_h_timer / 8) * 20, 100, 80},
			NULL,
			&(VDD_Fill){
				.type = VDD_FILL_SOLID,
				.colors =
					(VDD_Color[]){
						{0, ((cos((float)blit_h_timer / 50) + 1) / 2) * 255, 0,
						 255}},
				.nColors = 1});

		VDD_DrawRect(
			offscreen_surface,
			&(VDD_Rect){60 + sin((float)blit_h_timer / 8) * 20,
						60 + sin((float)blit_h_timer / 8) * 20, 100, 80},
			NULL,
			&(VDD_Fill){.type = VDD_FILL_SOLID,
						.colors = (VDD_Color[]){{blit_h_timer, 0, 0, 255}},
						.nColors = 1});
		VDD_CommitSurface(offscreen_surface);



		// these blits also test what the backend does upon out-of-bounds blits, these go out of bounds
		VDD_BlitSurface(surface, offscreen_surface,
						&(VDD_Rect){0 + cos((float)blit_h_timer / 20) * 20,
									0 + sin((float)blit_h_timer / 20) * 20, 320,
									240},
						&(VDD_Rect){20, 160,
									260 + cos((float)blit_h_timer / 20) * 20 -
										cos((float)blit_h_timer / 20) * 20,
									120 + sin((float)blit_h_timer / 20) * 20});
		VDD_BlitSurface(
			surface, offscreen_surface,
			&(VDD_Rect){0 + sin((float)blit_h_timer / 20) * 20,
						0 + cos((float)blit_h_timer / 20) * 20, 320, 240},
			&(VDD_Rect){20, 160 + 240, 260 + sin((float)blit_h_timer / 20) * 20,
						120 + cos((float)blit_h_timer / 20) * 20});

		VDD_CommitSurface(surface);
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