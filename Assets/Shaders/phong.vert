#version 330 core

layout (location = 0) in vec3 a_Position;
layout (location = 1) in vec3 a_Normal;
layout (location = 2) in vec2 a_TexCoord;
layout (location = 3) in vec3 a_Tangent;

// to be set by Renderer
uniform mat4 u_Model;
uniform mat4 u_View;
uniform mat4 u_Projection;
uniform mat4 u_LightSpace;

out VS_OUT
{
    vec3 FragPos;
    vec3 Normal;
    vec2 TexCoord;
    vec3 Tangent;
    vec4 FragPosLightSpace;
} vs_out;

void main()
{
	vec4 worldPos = u_Model * vec4(a_Position, 1.0);
    gl_Position = u_Projection * u_View * worldPos;

    vs_out.FragPos = worldPos.xyz;
    vs_out.TexCoord = a_TexCoord;

    mat3 normalMatrix = mat3(transpose(inverse(u_Model)));
    vs_out.Normal = normalize(normalMatrix * a_Normal);
    vs_out.Tangent = normalize(normalMatrix * a_Tangent);
    vs_out.FragPosLightSpace = u_LightSpace * worldPos;
}