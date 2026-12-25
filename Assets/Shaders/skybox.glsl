#type vertex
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
// -------------------------------------------

#type fragment
#version 330 core

out vec4 OutColor;

uniform samplerCube u_CubeMap;

in VS_OUT
{
    vec3 texCoord;
} frag_in;

void main()
{
    OutColor = texture(u_CubeMap, frag_in.texCoord);
    OutColor = vec4(pow(vec3(OutColor), vec3(2.2)), OutColor.a);
}