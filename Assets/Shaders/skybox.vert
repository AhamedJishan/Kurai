#version 330 core

layout (location = 0) in vec3 a_Position;

uniform mat4 u_View;
uniform mat4 u_Projection;

out VS_OUT
{
    vec3 texCoord;
} vs_out;

void main()
{
    mat4 viewMatNoTranslation = mat4(mat3(u_View));
    vec4 position = u_Projection * viewMatNoTranslation * vec4(a_Position, 1.0);
    gl_Position = position.xyww;

    vs_out.texCoord = a_Position;
}