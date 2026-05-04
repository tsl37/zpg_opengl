#include "Rasterizer.h"

Camera camera;


void key_callback(GLFWwindow* window, int key, int scancode, int action, int mods)
{
	if (key == GLFW_KEY_W)
		camera.Move({ 0,0,1 });
	if (key == GLFW_KEY_S)
		camera.Move({ 0,0,-1 });
	if (key == GLFW_KEY_A)
		camera.Move({ -1,0,0 });
	if (key == GLFW_KEY_D)
		camera.Move({ 1,0,0 });
}

static void cursor_position_callback(GLFWwindow* window, double xpos, double ypos)
{
	static glm::vec2 prev_pos = { 0,0 };
	static float sensitivity = 0.1;
	glm::vec2 pos = { xpos,ypos };
	auto change = (pos - prev_pos) * sensitivity;
	camera.Rotate({ change.x,change.y,0 });
	prev_pos = pos;

}

GLuint load_shader_program(const std::string& vertex_path, const std::string& fragment_path)
{
	auto compile_shader = [](GLenum type, const std::string& path) -> GLuint {
		GLuint shader = glCreateShader(type);
		std::vector<char> source;

		// Assuming LoadShader and CheckShader are defined globally/in your header
		if (LoadShader(path.c_str(), source) != S_OK) {
			fprintf(stderr, "Failed to load shader file: %s\n", path.c_str());
			return 0;
		}

		const char* src_ptr = source.data();
		GLint length = static_cast<GLint>(source.size());
		glShaderSource(shader, 1, &src_ptr, &length);
		glCompileShader(shader);

		// Check for compilation errors
		CheckShader(shader);
		return shader;
		};

	GLuint vertex_shader = compile_shader(GL_VERTEX_SHADER, vertex_path);
	GLuint fragment_shader = compile_shader(GL_FRAGMENT_SHADER, fragment_path);

	GLuint program = glCreateProgram();
	glAttachShader(program, vertex_shader);
	glAttachShader(program, fragment_shader);
	glLinkProgram(program);

	// Check linking status
	GLint link_status;
	glGetProgramiv(program, GL_LINK_STATUS, &link_status);
	if (link_status == GL_FALSE) {
		GLint log_length;
		glGetProgramiv(program, GL_INFO_LOG_LENGTH, &log_length);
		std::vector<char> log(log_length);
		glGetProgramInfoLog(program, log_length, nullptr, log.data());
		fprintf(stderr, "Shader program linking failed (%s, %s): %s\n",
			vertex_path.c_str(), fragment_path.c_str(), log.data());

		glDeleteProgram(program);
		program = 0;
	}

	// Shaders are linked into the program, we can delete the individual objects
	glDeleteShader(vertex_shader);
	glDeleteShader(fragment_shader);

	return program;
}


Rasterizer::Rasterizer(int width, int height, float fovy) : width(width), height(height), fovy(fovy)
{
	camera = Camera(width, height, fovy);
}

