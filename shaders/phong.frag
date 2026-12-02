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

// Visual‑polish uniforms (existing)
uniform vec3 uSkyColor;      // Hemisphere sky tint
uniform vec3 uGroundColor;   // Hemisphere ground tint
uniform vec3 uRimColor;      // Rim lighting color
uniform float uRimPower;    // Rim exponent
uniform vec3 uFogColor;      // Fog tint
uniform float uFogDensity;   // Exponential fog density

// NEW uniforms for demo modes
uniform int uRenderMode;            // 0 = Lit, 1 = Heatmap, 2 = Lit + Wireframe
uniform float uTileResolutionLevel; // 0.0 (low) … 1.0 (high)

void main()
{
    // -----------------------------------------------------------------
    // Base colour selection
    // -----------------------------------------------------------------
    vec3 baseColor;
    if (uRenderMode == 1) {
        // Heat‑map gradient: green → yellow → red based on resolution level
        vec3 low  = vec3(0.0, 1.0, 0.0); // green
        vec3 mid  = vec3(1.0, 1.0, 0.0); // yellow
        vec3 high = vec3(1.0, 0.0, 0.0); // red
        float t = clamp(uTileResolutionLevel, 0.0, 1.0);
        if (t < 0.5) {
            baseColor = mix(low, mid, t * 2.0);
        } else {
            baseColor = mix(mid, high, (t - 0.5) * 2.0);
        }
    } else {
        // Normal lit surface – optionally multiplied by vertex colour
        baseColor = uUseVertexColor ? (VertexColor * uObjectColor) : uObjectColor;
    }

    // -----------------------------------------------------------------
    // Classic Phong lighting (ambient, diffuse, specular, rim)
    // -----------------------------------------------------------------
    // Hemisphere ambient lighting (smooth blend based on normal Y)
    float ndotUp = dot(normalize(Normal), vec3(0.0, 1.0, 0.0));
    float hemiFactor = ndotUp * 0.5 + 0.5;
    vec3 hemiAmbient = mix(uGroundColor, uSkyColor, hemiFactor);
    vec3 ambient = uLight.ambientIntensity * uLight.color * uMaterial.ambient * baseColor * hemiAmbient;

    vec3 norm = normalize(Normal);
    vec3 lightDir = normalize(uLight.position - FragPos);
    float diff = max(dot(norm, lightDir), 0.0);
    vec3 diffuse = diff * uLight.diffuseIntensity * uLight.color * uMaterial.diffuse * baseColor;

    vec3 viewDir = normalize(uViewPos - FragPos);
    vec3 reflectDir = reflect(-lightDir, norm);
    float spec = pow(max(dot(viewDir, reflectDir), 0.0), uMaterial.shininess);
    vec3 specular = spec * uLight.specularIntensity * uLight.color * uMaterial.specular;

    // Rim lighting (subtle edge highlight)
    float rim = 1.0 - max(dot(viewDir, normalize(Normal)), 0.0);
    rim = pow(rim, uRimPower);
    vec3 rimLight = rim * uRimColor * baseColor;

    vec3 result = ambient + diffuse + specular + rimLight;

    // -----------------------------------------------------------------
    // Wireframe overlay (mode 2) – dark edges using screen‑space derivatives
    // -----------------------------------------------------------------
    if (uRenderMode == 2) {
        // Derivative of texture coordinates gives an indication of triangle size
        float edge = fwidth(TexCoords.x) + fwidth(TexCoords.y);
        // Turn derivative into a sharp line (0 = interior, 1 = edge)
        float wire = smoothstep(0.0, 0.02, edge);
        // Darken edges (mix with black)
        result = mix(result, vec3(0.0), wire);
    }

    // -----------------------------------------------------------------
    // Exponential fog blending (applies to all modes)
    // -----------------------------------------------------------------
    float distance = length(FragPos - uViewPos);
    float fogFactor = 1.0 - exp(-uFogDensity * distance);
    fogFactor = clamp(fogFactor, 0.0, 1.0);
    result = mix(result, uFogColor, fogFactor);

    FragColor = vec4(result, 1.0);
}

