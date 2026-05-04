#version 460 core
#extension GL_ARB_bindless_texture : require
#extension GL_ARB_gpu_shader_int64 : require 

#define ENV_MAPS_N 9
const float PI = 3.14159265359;

struct GpuMaterial {
    vec3  baseColor;          
    float roughness;         
    
    float metalness;         
    float _pad0;              
    
    uint64_t baseColorTexHandle;
    uint64_t normal_map;        
    uint64_t _pad1;              
};


struct Camera {
    vec3 pos;
    vec3 dir;
};

layout ( location = 0 ) out vec4 FragColor;

uniform uint64_t irradiance;  
uniform uint64_t integration;  
uniform uint64_t prefiltered_env_map;
uniform uint64_t normal_map; 
uniform sampler2D shadow_map;

layout(std430, binding = 0) buffer MaterialBuffer {
    GpuMaterial materials[];
};

in vec3 position_lcs;
in flat Camera cam;


in vec3 v_T;
in vec3 v_B;
in vec3 v_N;

in vec3 v_pos_ws; 
flat in int mat_index;
in vec2 vTexCoord;

const vec2 invAtan = vec2(0.15915494309, 0.31830988618);
vec2 SampleSphericalMap(vec3 v)
{
    vec2 uv = vec2(atan(v.z, v.x), asin(v.y));
    uv *= invAtan;
    uv += 0.5;
    return uv;
}

vec3 fresnelSchlickRoughness(float cosTheta, vec3 F0, float roughness) {
    return F0 + (max(vec3(1.0 - roughness), F0) - F0) * pow(clamp(1.0 - cosTheta, 0.0, 1.0), 5.0);
}

void main( void )
{   
    GpuMaterial mat = materials[mat_index];    

    vec3 T = normalize(v_T);
    vec3 B = normalize(v_B);
    vec3 N = normalize(v_N);
    mat3 TBN_mat = mat3(T, B, N);

    float roughness = mat.roughness; 
    
    float metalness = mat.metalness; 
    vec3 albedo = (mat.baseColorTexHandle != 0) 
    ? texture(sampler2D(unpackUint2x32(mat.baseColorTexHandle)), vTexCoord).rgb 
    : mat.baseColor;

    vec3 normal_tex = (mat.normal_map != 0) 
     ? texture(sampler2D(unpackUint2x32(mat.normal_map)), vTexCoord).rgb 
     : vec3(0.5, 0.5, 1.0);
     normal_tex = 2*normal_tex -vec3(1,1,1);
    vec3 N_ws =   normalize(TBN_mat* normal_tex);
    if (!gl_FrontFacing) {
        N_ws = -N_ws;
     }
    vec3 V = normalize(cam.pos - v_pos_ws);
    vec3 R = normalize(reflect(-V, N_ws)); 
    float NdotV = max(dot(N_ws, V), 0.0);
    
    vec3 F0 = mix(vec3(0.04), albedo, metalness);

    vec3 kS = fresnelSchlickRoughness(NdotV, F0, roughness);
    vec3 kD = (1.0 - kS) * (1.0 - metalness);
    
    vec2 diffuseUV = SampleSphericalMap(N_ws);
    vec3 irradiance_val = texture(sampler2D(unpackUint2x32(irradiance)), diffuseUV).rgb;
    vec3 diffuse = (kD * albedo ) *irradiance_val ;

    vec2 specUV = SampleSphericalMap(R);
    float alpha = roughness * roughness; 
    float lod = alpha * float(ENV_MAPS_N-1); 
   
    vec3 prefilteredColor = textureLod(sampler2D(unpackUint2x32(prefiltered_env_map)), specUV, lod).rgb;
    vec2 envBRDF = texture(sampler2D(unpackUint2x32(integration)), vec2(NdotV, roughness) ).rg;
    vec3 specular = prefilteredColor * (F0 * envBRDF.x +  envBRDF.y);    
    vec3 ambient = (diffuse + specular);
    
    vec2 a_tc = ( position_lcs.xy + vec2( 1.0f ) ) * 0.5f;
   
    float depth = texture( shadow_map, a_tc ).r;
    float bias = 0.01;
    depth = depth * 2.0f - 1.0f; 
    vec2 shadow_texel_size = 1.0f / textureSize( shadow_map, 0 ); 
    const int r = 3;
    float shadow = 0.0f;
    for ( int y = -r; y <= r; ++y ) {
        for ( int x = -r; x <= r; ++x ) {
            vec2 a_tc = ( position_lcs.xy + vec2( 1.0f ) ) * 0.5f; 
            a_tc.y = 1.0 - a_tc.y;
            a_tc += vec2( x, y ) * shadow_texel_size;
            float depth = texture( shadow_map, a_tc ).r;
            depth = depth * 2.0f - 1.0f;
            shadow += (( depth + bias >= position_lcs.z )? 1.0f : 0.25f );
        }
    }
    shadow *= ( 1.0f / ( ( 2 * r + 1 ) * ( 2 * r + 1 ) ) );
  
    FragColor = vec4(ambient*shadow, 1.0f); 
    //FragColor = vec4((N_ws*0.5+0.5), 1.0f); 
  
}