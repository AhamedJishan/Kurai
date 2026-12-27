#type vertex
#version 330 core

layout (location = 0) in vec3 a_Position;

// to be set by Renderer
uniform mat4 u_Model;

void main()
{
    gl_Position = u_Model * vec4(a_Position, 1.0);
}
// -------------------------------------------

#type geometry
#version 330 core

layout (triangles) in;
layout (triangle_strip, max_vertices = MAX_VERTICES) out;

uniform mat4 u_LightSpaceMatrices[CASCADE_COUNT];

void main()
{
    for (int cascadeIndex = 0; cascadeIndex < CASCADE_COUNT; cascadeIndex++)
    {
        for (int vertexIndex = 0; vertexIndex < 3; vertexIndex++)
        {
            gl_Position = u_LightSpaceMatrices[cascadeIndex] * gl_in[vertexIndex].gl_Position;
            gl_Layer = cascadeIndex;
            EmitVertex();
        }
        EndPrimitive();
    }

}
// -------------------------------------------

#type fragment
#version 330 core

void main()
{}