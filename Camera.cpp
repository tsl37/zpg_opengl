#include "Camera.h"
#include <glm/trigonometric.hpp>
#include <glm/ext/matrix_transform.hpp>
#include <glm/ext/matrix_clip_space.hpp>



glm::mat4 Camera::V_mat()
{

	glm::vec3 ze = glm::normalize((eye - target));
	glm::vec3 xe = glm::normalize(glm::cross(up,ze));
	glm::vec3 ye = glm::normalize(glm::cross(ze, xe));

	//return glm::lookAt(eye, target, up);
	return  glm::inverse(glm::mat4{ glm::vec4(xe,0), glm::vec4(ye,0), glm::vec4(ze,0), glm::vec4(eye,1) });

	
}

glm::mat4 Camera::P_mat()
{
	float fov_y_rad = glm::radians(fovy);
	float aspect = width / height;
	float fovx = 2 * glm::atan(aspect * glm::tan(fov_y_rad / 2));
	float near = 0.1;
	float far = 1000;

	float w = 2 * near * glm::tan(fovx / 2);  //2𝑛 tan( 𝑓𝑜𝑣𝑥/2 )
	float h = 2 * near * glm::tan(fov_y_rad / 2);  // 2𝑛 tan (𝑓𝑜𝑣𝑦/2 )

	

	float a = (near + far) / (near - far);
	float b = (2 * near * far) / (near - far);
	glm::vec4 v1 = { 1 / glm::tan(fovx / 2),0,0,0 };
	glm::vec4 v2 = { 0, 1 / glm::tan(fov_y_rad / 2),0,0 };
	glm::vec4 v3 = { 0,0,a,-1 };
	glm::vec4 v4 = { 0,0,b,0 };


	//return glm::perspective(fovy, aspect, near, far);
	return  { v1,v2,v3,v4 };
	
	
}

void Camera::Update()
{
	this->V = V_mat();
	this->P = P_mat();
	this->updated = true;
}

void Camera::calculate_target()  
{  
	
   glm::vec3 direction;
   direction.x = cos(glm::radians(yaw))* cos(glm::radians(pitch));
   direction.y = sin(glm::radians(pitch));  
   direction.z = sin(glm::radians(yaw)) * cos(glm::radians(pitch));  
   direction = glm::normalize(direction);
   this->target = eye + direction;  
}



Camera::Camera(float width, float height, float fovy) : yaw(90.0) ,width(width), height(height), fovy(fovy)
{
	this->eye = { 0,0,-25 };
	this->target = { 0,0,0 };
	this->up = { 0,1,0 };
	this->pitch = 0;
	this->yaw = 90.0;
	this->roll = 0;

	this->calculate_target();
	this->Update();
	
}

void Camera::Move(glm::vec3 move)
{
	glm::vec3 forward = glm::normalize(target - eye);
	forward.y = 0;
	glm::vec3 right = glm::normalize(glm::cross(forward, up));

	this->eye += right * move.x;
	this->eye += forward * move.z;
	this->calculate_target();
	this->Update();
}

void Camera::Rotate(glm::vec3 rotation)
{
	this->yaw += rotation.x;
	this->pitch += rotation.y;
	this->roll += rotation.z;
	this->calculate_target();
	this->Update();
}

bool Camera::GetVP(glm::mat4& V, glm::mat4& P)
{
	auto tmp = updated;
	P = this->P;
	V = this->V;

	this->updated = false;
	return tmp;
}

glm::vec3 Camera::GetPos()
{
	return this->eye;
}

glm::vec3 Camera::GetDir()
{
	return glm::normalize(this->target-eye);
}
