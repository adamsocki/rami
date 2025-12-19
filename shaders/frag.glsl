#version 450

// Inputs from vertex shader
layout(location = 0) in vec3 fragWorldPos;
layout(location = 1) in vec3 fragNormal;
layout(location = 2) in vec2 fragUV;
layout(location = 3) in vec3 fragColor;
layout(location = 4) in vec4 fragEntityColor;

// Output color
layout(location = 0) out vec4 outColor;

// PBR textures (set 0)
layout(set = 0, binding = 0) uniform sampler2D baseColorTex;
layout(set = 0, binding = 1) uniform sampler2D metallicRoughnessTex;
layout(set = 0, binding = 2) uniform sampler2D normalTex;
layout(set = 0, binding = 3) uniform MaterialParams {
    vec4 baseColorFactor;
    vec4 mrac; // metallicFactor, roughnessFactor, alphaCutoff, alphaMode
} material;

layout(push_constant) uniform PushConstants {
    mat4 viewProj;
    vec4 cameraPos;
} pc;

#define MAX_LIGHTS 16

struct Light {
    vec4 position;    // w = type (0=dir,1=point,2=spot)
    vec4 direction;   // xyz = dir (rays), w = range
    vec4 color;       // rgb = color, a = intensity
    vec4 params;      // inner_cos, outer_cos, falloff, enabled
};

layout(set = 1, binding = 0) uniform LightingData {
    vec4 ambient;
    ivec4 light_info;  // x = light_count
    Light lights[MAX_LIGHTS];
} lighting;

// Constants
const float PI = 3.14159265359;

// GGX/Trowbridge-Reitz normal distribution function
float DistributionGGX(vec3 N, vec3 H, float roughness) {
    float a = roughness * roughness;
    float a2 = a * a;
    float NdotH = max(dot(N, H), 0.0);
    float NdotH2 = NdotH * NdotH;
    
    float nom = a2;
    float denom = (NdotH2 * (a2 - 1.0) + 1.0);
    denom = PI * denom * denom;
    
    return nom / max(denom, 0.0001);
}

// Schlick-GGX geometry function
float GeometrySchlickGGX(float NdotV, float roughness) {
    float r = roughness + 1.0;
    float k = (r * r) / 8.0;
    
    float nom = NdotV;
    float denom = NdotV * (1.0 - k) + k;
    
    return nom / max(denom, 0.0001);
}

// Smith geometry function
float GeometrySmith(vec3 N, vec3 V, vec3 L, float roughness) {
    float NdotV = max(dot(N, V), 0.0);
    float NdotL = max(dot(N, L), 0.0);
    float ggx2 = GeometrySchlickGGX(NdotV, roughness);
    float ggx1 = GeometrySchlickGGX(NdotL, roughness);
    
    return ggx1 * ggx2;
}

// Fresnel-Schlick approximation
vec3 FresnelSchlick(float cosTheta, vec3 F0) {
    return F0 + (1.0 - F0) * pow(clamp(1.0 - cosTheta, 0.0, 1.0), 5.0);
}

float CalculateAttenuation(float distance, float range, float falloff) {
    if (range <= 0.0001) return 1.0;
    float x = clamp(distance / range, 0.0, 1.0);
    float f = max(falloff, 0.0);
    return pow(1.0 - x, f);
}

vec3 CalculateLightContribution(Light light, vec3 world_pos, vec3 N, vec3 V,
                                vec3 albedo, float metallic, float roughness, vec3 F0) {
    int type = int(light.position.w + 0.5);
    vec3 radiance = light.color.rgb * light.color.a;

    vec3 L = vec3(0.0);
    float attenuation = 1.0;

    if (type == 0) {
        L = normalize(-light.direction.xyz);
    } else {
        vec3 to_light = light.position.xyz - world_pos;
        float dist = length(to_light);
        L = to_light / max(dist, 0.0001);
        attenuation = CalculateAttenuation(dist, light.direction.w, light.params.z);

        if (type == 2) {
            vec3 spot_dir = normalize(light.direction.xyz);
            vec3 to_frag = normalize(world_pos - light.position.xyz);
            float cos_theta = dot(spot_dir, to_frag);
            float spot = smoothstep(light.params.y, light.params.x, cos_theta);
            attenuation *= spot;
        }
    }

    vec3 H = normalize(V + L);

    float NDF = DistributionGGX(N, H, roughness);
    float G = GeometrySmith(N, V, L, roughness);
    vec3 F = FresnelSchlick(max(dot(H, V), 0.0), F0);

    vec3 numerator = NDF * G * F;
    float denominator = 4.0 * max(dot(N, V), 0.0) * max(dot(N, L), 0.0) + 0.0001;
    vec3 specular = numerator / denominator;

    vec3 kS = F;
    vec3 kD = vec3(1.0) - kS;
    kD *= 1.0 - metallic;

    float NdotL = max(dot(N, L), 0.0);
    vec3 Lo = (kD * albedo / PI + specular) * radiance * attenuation * NdotL;
    return Lo;
}

void main() {
    // Sample textures
    vec4 baseColor = texture(baseColorTex, fragUV) * material.baseColorFactor;
    vec4 metallicRoughness = texture(metallicRoughnessTex, fragUV);
    
    // Apply entity color tint
    vec3 albedo = baseColor.rgb * fragColor * fragEntityColor.rgb;
    
    // Metallic is in blue channel, roughness is in green channel (glTF spec)
    float metallic = clamp(metallicRoughness.b * material.mrac.x, 0.0, 1.0);
    float roughness = clamp(metallicRoughness.g * material.mrac.y, 0.04, 1.0);
    
    // Normal (could sample from normal map and transform, but using geometry normal for simplicity)
    vec3 N = normalize(fragNormal);
    
    // View direction
    vec3 V = normalize(pc.cameraPos.xyz - fragWorldPos);
    
    // Calculate reflectance at normal incidence
    vec3 F0 = vec3(0.04); // Dielectric
    F0 = mix(F0, albedo, metallic);
    

    vec3 ambient = lighting.ambient.rgb * lighting.ambient.a * albedo;
    vec3 Lo = vec3(0.0);
    int light_count = lighting.light_info.x;
    for (int i = 0; i < light_count && i < MAX_LIGHTS; i++) {
        if (lighting.lights[i].params.w > 0.5) {
            Lo += CalculateLightContribution(lighting.lights[i], fragWorldPos, N, V,
                                             albedo, metallic, roughness, F0);
        }
    }

    vec3 color = ambient + Lo;
    
    // HDR tonemapping (Reinhard)
    color = color / (color + vec3(1.0));
    
    // Gamma correction
    color = pow(color, vec3(1.0 / 2.2));
    
    float alpha = clamp(baseColor.a * fragEntityColor.a, 0.0, 1.0);
    float alpha_mode = material.mrac.w;
    float alpha_cutoff = material.mrac.z;
    if (alpha_mode < 0.5) {
        alpha = 1.0;
    } else if (alpha_mode < 1.5) {
        if (alpha < alpha_cutoff) discard;
        alpha = 1.0;
    }

    outColor = vec4(color, alpha);
}
