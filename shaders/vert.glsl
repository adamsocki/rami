#version 450

// Per-vertex attributes (binding 0)
layout(location = 0) in vec3 inPosition;
layout(location = 1) in vec3 inNormal;
layout(location = 2) in vec2 inUV;
layout(location = 3) in vec3 inColor;

// Per-instance attributes (binding 1)
layout(location = 4) in vec4 inModelCol0;
layout(location = 5) in vec4 inModelCol1;
layout(location = 6) in vec4 inModelCol2;
layout(location = 7) in vec4 inModelCol3;
layout(location = 8) in vec4 inInstanceColor;

// Push constants for view-projection matrix
layout(push_constant) uniform PushConstants {
    mat4 viewProj;
    vec4 cameraPos;
} pc;

// Outputs to fragment shader
layout(location = 0) out vec3 fragWorldPos;
layout(location = 1) out vec3 fragNormal;
layout(location = 2) out vec2 fragUV;
layout(location = 3) out vec3 fragColor;
layout(location = 4) out vec4 fragEntityColor;

void main() {
    // Reconstruct model matrix from instance attributes
    mat4 model = mat4(inModelCol0, inModelCol1, inModelCol2, inModelCol3);
    
    // Transform position
    vec4 worldPos = model * vec4(inPosition, 1.0);
    gl_Position = pc.viewProj * worldPos;
    
    // Pass through world position (for lighting calculations)
    fragWorldPos = worldPos.xyz;
    
    // Transform normal by model matrix (simplified - should use normal matrix)
    mat3 normalMatrix = mat3(model);
    fragNormal = normalize(normalMatrix * inNormal);
    
    // Pass through UV coordinates
    fragUV = inUV;
    
    // Pass through vertex color
    fragColor = inColor;
    
    // Pass through instance color for tinting
    fragEntityColor = inInstanceColor;
}
