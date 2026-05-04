#pragma once
#include <glm/ext/vector_float3.hpp>
#include <glm/ext/matrix_float4x4.hpp>
#include <glm/ext/matrix_transform.hpp>  
#include <glm/ext/matrix_clip_space.hpp> 

class Light
{
public:
    glm::vec3 pos{0,0,50};
    glm::vec3 dir{ 0.1f, 0.80f, 0.1f};

    glm::mat4 getLP()
    {
      
        glm::vec3 up = glm::vec3(0.0f, 1.0f, 0.0f);

      
        if (glm::abs(glm::dot(glm::normalize(dir), up)) > 0.999f) {
            up = glm::vec3(0.0f, 0.0f, 1.0f);
        }

        glm::mat4 lightView = glm::lookAt(pos, pos + dir, up);

        float orthoSize = 150.0f;
        float nearPlane = 1.0f;
        float farPlane = 500.0f;
        glm::mat4 lightProjection = glm::ortho(-orthoSize, orthoSize, -orthoSize, orthoSize, nearPlane, farPlane);

        return lightProjection * lightView;
    }
};