int Rasterizer::init()
{
	glfwSetErrorCallback(glfw_callback);

	if (!glfwInit())
	{
		return(EXIT_FAILURE);
	}

	glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
	glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 6);
	glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
	glfwWindowHint(GLFW_SAMPLES, 8);
	glfwWindowHint(GLFW_RESIZABLE, GL_TRUE);
	glfwWindowHint(GLFW_DOUBLEBUFFER, GL_TRUE);

	window = glfwCreateWindow(width, height, "PG2 OpenGL", nullptr, nullptr);
	glfwSetKeyCallback(window, key_callback);
	glfwSetCursorPosCallback(window, cursor_position_callback);
	glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
	if (!window)
	{
		glfwTerminate();
		return EXIT_FAILURE;
	}
	glfwSetFramebufferSizeCallback(window, framebuffer_resize_callback);
	glfwMakeContextCurrent(window);
	if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))
	{
		if (!gladLoadGL())
		{
			return EXIT_FAILURE;
		}
	}
	glEnable(GL_DEBUG_OUTPUT);
	glDebugMessageCallback(gl_callback, nullptr);
	printf("OpenGL %s, ", glGetString(GL_VERSION));
	printf("%s", glGetString(GL_RENDERER));
	printf(" (%s)\n", glGetString(GL_VENDOR));
	printf("GLSL %s\n", glGetString(GL_SHADING_LANGUAGE_VERSION));
	glEnable(GL_MULTISAMPLE);
	// map from the range of NDC coordinates <-1.0, 1.0>^2 to <0, width> x <0, height>
	glViewport(0, 0, width, height);
	// GL_LOWER_LEFT (OpenGL) or GL_UPPER_LEFT (DirectX, Windows) and GL_NEGATIVE_ONE_TO_ONE or GL_ZERO_TO_ONE
	glClipControl(GL_UPPER_LEFT, GL_NEGATIVE_ONE_TO_ONE);



	this->shadow_program_ = load_shader_program("shadow_first_pass.vert", "shadow_first_pass.frag");
	shader_program = load_shader_program("basic_shader.vert", "basic_shader.frag");
	glUseProgram(shader_program);

	glPointSize(10.0f);
	glLineWidth(1.0f);
	glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);


	//std::string model_path = "../../data/6887/6887_allied_avenger.obj";
	std::string model_path = "../../data/shadow_ship/6887_allied_avenger_gi2.obj";
	//std::string model_path = "../../data/piece_02/piece_02.obj";
	model = Model(model_path);

	glEnable(GL_DEPTH_TEST);



	
	this->modelTransform.translation = glm::vec3(0.0f, 100.0f, 200.0f);
	this->modelTransform.scale = glm::vec3(1.0f);
	this->modelTransform.rotation.x = glm::radians(90.f);
	this->modelTransform.rotation.y = glm::radians(45.f);
	this->modelTransform.update_model_matrix();

}

int Rasterizer::init_shadow_map()
{
	glGenTextures(1, &tex_shadow_map_); // texture to hold the depth values from the light's perspective
	glBindTexture(GL_TEXTURE_2D, tex_shadow_map_);
	// GL_DEPTH_COMPONENT ... each element is a single depth value. The GL converts it to floating point, multiplies by the signed scale
	// factor GL_DEPTH_SCALE (1), adds the signed bias GL_DEPTH_BIAS (0), and clamps to the range [0, 1] – this will be important later
	glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT, shadow_width, shadow_height, 0, GL_DEPTH_COMPONENT, GL_FLOAT, 0);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);
	const float color[] = { 1.0f, 1.0f, 1.0f, 1.0f }; // areas outside the light's frustum will be lit
	glTexParameterfv(GL_TEXTURE_2D, GL_TEXTURE_BORDER_COLOR, color);
	glBindTexture(GL_TEXTURE_2D, 0);
	glGenFramebuffers(1, &fbo_shadow_map_); // new frame buffer
	glBindFramebuffer(GL_FRAMEBUFFER, fbo_shadow_map_);
	glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, tex_shadow_map_, 0); // attach the texture as depth
	glDrawBuffer(GL_NONE); // we don't need any color buffer during the first pass
	glBindFramebuffer(GL_FRAMEBUFFER, 0); // bind the default framebuffer back


	return 0;
}

