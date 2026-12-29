#type vertex
#version 330 core

layout (location = 0) in vec3 a_Position;
layout (location = 1) in vec3 a_Normal;
layout (location = 2) in vec2 a_TexCoord;
layout (location = 3) in vec3 a_Tangent;
#ifdef SKINNED
layout (location = 4) in ivec4 a_JointIds;
layout (location = 5) in vec4 a_Weights;
#endif

// to be set by Renderer
uniform mat4 u_Model;
#ifdef SKINNED
uniform mat4 u_MatrixPalette[128];
#endif

void main()
{
    vec4 localPos = vec4(a_Position, 1.0);

#ifdef SKINNED
    mat4 skinMatrix = mat4(0.0);
    for (int i = 0; i < 4 ; i++)
    {
        skinMatrix += u_MatrixPalette[a_JointIds[i]] * a_Weights[i];
    }

    localPos = skinMatrix * vec4(a_Position, 1.0);
#endif

    gl_Position = u_Model * localPos;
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