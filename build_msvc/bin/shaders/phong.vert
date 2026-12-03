#version 330 core

layout (location = 0) in vec3 aPos;
layout (location = 1) in vec3 aNormal;
layout (location = 2) in vec2 aTexCoords;
layout (location = 3) in vec3 aColor;

out vec3 FragPos;
out vec3 Normal;
out vec2 TexCoords;
out vec3 VertexColor;

uniform mat4 uModel;
uniform mat4 uView;
uniform mat4 uProjection;
uniform mat3 uNormalMatrix;
uniform float uTime;
uniform bool uIsWater;

void main()
{
    vec4 worldPos = uModel * vec4(aPos, 1.0);
    vec3 localNormal = aNormal;

    if (uIsWater) {
        float wave1 = sin(worldPos.x * 0.8 + uTime * 2.2) * 0.04;
        float wave2 = cos(worldPos.z * 0.9 - uTime * 1.7) * 0.035;
        worldPos.y += wave1 + wave2;
        float dwdx = cos(worldPos.x * 0.8 + uTime * 2.2) * 0.8 * 0.04;
        float dwdz = -sin(worldPos.z * 0.9 - uTime * 1.7) * 0.9 * 0.035;
        localNormal = normalize(vec3(-dwdx, 1.0, -dwdz));
    }

    FragPos = worldPos.xyz;
    Normal = normalize(uIsWater ? localNormal : (uNormalMatrix * localNormal));
    TexCoords = aTexCoords;
    VertexColor = aColor;

    gl_Position = uProjection * uView * worldPos;
}