int Rasterizer::main_loop()
{



	while (!glfwWindowShouldClose(window))
	{
		glClearColor(0.2f, 0.3f, 0.3f, 1.0f);
		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);

		this->shadow_map_first_pass();


		GLint viewport[4];
		glGetIntegerv(GL_VIEWPORT, viewport);

		glm::mat4 V = glm::mat4(1.0f);
		glm::mat4 P = glm::mat4(1.0f);

		if (camera.GetVP(V, P))
		{
			SetMatrix4x4(shader_program, glm::value_ptr(V), "V");
			SetMatrix4x4(shader_program, glm::value_ptr(P), "P");
			SetVector3(shader_program, glm::value_ptr(camera.GetPos()), "camera.pos");
		}
		SetMatrix4x4(shader_program, glm::value_ptr(modelTransform.model_matrix), "M");


		glm::mat4 mlp = light.getLP() *modelTransform.model_matrix;
		SetMatrix4x4(shader_program, glm::value_ptr(mlp), "mlp");

		// FIX 2: Bind the shadow map texture so the fragment shader can read it
		glActiveTexture(GL_TEXTURE0);
		glBindTexture(GL_TEXTURE_2D, tex_shadow_map_);
		// Tell the "shadow_map" uniform sampler to use texture unit 0
		glUniform1i(glGetUniformLocation(shader_program, "shadow_map"), 0);

		model.draw(shader_program);



		glfwSwapBuffers(window);
		glfwPollEvents();
	}

	glDeleteProgram(shader_program);
	glfwTerminate();
	return EXIT_SUCCESS;
}

int Rasterizer::shadow_map_first_pass()
{
	glUseProgram(shadow_program_);
	glViewport(0, 0, shadow_width, shadow_height);
	glBindFramebuffer(GL_FRAMEBUFFER, fbo_shadow_map_);
	glClear(GL_DEPTH_BUFFER_BIT);
	// set up the light source through the MLP matrix
	glm::mat4 mlp = light.getLP() *modelTransform.model_matrix;
	SetMatrix4x4(shadow_program_, glm::value_ptr(mlp), "mlp");

	this->model.draw(shadow_program_);

	/*Texture4f shadow_map(shadow_width, shadow_height);
	glReadBuffer(GL_COLOR_ATTACHMENT0);
	glReadPixels(0, 0, shadow_width, shadow_height,
		GL_BGRA, GL_FLOAT, shadow_map.data());*/
	//shadow_map.Save("shadow_map.exr");

	glBindFramebuffer(GL_FRAMEBUFFER, 0);
	glViewport(0, 0, camera.Width(), camera.Height());
	glUseProgram(shader_program);

	return 0;
}

int Rasterizer::load_maps()
{
	auto irradiance_map = Texture3f("../../data/maps/lebombo_irradiance_map.exr", true);
	SetHandle(this->shader_program, irradiance_map.get_handle(), "irradiance");

	auto integration_map = Texture3f("../../data/maps/brdf_integration_map_ct_ggx.exr", true);
	SetHandle(this->shader_program, integration_map.get_handle(), "integration");

	
	std::vector<std::string> env_suffixes = { "001", "125", "250", "375", "500", "625", "750", "875", "999" };

	GLuint tex_prefiltered;
	glGenTextures(1, &tex_prefiltered);
	glBindTexture(GL_TEXTURE_2D, tex_prefiltered);

	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER,
		GL_LINEAR_MIPMAP_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
	

	// 2. Upload each pre-filtered map to its corresponding mip level
	for (int level = 0; level < (int)env_suffixes.size(); ++level)
	{
		std::string path = "../../data/maps/lebombo_prefiltered_env_map_" + env_suffixes[level] + ".exr";
		auto map_data = Texture3f(path, true); // Assuming this loads HDR data

		// Upload to mip level 'level'
		// Adjust GL_RGB32F/GL_FLOAT if your Texture3f uses different internal formats
		glTexImage2D(GL_TEXTURE_2D, level, GL_RGB32F, map_data.width(), map_data.height(), 0, GL_RGB, GL_FLOAT, map_data.data());


		// 2. Generate the mipmap chain for this specific roughness map[cite: 1]
		
	}
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, (GLint)env_suffixes.size() - 1);
	// 3. Make bindless and set the single handle
	GLuint64 prefiltered_handle = glGetTextureHandleARB(tex_prefiltered);
	glMakeTextureHandleResidentARB(prefiltered_handle);
	glBindTexture(GL_TEXTURE_2D, 0);

	// Use a single uniform instead of an array in your shader
	SetHandle(this->shader_program, prefiltered_handle, "prefiltered_env_map");



	return 0;
}
