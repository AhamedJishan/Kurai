#version 330 core

out vec4 OutColor;

// to be set by Phong Material
uniform sampler2D u_DiffuseTexture;
uniform sampler2D u_SpecularTexture;
uniform sampler2D u_NormalTexture;
uniform sampler2D u_EmissiveTexture;
uniform sampler2DShadow u_Shadowmap;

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
    vec4 FragPosLightSpace;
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
    vec3 shadowCoord = frag_in.FragPosLightSpace.xyz / frag_in.FragPosLightSpace.w;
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
            lit += texture(u_Shadowmap, vec3(shadowCoord.xy + texelSize * vec2(x, y), refDepth));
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