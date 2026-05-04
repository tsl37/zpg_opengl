#version 460 core

struct Camera {
    vec3 pos;
    vec3 dir;
};

layout ( location = 0 ) in vec4 in_position_ms;
layout ( location = 1 ) in vec3 in_normal_ms;
layout ( location = 2 ) in vec2 vTexCoord_in;
layout ( location = 3 ) in int mat_idx;
layout ( location = 4 ) in vec4 tangent;

uniform mat4 P; 
uniform mat4 V; 
uniform mat4 M; 
uniform mat4 mlp;

out flat Camera cam;
flat out int mat_index;
out vec2 vTexCoord;
out vec3 v_pos_ws;
out vec3 position_lcs;

out vec3 v_T;
out vec3 v_B;
out vec3 v_N;

void main( void )
{
    vec4 world_pos = M * in_position_ms;
    v_pos_ws = world_pos.xyz;
    mat4 invV = inverse(V);
   
    vec3 extractedCamPos = invV[3].xyz; 
    vec3 extractedCamDir = -vec3(V[0][2], V[1][2], V[2][2]);


    cam.pos = extractedCamPos;
    cam.dir = extractedCamDir;

   
    mat3 normalMatrix = transpose(inverse(mat3(M)));
  


        // In main():
    v_N = normalMatrix * in_normal_ms;
    v_T = normalMatrix * tangent.xyz;
    v_B = cross(normalize(v_N), normalize(v_T)) * tangent.w;

    vec3 V_dir = normalize(cam.pos - v_pos_ws);

    vTexCoord = vTexCoord_in;
    vTexCoord[1] = 1- vTexCoord[1];
    mat_index = mat_idx;
    
    vec4 tmp = mlp * vec4( in_position_ms.xyz, 1.0f );
    position_lcs = tmp.xyz / tmp.w;

    gl_Position = P * V* M * in_position_ms; 
}