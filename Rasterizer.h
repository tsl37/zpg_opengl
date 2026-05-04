#pragma once

#include "glutils.h"
#include "Camera.h"
#include "Model.h"
#include <glm/gtx/euler_angles.hpp>
#include "Light.h"
#include "component.h"



class Rasterizer
{
private:
	int width;
	int height;
	int fovy;
	int shadow_height = 2048;
	int shadow_width = shadow_height;
	Light light;
	GLuint fbo_shadow_map_{ 0 }; // shadow mapping FBO
	GLuint tex_shadow_map_{ 0 }; // shadow map texture
	GLuint shadow_program_{ 0 }; // collection of shadow mapping shaders

	GLFWwindow* window;
	GLuint shader_program;
	Model model;

	component::Transform modelTransform;

public:
	Rasterizer(int width, int height, float fovy);

	int init();
	int init_shadow_map();
	int main_loop();
	int shadow_map_first_pass();
	int load_maps();

};

