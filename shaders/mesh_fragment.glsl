#version 330 core

precision mediump float;

out vec4 FragColor;

//in vec3 diffuseColor; // diffuse base color from attribute data  (NOT USED ATM)
in vec2 TexCoords; 
in vec3 Normal; 
in vec3 FragPos; 
 
// This fragments position in each lights clip space
in vec4 FragPosLightSpace[9];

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

struct DirLight {
    vec3 direction;
    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
    bool castShadows;
    int lightSpaceIndex;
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

struct Material {
    sampler2D diffuse;   // diffuseMap
    sampler2D specular;  // specularMap
    bool hasDiffuseMap;
    float shininess;
    float diffuseMapOpacity;
    vec4 diffuseColor;
};

#define NR_POINT_LIGHTS 1
#define NR_SPOT_LIGHTS 1
uniform int pointLightCount;
uniform int spotLightCount;
uniform int directionalLightCount;

uniform Material material;
#define NR_DIR_LIGHTS 2
uniform DirLight dirLights[NR_DIR_LIGHTS];
uniform SpotLight spotLights[1];
uniform PointLight pointLights[1];
uniform vec3 viewPos;
uniform bool blinn;
uniform bool gamma;
uniform sampler2D shadowMaps[NR_DIR_LIGHTS];
uniform samplerCube cubeShadowMap;
uniform float far_plane;

// function prototypes
vec3 CalcDirLight(DirLight light, vec3 normal, vec3 viewDir,int lightIndex, sampler2D lightShadowMap);
vec3 CalcSpotLight(SpotLight light, vec3 normal, vec3 fragPos, vec3 viewDir,int lightIndex);
vec3 CalcPointLight(PointLight light, vec3 normal, vec3 fragPos, vec3 viewDir,int lightIndex);
float calcShadow(vec4 FragPosLightSpace,vec3 normal, vec3 lightDir, sampler2D shadowMap);
float calcCubeShadow(vec3 fragPos, vec3 lightPos,float far_plane, samplerCube shadowMap);

void main()
{   
    // properties
    vec3 norm    = normalize(Normal);
    vec3 viewDir = normalize(viewPos - FragPos);
    
    // == =====================================================
    // Our lighting is set up in 3 phases: directional, point lights and an optional flashlight
    // For each phase, a calculate function is defined that calculates the corresponding color
    // per lamp. In the main() function we take all the calculated colors and sum them up for
    // this fragment's final color.
    // ========================================================
    int lightIndex = 0;
    // phase 1: directional lighting
    vec3 result = vec3(0.0);

    if(directionalLightCount > 0)
    {
        result += CalcDirLight(
            dirLights[0], norm, viewDir,
            dirLights[0].lightSpaceIndex, shadowMaps[0]
        );
    }

    if(directionalLightCount > 1)
    {
        result += CalcDirLight(
            dirLights[1], norm, viewDir,
            dirLights[1].lightSpaceIndex, shadowMaps[1]
        );
    }

    // phase 2: point lights
   for(int i = 0; i < min(pointLightCount, NR_POINT_LIGHTS); i++){
        result += CalcPointLight(pointLights[i], norm, FragPos, viewDir,lightIndex);      
        lightIndex++;
    } 
    
    // phase 3: spot lights
    for(int i = 0; i < min(spotLightCount, NR_SPOT_LIGHTS); i++){
        result += CalcSpotLight(spotLights[i], norm, FragPos, viewDir,lightIndex);      
        lightIndex++;
    }
   
    if(gamma)
        result = pow(result, vec3(1.0/2.2)); 
    FragColor = vec4(result, 1.0); 
   
}

// calculates the color when using a spot light.
vec3 CalcSpotLight(SpotLight light, vec3 normal, vec3 fragPos, vec3 viewDir,int lightIndex)
{   
    vec3 lightDir = normalize(light.position - fragPos);
    // diffuse shading
    float diff = max(dot(normal, lightDir), 0.0);
    // specular shading
    vec3 reflectDir = reflect(-lightDir, normal);
    float spec = 0.0;//pow(max(dot(viewDir, reflectDir), 0.0), material.shininess);
    if(blinn)
    {
        // Blinn
        vec3 halfwayDir = normalize(lightDir + viewDir);  
        spec = pow(max(dot(normal, halfwayDir), 0.0), 32.0);
    }
    else
    {
        // Phong
        vec3 reflectDir = reflect(-lightDir, normal);
        spec = pow(max(dot(viewDir, reflectDir), 0.0), 8.0);
    }
    // attenuation
    float distance = length(light.position - fragPos);
    float gammaDistanceAttenuation = gamma ? distance * distance : distance;
    float attenuation = 1.0 / (light.constant + light.linear * distance + light.quadratic * gammaDistanceAttenuation);    
    
    // spotlight intensity
    float theta = dot(lightDir, normalize(-light.direction)); 
    float epsilon = light.cutOff - light.outerCutOff;
    float intensity = clamp((theta - light.outerCutOff) / epsilon, 0.0, 1.0);
    // combine results
    vec3 ambient = vec3(0.0);
    vec3 diffuse = vec3(0.0);
    vec3 specular = vec3(0.0);
    if(material.hasDiffuseMap == true){
        ambient = light.ambient * vec3(texture(material.diffuse, TexCoords));
        diffuse = light.diffuse * diff * vec3(texture(material.diffuse, TexCoords));
        specular =light.specular * spec * vec3(texture(material.specular, TexCoords));
    }else {
        ambient = light.ambient * material.diffuseColor.rgb;
        diffuse = light.diffuse * diff * material.diffuseColor.rgb;
        specular = light.specular * spec * material.diffuseColor.rgb;
    }  
   
    ambient *= attenuation * intensity;
    diffuse *= attenuation * intensity;
    specular *= attenuation * intensity;

    // shadow
    //float shadow = castShadows ? calcShadow(FragPosLightSpace[lightIndex], normal, lightDir, shadowMap) : 1.0;
    // Shadow-map generation for this light type is not implemented yet.
    float shadow = 0.0;

    if (shadow < 0.0) {
        return vec3(1.0, 0.0, 0.0); // Red for debug
    }

    return (ambient + (1.0 - shadow) * (diffuse + specular));
}

// calculates the color when using a directional light.
vec3 CalcDirLight(DirLight light, vec3 normal, vec3 viewDir,int lightIndex, sampler2D lightShadowMap)
{
    vec3 lightDir = normalize(-light.direction);

    // diffuse shading
    float diff = max(dot(normal, lightDir), 0.0);
    
    // specular shading
    vec3 reflectDir = reflect(-lightDir, normal);
    float spec = 0.0;
    if(blinn)
    {
        // Blinn
        vec3 halfwayDir = normalize(lightDir + viewDir);  
        spec = pow(max(dot(normal, halfwayDir), 0.0), 32.0);
    }
    else
    {
        // Phong
        vec3 reflectDir = reflect(-lightDir, normal);
        spec = pow(max(dot(viewDir, reflectDir), 0.0), 8.0);
    }
    // combine results
    vec3 ambient = vec3(1.0);
    vec3 diffuse = vec3(1.0);
    vec3 specular = vec3(1.0);
    vec3 color = vec3(texture(material.diffuse, TexCoords));

    // TODO: avoid branching & bool for specular map aswell?. Atm we assume spec map if diffuse map is present.
    if(material.hasDiffuseMap == true){ 
         ambient = light.ambient * color;
         diffuse = light.diffuse * diff * color;
         specular =light.specular * spec * vec3(texture(material.specular, TexCoords)); 
    }else { 
         ambient = light.ambient * material.diffuseColor.rgb;
         diffuse = light.diffuse * diff * material.diffuseColor.rgb;
         specular = light.specular * spec * material.diffuseColor.rgb;
    }

   float shadow = light.castShadows
    ? calcShadow(
        FragPosLightSpace[lightIndex],
        normal, lightDir, lightShadowMap
      )
    : 0.0;

   return (ambient + (1.0 - shadow) * (diffuse + specular));
} 

// calculates the color when using a point light.
vec3 CalcPointLight(PointLight light, vec3 normal, vec3 fragPos, vec3 viewDir,int lightIndex)
{
    vec3 lightDir = normalize(light.position - fragPos);
    // diffuse shading
    float diff = max(dot(normal, lightDir), 0.0);
    // specular shading
    vec3 reflectDir = reflect(-lightDir, normal);
    float spec = 0.0;
    if(blinn)
    {
        // Blinn
        vec3 halfwayDir = normalize(lightDir + viewDir);  
        spec = pow(max(dot(normal, halfwayDir), 0.0), 32.0);
    }
    else
    {
        // Phong
        vec3 reflectDir = reflect(-lightDir, normal);
        spec = pow(max(dot(viewDir, reflectDir), 0.0), 8.0);
    }
    // attenuation
    float distance = length(light.position - fragPos);
    float gammaDistanceAttenuation = gamma ? distance * distance : distance;
    float attenuation = 1.0 / (light.constant + light.linear * distance + light.quadratic * gammaDistanceAttenuation);    
    // combine results
    vec3 ambient = vec3(0.0);
    vec3 diffuse = vec3(0.0);
    vec3 specular = vec3(0.0);
    if(material.hasDiffuseMap == true){
        ambient = light.ambient * vec3(texture(material.diffuse, TexCoords));
        diffuse = light.diffuse * diff * vec3(texture(material.diffuse, TexCoords));
        specular =light.specular * spec * vec3(texture(material.specular, TexCoords)); 
   }else {
        ambient = light.ambient * material.diffuseColor.rgb;
        diffuse = light.diffuse * diff * material.diffuseColor.rgb;
        specular = light.specular * spec * material.diffuseColor.rgb;
    }  
    ambient *= attenuation;
    diffuse *= attenuation;
    specular *= attenuation;

    // shadow
    //float shadow = castShadows ? calcCubeShadow(fragPos,light.position,far_plane,cubeShadowMap) : 1.0;
    // Shadow-map generation for this light type is not implemented yet.
    float shadow = 0.0;

    return (ambient + (1.0 - shadow) * (diffuse + specular));
}


float calcShadow(vec4 FragPosLightSpace,vec3 normal, vec3 lightDir, sampler2D shadowMap){

     // Perform perspective divide.
    vec3 projCoords = FragPosLightSpace.xyz / FragPosLightSpace.w;
    
    // Transform to [0,1] range
    // NDC is [-1,1]; shadow map texture coordinates are [0,1].
    projCoords = projCoords * 0.5 + 0.5;
    
    // PCF (Percentage Closer Filtering)
    float shadow = 0.0;
    //float bias = 0.005;
    float bias = 0.005 * (1.0 - dot(normal, lightDir));
    vec2 texelSize = 1.0 / textureSize(shadowMap, 0);
    for(int x = -2; x <= 2; ++x)
    for(int y = -2; y <= 2; ++y)
    {
        float pcfDepth = texture(shadowMap, projCoords.xy + vec2(x, y) * texelSize).r; 
        shadow += projCoords.z - bias > pcfDepth  ? 1.0 : 0.0;        
    }
    shadow /= 25.0;

    // If beyond far_plane do not shadow
    if(projCoords.z > 1.0)
	{
		shadow = -1.0;
	} 
    return shadow;
}

float calcCubeShadow(vec3 fragPos, vec3 lightPos, float far_plane,samplerCube shadowMap) {
    vec3 fragToLight = fragPos - lightPos;
    float currentDepth = length(fragToLight);

    float shadow = 0.0;
    float bias = 0.001;
    int samples = 4;
    float offset = 0.1;
    for (int x = -samples; x <= samples; ++x) {
        for (int y = -samples; y <= samples; ++y) {
            for (int z = -samples; z <= samples; ++z) {
                float closestDepth = texture(shadowMap, fragToLight + vec3(x, y, z) * offset).r;
                closestDepth *= far_plane; // Undo mapping [0,1]
                if (currentDepth - bias > closestDepth) {
                    shadow += 1.0;
                }
            }
        }
    }
    shadow /= (samples * 2 + 1) * (samples * 2 + 1) * (samples * 2 + 1);

    return shadow;
}