#pragma once
#include <glm/ext/vector_float3.hpp>
#include <glm/ext/matrix_float4x4.hpp>
class Camera
{
	private:
		float updated;
		glm::vec3 eye;
		glm::vec3 target;
		glm::vec3 up;
		float pitch;
		float yaw;
		float roll;
		glm::mat4 V;
		glm::mat4 P;
		glm::mat4 VP;
		float width, height, fovy;
		
		glm::mat4 V_mat();
		glm::mat4 P_mat();
		void Update();
		void calculate_target();

	public:
		Camera() {};
		Camera(float width, float height, float fovy) ;
		void Move(glm::vec3 move);
		void Rotate(glm::vec3 rotation);
		bool GetVP(glm::mat4& V, glm::mat4& P);
		glm::vec3 GetPos();
		glm::vec3 GetDir();

		int Width() { return this->width; }
		int Height() { return this->height; }

};

