#version 330 core

const int MAX_POINT_LIGHTS = 16;

struct Material {
    sampler2D texture_diffuse1;
    sampler2D texture_specular1;
    vec3 diffuseColor;
    float shininess;
    vec3 emissionColor;
    float emissionIntensity;
};

struct DirLight {
    vec3 direction;
    vec3 ambient;
    vec3 diffuse;
};

struct PointLight {
    vec3 position;
    float constant;
    float linear;
    float quadratic;
    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
};

struct SpotLight {
    vec3 position;
    vec3 direction;
    float cutOff;
    float outerCutOff;
    float constant;
    float linear;
    float quadratic;
    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
};

in vec3 FragPos;
in vec3 Normal;
in vec2 TexCoords;
out vec4 FragColor;

uniform vec3 viewPos;
uniform Material material;
uniform DirLight dirLight;
uniform PointLight pointLights[MAX_POINT_LIGHTS];
uniform SpotLight spotLight;
uniform bool dirEnabled;
uniform int pointLightCount;
uniform bool spotEnabled;
uniform bool hasDiffuseMap;
uniform bool hasSpecularMap;
uniform bool textureOnly;
uniform vec3 objectTint = vec3(1.0);
uniform float lightLevel = 1.0;

vec3 Albedo()
{
    vec3 color = hasDiffuseMap ? texture(material.texture_diffuse1, TexCoords).rgb
                              : material.diffuseColor;
    return color * objectTint;
}

vec3 SpecularMap()
{
    return hasSpecularMap ? texture(material.texture_specular1, TexCoords).rgb
                          : vec3(0.0);
}

vec3 CalcDirLight(DirLight light, vec3 normal, vec3 albedo)
{
    vec3 lightDir = normalize(-light.direction);
    float diffuseFactor = max(dot(normal, lightDir), 0.0);
    return (light.ambient + light.diffuse * diffuseFactor) * albedo;
}

vec3 CalcPointLight(PointLight light, vec3 normal, vec3 fragPos, vec3 viewDir,
                    vec3 albedo, vec3 specularMap)
{
    vec3 toLight = light.position - fragPos;
    float distance = length(toLight);
    vec3 lightDir = toLight / max(distance, 0.0001);
    float diffuseFactor = max(dot(normal, lightDir), 0.0);
    vec3 reflectDir = reflect(-lightDir, normal);
    float specularFactor = diffuseFactor > 0.0
        ? pow(max(dot(viewDir, reflectDir), 0.0), max(material.shininess, 0.0001))
        : 0.0;
    float attenuation = 1.0 / max(light.constant + light.linear * distance +
                                  light.quadratic * distance * distance, 0.0001);
    vec3 ambient = light.ambient * albedo;
    vec3 diffuse = light.diffuse * diffuseFactor * albedo;
    vec3 specular = light.specular * specularFactor * specularMap;
    return (ambient + diffuse + specular) * attenuation;
}

vec3 CalcSpotLight(SpotLight light, vec3 normal, vec3 fragPos, vec3 viewDir,
                   vec3 albedo, vec3 specularMap)
{
    vec3 toLight = light.position - fragPos;
    float distance = length(toLight);
    vec3 lightDir = toLight / max(distance, 0.0001);
    float diffuseFactor = max(dot(normal, lightDir), 0.0);
    vec3 reflectDir = reflect(-lightDir, normal);
    float specularFactor = diffuseFactor > 0.0
        ? pow(max(dot(viewDir, reflectDir), 0.0), max(material.shininess, 0.0001))
        : 0.0;
    float attenuation = 1.0 / max(light.constant + light.linear * distance +
                                  light.quadratic * distance * distance, 0.0001);
    float theta = dot(lightDir, normalize(-light.direction));
    float epsilon = max(light.cutOff - light.outerCutOff, 0.0001);
    float intensity = clamp((theta - light.outerCutOff) / epsilon, 0.0, 1.0);

    vec3 ambient = light.ambient * albedo;
    vec3 diffuse = light.diffuse * diffuseFactor * albedo;
    vec3 specular = light.specular * specularFactor * specularMap;
    return (ambient + diffuse + specular) * attenuation * intensity;
}

void main()
{
    vec3 albedo = Albedo();
    if (textureOnly) {
        FragColor = vec4(albedo, 1.0);
        return;
    }

    vec3 normal = normalize(Normal);
    vec3 toEye = viewPos - FragPos;
    vec3 viewDir = toEye / max(length(toEye), 0.0001);
    vec3 specularMap = SpecularMap();
    vec3 result = vec3(0.0);
    if (dirEnabled)
        result += CalcDirLight(dirLight, normal, albedo);
    for (int i = 0; i < clamp(pointLightCount, 0, MAX_POINT_LIGHTS); ++i)
        result += CalcPointLight(pointLights[i], normal, FragPos, viewDir, albedo, specularMap);
    if (spotEnabled)
        result += CalcSpotLight(spotLight, normal, FragPos, viewDir, albedo, specularMap);

    vec3 emission = material.emissionColor * max(material.emissionIntensity, 0.0);
    FragColor = vec4(result * lightLevel + emission, 1.0);
}
