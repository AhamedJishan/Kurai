#type vertex
#version 330 core

layout (location = 0) in vec3 a_Position;

// to be set by Renderer
uniform mat4 u_Model;
uniform mat4 u_LightSpace;

void main()
{
	vec4 worldPos = u_Model * vec4(a_Position, 1.0);
    gl_Position = u_LightSpace * worldPos;
}
// -------------------------------------------

#type fragment
#version 330 core

void main()
{}