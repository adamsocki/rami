#version 450

// Inputs from vertex shader
layout(location = 0) in vec3 fragWorldPos;
layout(location = 1) in vec3 fragNormal;
layout(location = 2) in vec2 fragUV;
layout(location = 3) in vec3 fragColor;
layout(location = 4) in vec4 fragEntityColor;
layout(location = 5) in vec4 fragTangent;

// Output color
layout(location = 0) out vec4 outColor;

// PBR textures (set 0)
layout(set = 0, binding = 0) uniform sampler2D baseColorTex;
layout(set = 0, binding = 1) uniform sampler2D metallicRoughnessTex;
layout(set = 0, binding = 2) uniform sampler2D normalTex;
layout(set = 0, binding = 4) uniform sampler2D occlusionTex;
layout(set = 0, binding = 5) uniform sampler2D emissiveTex;
layout(set = 0, binding = 3) uniform MaterialParams {
    vec4 baseColorFactor;
    vec4 mrac; // metallicFactor, roughnessFactor, alphaCutoff, alphaMode
    vec4 emissive_occlusion; // emissiveRGB, occlusionStrength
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
    vec4 ibl_params; // x=ibl_intensity, y=ibl_diffuse_scale, z=ibl_specular_scale, w=emissive_multiplier
    ivec4 light_info;  // x = light_count
    Light lights[MAX_LIGHTS];
} lighting;

layout(set = 2, binding = 0) uniform samplerCube prefilteredEnvMap;
layout(set = 2, binding = 1) uniform samplerCube irradianceMap;
layout(set = 2, binding = 2) uniform sampler2D brdfLUT;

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

vec3 FresnelSchlickRoughness(float cosTheta, vec3 F0, float roughness) {
    return F0 + (max(vec3(1.0 - roughness), F0) - F0)
        * pow(clamp(1.0 - cosTheta, 0.0, 1.0), 5.0);
}

vec2 EnvBRDFApprox(float roughness, float NdotV) {
    vec4 c0 = vec4(-1.0, -0.0275, -0.572, 0.022);
    vec4 c1 = vec4(1.0, 0.0425, 1.04, -0.04);
    vec4 r = roughness * c0 + c1;
    float a004 = min(r.x * r.x, exp2(-9.28 * NdotV)) * r.x + r.y;
    return vec2(-1.04, 1.04) * a004 + r.zw;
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
    
    // Normal mapping (tangent space -> world space)
    vec3 N = normalize(fragNormal);
    vec3 T = normalize(fragTangent.xyz);
    T = normalize(T - N * dot(N, T));
    vec3 B = normalize(cross(N, T)) * fragTangent.w;
    vec3 normal_sample = texture(normalTex, fragUV).xyz * 2.0 - 1.0;
    N = normalize(mat3(T, B, N) * normal_sample);
    
    // View direction
    vec3 V = normalize(pc.cameraPos.xyz - fragWorldPos);
    
    // Calculate reflectance at normal incidence
    vec3 F0 = vec3(0.04); // Dielectric
    F0 = mix(F0, albedo, metallic);

    float NdotV = max(dot(N, V), 0.0);
    vec3 F = FresnelSchlickRoughness(NdotV, F0, roughness);
    vec3 kS = F;
    vec3 kD = (vec3(1.0) - kS) * (1.0 - metallic);

    vec3 ambient = lighting.ambient.rgb * lighting.ambient.a * albedo * kD;
    vec3 Lo = vec3(0.0);
    int light_count = lighting.light_info.x;
    for (int i = 0; i < light_count && i < MAX_LIGHTS; i++) {
        if (lighting.lights[i].params.w > 0.5) {
            Lo += CalculateLightContribution(lighting.lights[i], fragWorldPos, N, V,
                                             albedo, metallic, roughness, F0);
        }
    }

    vec3 R = reflect(-V, N);
    int env_mips = textureQueryLevels(prefilteredEnvMap);
    float max_mip = float(max(env_mips - 1, 0));
    vec3 prefiltered = textureLod(prefilteredEnvMap, R, roughness * max_mip).rgb;
    vec2 env_brdf = texture(brdfLUT, vec2(NdotV, roughness)).rg;
    float ibl_intensity = lighting.ibl_params.x;
    float ibl_diffuse = ibl_intensity * lighting.ibl_params.y;
    float ibl_specular = ibl_intensity * lighting.ibl_params.z;
    vec3 specular_ibl = prefiltered * (F * env_brdf.x + env_brdf.y) * ibl_specular;
    vec3 irradiance = texture(irradianceMap, N).rgb;
    vec3 diffuse_ibl = irradiance * albedo * kD * ibl_diffuse;

    float occlusion = texture(occlusionTex, fragUV).r;
    float occlusion_strength = material.emissive_occlusion.a;
    float ao = mix(1.0, occlusion, occlusion_strength);

    vec3 emissive = texture(emissiveTex, fragUV).rgb * material.emissive_occlusion.rgb;
    emissive *= lighting.ibl_params.w;

    vec3 indirect = (ambient + diffuse_ibl + specular_ibl) * ao;
    vec3 color = indirect + Lo + emissive;
    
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
