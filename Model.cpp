#include "Model.h"
#include <iostream>
#include "material.h"

Model::Model(std::string fileName)
{
	load(fileName);
	this->M = glm::mat4(1);
	this->N = glm::transpose(glm::inverse(glm::mat3(this->M)));
}

void Model::load(std::string fileName)
{
	MeshLoader mesh_loader;
	std::vector<std::shared_ptr<TriangularMesh>> meshes;

	mesh_loader.LoadTriangularMesh(fileName, meshes, glm::mat4(1.0f), glm::vec3(0.0f)); // transformation matrix, pivot, material index offset
	
	for (auto& mesh : meshes)
	{
			
		mesh->apply_transformation(); // apply the transformation to the actual vertices and reset the transformation to identity
		
		auto material = mesh->material();

		this->meshes.push_back(ModelMesh(*material.get()));
		const Color3f diff_coef = material->diffuse(glm::vec2(0.5f, 0.5f)); // diffuse_coefficient = diffuse_color * diffuse_texture(u, v)
		printf("%u, %s: diff_value = (%0.3f, %0.3f, %0.3f)\n",
			mesh->vertex_buffer()->mat_idx.x, // material index stored at each vertex
			mesh->material()->name().c_str(), // material name
			diff_coef.data[0], diff_coef.data[1], diff_coef.data[2]);

		const Vertex* vertices = mesh->vertex_buffer();
		const Triangle* indices = mesh->index_buffer();
		


		GLuint VBO = 0;
		glGenBuffers(1, &VBO);

		GLuint IBO = 0;
		glGenBuffers(1, &IBO);
		glGenVertexArrays(1, &this->meshes.back().VAO);
		glBindVertexArray(this->meshes.back().VAO);
		glBindBuffer(GL_ARRAY_BUFFER, VBO);
		glBufferData(GL_ARRAY_BUFFER, sizeof(Vertex) * mesh->vertex_buffer_count(), vertices, GL_STATIC_DRAW);

		 

		glEnableVertexAttribArray(0);
		glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (GLvoid*)offsetof(Vertex, position));


		glEnableVertexAttribArray(1);
		glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (GLvoid*)offsetof(Vertex, normal));


		glEnableVertexAttribArray(2);
		glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (GLvoid*)offsetof(Vertex, tex_coord));


		glEnableVertexAttribArray(3);
		glVertexAttribIPointer(3, 1, GL_UNSIGNED_INT, sizeof(Vertex), (GLvoid*)offsetof(Vertex, mat_idx));

		glEnableVertexAttribArray(4);
		glVertexAttribPointer(4, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (GLvoid*)offsetof(Vertex, tangent));

		

		//Index Buffer
		glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, IBO);
		glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(GLuint) * mesh->face_count() * 3, indices, GL_STATIC_DRAW);
		glBindBuffer(GL_ARRAY_BUFFER, 0);
		glBindVertexArray(this->meshes.back().VAO);

		GLuint err = glGetError();
		if (err != GL_NO_ERROR) {
			std::cout << "GL ERROR: " << err << std::endl;
		}
		this->meshes.back().elements = mesh->face_count() * 3;


	}



	std::vector<GPU_material> gpuMaterials;
	for (auto mat: mesh_loader.material_table())
	{
	
		gpuMaterials.push_back(mat.get()->get_gpu_material());
	}

	GLuint ssbo;
	glGenBuffers(1, &ssbo);
	glBindBuffer(GL_SHADER_STORAGE_BUFFER, ssbo);
	glBufferData(GL_SHADER_STORAGE_BUFFER, gpuMaterials.size() * sizeof(GPU_material), gpuMaterials.data(), GL_STATIC_DRAW);
	glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 0, ssbo); // binding = 0
	printf("SSBOS done \n");

}

void Model::draw(GLuint shader) const
{
	for (auto &mesh : meshes)
	{
		glBindVertexArray(mesh.VAO);
		glDrawElements(GL_TRIANGLES, mesh.elements, GL_UNSIGNED_INT, 0);
		glBindVertexArray(0);
	}
}
