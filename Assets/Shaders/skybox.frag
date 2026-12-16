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