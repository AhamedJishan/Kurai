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
uniform mat4 u_View;
uniform mat4 u_Projection;
#ifdef SKINNED
uniform mat4 u_MatrixPalette[128];
#endif

out VS_OUT
{
    vec3 FragPos;
    vec3 Normal;
    vec2 TexCoord;
    vec3 Tangent;
} vs_out;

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

	vec4 worldPos = u_Model * localPos;
    gl_Position = u_Projection * u_View * worldPos;

    vs_out.FragPos = worldPos.xyz;
    vs_out.TexCoord = a_TexCoord;

    #ifdef SKINNED
    mat3 normalMatrix = mat3(transpose(inverse(u_Model))) * mat3(skinMatrix);
    #else
    mat3 normalMatrix = mat3(transpose(inverse(u_Model)));
    #endif

    vs_out.Normal = normalize(normalMatrix * a_Normal);
    vs_out.Tangent = normalize(normalMatrix * a_Tangent);
}
//---------------------------------------------------------

#type fragment
#version 330 core

out vec4 OutColor;

// to be set by Phong Material
uniform sampler2D u_DiffuseTexture;
uniform sampler2D u_SpecularTexture;
uniform sampler2D u_NormalTexture;
uniform sampler2D u_EmissiveTexture;

uniform sampler2DArrayShadow u_Shadowmap;
uniform float u_CascadeEndDistances[CASCADE_COUNT];
uniform mat4 u_LightSpaceMatrices[CASCADE_COUNT];
uniform mat4 u_View;

uniform bool u_HasDiffuseMap;
uniform bool u_HasSpecularMap;
uniform bool u_HasNormalMap;
uniform bool u_HasEmissiveMap;

uniform vec3 u_DiffuseColor;
uniform vec3 u_SpecularColor;
uniform vec3 u_EmissiveColor;
uniform float u_Shininess;

// to be set by Renderer
uniform float u_FogDensity;
uniform vec3 u_FogColor;
uniform vec3 u_ViewPosition;
uniform vec3 u_AmbientColor;
uniform vec3 u_DirectionalLightColor;
uniform vec3 u_DirectionalLightDirection;
uniform float u_DirectionalLightIntensity;

in VS_OUT
{
    vec3 FragPos;
    vec3 Normal;
    vec2 TexCoord;
    vec3 Tangent;
} frag_in;

vec3 SRGBToLinear(vec3 c) {
    return pow(c, vec3(2.2));
}
vec4 SRGBToLinear(vec4 c) {
    return vec4(pow(c.rgb, vec3(2.2)), c.a);
}
vec3 LinearToSRGB(vec3 c) {
    return pow(c, vec3(1.0 / 2.2));
}
vec4 LinearToSRGB(vec4 c) {
    return vec4(pow(c.rgb, vec3(1.0 / 2.2)), c.a);
}

float CalculateShadow()
{
    vec4 fragPosCamViewSpace = u_View * vec4(frag_in.FragPos, 1.0);
    float currentDepth = abs(fragPosCamViewSpace.z);
    int cascadeLevel = CASCADE_COUNT - 1;
    for (int i = 0; i < CASCADE_COUNT; i++)
    {
        if (currentDepth <= u_CascadeEndDistances[i])
        {
            cascadeLevel = i;
            break;
        }
    }

    vec4 fragPosLightSpace = u_LightSpaceMatrices[cascadeLevel] * vec4(frag_in.FragPos, 1.0);
    vec3 shadowCoord = fragPosLightSpace.xyz / fragPosLightSpace.w;
    shadowCoord = shadowCoord * 0.5 + 0.5;

    if (shadowCoord.z > 1.0)
        return 0.0;

    vec3 N = normalize(frag_in.Normal);
    vec3 L = normalize(-u_DirectionalLightDirection);
    vec2 texelSize = 1.0 / vec2(textureSize(u_Shadowmap, 0));
    float bias = max(0.05 * texelSize.x * (1.0 - dot(N, L)), 0.005);    // min/max should be a function of texel size and world unit
    float refDepth = shadowCoord.z - bias;
    float lit = 0.0;

    // 3x3 PCF (9 samples)
    // total 9x4=36 samplings. Need to check gpu performance
    for(int x = -1; x <= 1; x++)
    {
        for(int y = -1; y <= 1; y++)
        {
            lit += texture(u_Shadowmap, vec4(shadowCoord.xy + texelSize * vec2(x, y), cascadeLevel, refDepth));
        }
    }
    lit /= 9.0;

    return 1.0 - lit;
}

void main()
{
    // since i am using blender->obj, blender exports linear color, so need to gamma correct
    vec4 baseColor = vec4(u_DiffuseColor, 1);
    if (u_HasDiffuseMap)
    {
        baseColor *= SRGBToLinear(texture(u_DiffuseTexture, frag_in.TexCoord));
    }

    vec3 baseSpecular = vec3(u_SpecularColor);
    if (u_HasSpecularMap)
    {
        baseSpecular *= texture(u_SpecularTexture, frag_in.TexCoord).rgb;
    }

    // Setting the TBN
    vec3 N = normalize(frag_in.Normal);
    vec3 T = normalize(frag_in.Tangent);
    T = normalize(T - dot(T, N) * N);       // Make sure T and N are perpendicular
    vec3 B = normalize(cross(N, T));
    mat3 TBN = mat3(T, B, N);
    vec3 normal = N;
    if (u_HasNormalMap)
    {
        vec3 tangentNormal = texture(u_NormalTexture, frag_in.TexCoord).xyz;
        tangentNormal = tangentNormal * 2.0 - 1.0;
        normal = normalize(TBN * tangentNormal);
    }

    vec3 lightDir = normalize(-u_DirectionalLightDirection);
    vec3 viewDir = normalize(u_ViewPosition - frag_in.FragPos);
    vec3 halfDir = normalize(lightDir + viewDir);
    float nDotL = max(dot(lightDir, normal), 0.0);

    vec3 directionalLightColor = u_DirectionalLightIntensity * u_DirectionalLightColor;

    // --- AMBIENT ---
    vec3 ambientColor = u_AmbientColor * baseColor.rgb;

    // --- DIFFUSE ---
    vec3 diffuseColor = nDotL * directionalLightColor * baseColor.rgb;

    // --- SPECULAR ---
    vec3 specularColor = vec3(0.0);
    if (nDotL > 0 && u_Shininess >= 1)
    {
        float specularFactor = pow(max(dot(normal, halfDir), 0), u_Shininess);
        specularColor = specularFactor * directionalLightColor * baseSpecular;
    }

    // -- PHONG ---
    float shadowFactor = CalculateShadow();
    vec3 phong = ambientColor + (1 - shadowFactor) * (diffuseColor + specularColor);

    // --- FOG (Exponential squared) ---
    float dist = length(frag_in.FragPos - u_ViewPosition);
    float fogIntensity = 1 - exp(-pow(dist * u_FogDensity, 2.0));

    vec3 finalColor = mix(phong, u_FogColor, fogIntensity);

    // --- EMISSIVE ---
    // no gamma correction here, since the emissive color provided is hdr value
    vec3 emissiveColor = vec3(u_EmissiveColor);
    if (u_HasEmissiveMap)
    {
        emissiveColor *= SRGBToLinear(texture(u_EmissiveTexture, frag_in.TexCoord).rgb);
    }

    finalColor += emissiveColor;
    
    OutColor = vec4(finalColor.rgb, baseColor.a);
}