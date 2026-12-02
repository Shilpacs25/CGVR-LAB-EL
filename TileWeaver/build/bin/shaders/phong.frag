#version 330 core

in vec3 FragPos;
in vec3 Normal;
in vec2 TexCoords;
in vec3 VertexColor;

out vec4 FragColor;

struct Light {
    vec3 position;
    vec3 color;
    float ambientIntensity;
    float diffuseIntensity;
    float specularIntensity;
};

struct Material {
    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
    float shininess;
};

uniform vec3 uViewPos;
uniform Light uLight;
uniform Material uMaterial;
uniform vec3 uObjectColor;
uniform bool uUseVertexColor;
uniform int uRenderMode;
uniform float uTileResolutionLevel;

void main()
{
        vec3 baseColor = uUseVertexColor ? (VertexColor * uObjectColor) : uObjectColor;
    if (uRenderMode == 1) {
        vec3 lowCol  = vec3(0.15, 0.45, 0.95);
        vec3 midCol  = vec3(0.18, 0.85, 0.42);
        vec3 highCol = vec3(0.96, 0.25, 0.18);
        vec3 heat = (uTileResolutionLevel < 0.5)
            ? mix(lowCol, midCol, uTileResolutionLevel * 2.0)
            : mix(midCol, highCol, (uTileResolutionLevel - 0.5) * 2.0);
        baseColor = heat;
    }

    // 1. Ambient component
    vec3 ambient = uLight.ambientIntensity * uLight.color * uMaterial.ambient * baseColor;

    // 2. Diffuse component
    vec3 norm = normalize(Normal);
    vec3 lightDir = normalize(uLight.position - FragPos);
    float diff = max(dot(norm, lightDir), 0.0);
    vec3 diffuse = diff * uLight.diffuseIntensity * uLight.color * uMaterial.diffuse * baseColor;

    // 3. Specular component (Phong reflection)
    vec3 viewDir = normalize(uViewPos - FragPos);
    vec3 reflectDir = reflect(-lightDir, norm);
    float spec = pow(max(dot(viewDir, reflectDir), 0.0), uMaterial.shininess);
    vec3 specular = spec * uLight.specularIntensity * uLight.color * uMaterial.specular;

    vec3 result = ambient + diffuse + specular;
    FragColor = vec4(result, 1.0);
}


