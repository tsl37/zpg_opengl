#pragma once
#include <string>
#include "glutils.h"



class Model
{
	class ModelMesh
	{
		public:
		GLuint VAO = 0;
		size_t elements;
		size_t element_size;
		Material material;
		ModelMesh(Material mat) : material(mat){}
	};

private:
	std::vector<ModelMesh> meshes;
	glm::mat4 M;
	glm::mat3 N;

	void load(std::string fileName);


public:
	
	void draw(GLuint shader) const;
	Model() {};
	Model(std::string fileName);
};

