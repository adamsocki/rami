#define GL_SILENCE_DEPRECATION
#include "debug_render.h"
#include "editor_state.h"
#include "../vulkan.h"
#include "../math_util.h"
#include "../log.h"
#include <stdlib.h>
#include <string.h>
#include <math.h>

// Global debug renderer
struct DebugRenderer g_debug_renderer;

// Push constant structure for debug lines (matches shader)
struct DebugPushConstants {
    mat4 view_proj;
};

// Helper to find memory type
static uint32_t find_debug_memory_type(VkPhysicalDevice physical_device, uint32_t type_filter, VkMemoryPropertyFlags properties) {
    VkPhysicalDeviceMemoryProperties mem_properties;
    vkGetPhysicalDeviceMemoryProperties(physical_device, &mem_properties);

    for (uint32_t i = 0; i < mem_properties.memoryTypeCount; i++) {
        if ((type_filter & (1 << i)) && (mem_properties.memoryTypes[i].propertyFlags & properties) == properties) {
            return i;
        }
    }
    return 0;
}

// Read shader file
static uint32_t* read_shader_file(const char* filename, size_t* size_out) {
    FILE* file = fopen(filename, "rb");
    if (!file) {
        LOG_ERROR("Failed to open shader file: %s\n", filename);
        return NULL;
    }

    fseek(file, 0, SEEK_END);
    size_t size = (size_t)ftell(file);
    fseek(file, 0, SEEK_SET);

    uint32_t* buffer = (uint32_t*)malloc(size);
    if (!buffer) {
        fclose(file);
        return NULL;
    }

    fread(buffer, 1, size, file);
    fclose(file);

    *size_out = size;
    return buffer;
}

static uint32_t* read_shader_file_quiet(const char* filename, size_t* size_out) {
    FILE* file = fopen(filename, "rb");
    if (!file) {
        return NULL;
    }

    fseek(file, 0, SEEK_END);
    size_t size = (size_t)ftell(file);
    fseek(file, 0, SEEK_SET);

    uint32_t* buffer = (uint32_t*)malloc(size);
    if (!buffer) {
        fclose(file);
        return NULL;
    }

    fread(buffer, 1, size, file);
    fclose(file);

    *size_out = size;
    return buffer;
}

static VkShaderModule create_shader_module(VkDevice device, const uint32_t* code, size_t size) {
    VkShaderModuleCreateInfo create_info = {};
    create_info.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
    create_info.codeSize = size;
    create_info.pCode = code;

    VkShaderModule module;
    if (vkCreateShaderModule(device, &create_info, NULL, &module) != VK_SUCCESS) {
        LOG_ERROR("Failed to create shader module\n");
        return VK_NULL_HANDLE;
    }
    return module;
}

void InitDebugRenderer(VkDevice device, VkPhysicalDevice physical_device,
                       VkRenderPass render_pass, VkDescriptorSetLayout global_layout) {
    memset(&g_debug_renderer, 0, sizeof(struct DebugRenderer));

    // Allocate CPU-side vertex storage
    g_debug_renderer.vertex_capacity = MAX_DEBUG_VERTICES;
    g_debug_renderer.vertices = (struct DebugLineVertex*)malloc(
        g_debug_renderer.vertex_capacity * sizeof(struct DebugLineVertex));
    if (!g_debug_renderer.vertices) {
        LOG_ERROR("Failed to allocate debug vertices\n");
        return;
    }
    g_debug_renderer.vertex_count = 0;

    // Create vertex buffer (host visible for simplicity)
    VkDeviceSize buffer_size = g_debug_renderer.vertex_capacity * sizeof(struct DebugLineVertex);

    VkBufferCreateInfo buffer_info = {};
    buffer_info.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
    buffer_info.size = buffer_size;
    buffer_info.usage = VK_BUFFER_USAGE_VERTEX_BUFFER_BIT;
    buffer_info.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

    if (vkCreateBuffer(device, &buffer_info, NULL, &g_debug_renderer.vertex_buffer) != VK_SUCCESS) {
        LOG_ERROR("Failed to create debug vertex buffer\n");
        return;
    }

    VkMemoryRequirements mem_requirements;
    vkGetBufferMemoryRequirements(device, g_debug_renderer.vertex_buffer, &mem_requirements);

    VkMemoryAllocateInfo alloc_info = {};
    alloc_info.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    alloc_info.allocationSize = mem_requirements.size;
    alloc_info.memoryTypeIndex = find_debug_memory_type(physical_device, mem_requirements.memoryTypeBits,
        VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);

    if (vkAllocateMemory(device, &alloc_info, NULL, &g_debug_renderer.vertex_buffer_memory) != VK_SUCCESS) {
        LOG_ERROR("Failed to allocate debug vertex buffer memory\n");
        return;
    }

    vkBindBufferMemory(device, g_debug_renderer.vertex_buffer, g_debug_renderer.vertex_buffer_memory, 0);

    // Create pipeline layout with push constants
    VkPushConstantRange push_constant_range = {};
    push_constant_range.stageFlags = VK_SHADER_STAGE_VERTEX_BIT;
    push_constant_range.offset = 0;
    push_constant_range.size = sizeof(struct DebugPushConstants);

    VkPipelineLayoutCreateInfo pipeline_layout_info = {};
    pipeline_layout_info.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
    pipeline_layout_info.setLayoutCount = 0;
    pipeline_layout_info.pSetLayouts = NULL;
    pipeline_layout_info.pushConstantRangeCount = 1;
    pipeline_layout_info.pPushConstantRanges = &push_constant_range;

    if (vkCreatePipelineLayout(device, &pipeline_layout_info, NULL, &g_debug_renderer.pipeline_layout) != VK_SUCCESS) {
        LOG_ERROR("Failed to create debug pipeline layout\n");
        return;
    }

    // Load shaders
    size_t vert_size, frag_size;
    uint32_t* vert_code = read_shader_file_quiet("shaders/debug_line.vert.spv", &vert_size);
    if (!vert_code) {
        vert_code = read_shader_file("../shaders/debug_line.vert.spv", &vert_size);
    }
    uint32_t* frag_code = read_shader_file_quiet("shaders/debug_line.frag.spv", &frag_size);
    if (!frag_code) {
        frag_code = read_shader_file("../shaders/debug_line.frag.spv", &frag_size);
    }

    if (!vert_code || !frag_code) {
        LOG_ERROR("Failed to load debug shaders - debug rendering disabled\n");
        free(vert_code);
        free(frag_code);
        // Continue without pipeline - debug rendering will be no-op
        g_debug_renderer.initialized = 0;
        return;
    }

    VkShaderModule vert_module = create_shader_module(device, vert_code, vert_size);
    VkShaderModule frag_module = create_shader_module(device, frag_code, frag_size);
    free(vert_code);
    free(frag_code);

    if (vert_module == VK_NULL_HANDLE || frag_module == VK_NULL_HANDLE) {
        LOG_ERROR("Failed to create debug shader modules\n");
        if (vert_module) vkDestroyShaderModule(device, vert_module, NULL);
        if (frag_module) vkDestroyShaderModule(device, frag_module, NULL);
        return;
    }

    // Shader stages
    VkPipelineShaderStageCreateInfo shader_stages[2] = {};
    shader_stages[0].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    shader_stages[0].stage = VK_SHADER_STAGE_VERTEX_BIT;
    shader_stages[0].module = vert_module;
    shader_stages[0].pName = "main";
    shader_stages[1].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    shader_stages[1].stage = VK_SHADER_STAGE_FRAGMENT_BIT;
    shader_stages[1].module = frag_module;
    shader_stages[1].pName = "main";

    // Vertex input
    VkVertexInputBindingDescription binding_desc = {};
    binding_desc.binding = 0;
    binding_desc.stride = sizeof(struct DebugLineVertex);
    binding_desc.inputRate = VK_VERTEX_INPUT_RATE_VERTEX;

    VkVertexInputAttributeDescription attr_descs[2] = {};
    attr_descs[0].binding = 0;
    attr_descs[0].location = 0;
    attr_descs[0].format = VK_FORMAT_R32G32B32_SFLOAT;
    attr_descs[0].offset = offsetof(struct DebugLineVertex, position);
    attr_descs[1].binding = 0;
    attr_descs[1].location = 1;
    attr_descs[1].format = VK_FORMAT_R32G32B32_SFLOAT;
    attr_descs[1].offset = offsetof(struct DebugLineVertex, color);

    VkPipelineVertexInputStateCreateInfo vertex_input_info = {};
    vertex_input_info.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;
    vertex_input_info.vertexBindingDescriptionCount = 1;
    vertex_input_info.pVertexBindingDescriptions = &binding_desc;
    vertex_input_info.vertexAttributeDescriptionCount = 2;
    vertex_input_info.pVertexAttributeDescriptions = attr_descs;

    // Input assembly - LINE_LIST for lines
    VkPipelineInputAssemblyStateCreateInfo input_assembly = {};
    input_assembly.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
    input_assembly.topology = VK_PRIMITIVE_TOPOLOGY_LINE_LIST;
    input_assembly.primitiveRestartEnable = VK_FALSE;

    // Viewport and scissor (dynamic)
    VkPipelineViewportStateCreateInfo viewport_state = {};
    viewport_state.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
    viewport_state.viewportCount = 1;
    viewport_state.scissorCount = 1;

    // Rasterizer
    VkPipelineRasterizationStateCreateInfo rasterizer = {};
    rasterizer.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
    rasterizer.depthClampEnable = VK_FALSE;
    rasterizer.rasterizerDiscardEnable = VK_FALSE;
    rasterizer.polygonMode = VK_POLYGON_MODE_FILL;
    rasterizer.lineWidth = 1.0f;
    rasterizer.cullMode = VK_CULL_MODE_NONE;
    rasterizer.frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE;
    rasterizer.depthBiasEnable = VK_FALSE;

    // Multisampling
    VkPipelineMultisampleStateCreateInfo multisampling = {};
    multisampling.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
    multisampling.sampleShadingEnable = VK_FALSE;
    multisampling.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;

    // Depth stencil - test but don't write
    VkPipelineDepthStencilStateCreateInfo depth_stencil = {};
    depth_stencil.sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO;
    depth_stencil.depthTestEnable = VK_TRUE;
    depth_stencil.depthWriteEnable = VK_FALSE;  // Don't write to depth buffer
    depth_stencil.depthCompareOp = VK_COMPARE_OP_LESS_OR_EQUAL;
    depth_stencil.depthBoundsTestEnable = VK_FALSE;
    depth_stencil.stencilTestEnable = VK_FALSE;

    // Color blending - alpha blend for semi-transparent lines
    VkPipelineColorBlendAttachmentState color_blend_attachment = {};
    color_blend_attachment.colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT |
                                            VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;
    color_blend_attachment.blendEnable = VK_TRUE;
    color_blend_attachment.srcColorBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA;
    color_blend_attachment.dstColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
    color_blend_attachment.colorBlendOp = VK_BLEND_OP_ADD;
    color_blend_attachment.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE;
    color_blend_attachment.dstAlphaBlendFactor = VK_BLEND_FACTOR_ZERO;
    color_blend_attachment.alphaBlendOp = VK_BLEND_OP_ADD;

    VkPipelineColorBlendStateCreateInfo color_blending = {};
    color_blending.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
    color_blending.logicOpEnable = VK_FALSE;
    color_blending.attachmentCount = 1;
    color_blending.pAttachments = &color_blend_attachment;

    // Dynamic state
    VkDynamicState dynamic_states[] = {VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR};
    VkPipelineDynamicStateCreateInfo dynamic_state = {};
    dynamic_state.sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO;
    dynamic_state.dynamicStateCount = 2;
    dynamic_state.pDynamicStates = dynamic_states;

    // Create pipeline
    VkGraphicsPipelineCreateInfo pipeline_info = {};
    pipeline_info.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
    pipeline_info.stageCount = 2;
    pipeline_info.pStages = shader_stages;
    pipeline_info.pVertexInputState = &vertex_input_info;
    pipeline_info.pInputAssemblyState = &input_assembly;
    pipeline_info.pViewportState = &viewport_state;
    pipeline_info.pRasterizationState = &rasterizer;
    pipeline_info.pMultisampleState = &multisampling;
    pipeline_info.pDepthStencilState = &depth_stencil;
    pipeline_info.pColorBlendState = &color_blending;
    pipeline_info.pDynamicState = &dynamic_state;
    pipeline_info.layout = g_debug_renderer.pipeline_layout;
    pipeline_info.renderPass = render_pass;
    pipeline_info.subpass = 0;

    if (vkCreateGraphicsPipelines(device, VK_NULL_HANDLE, 1, &pipeline_info, NULL, &g_debug_renderer.pipeline) != VK_SUCCESS) {
        LOG_ERROR("Failed to create debug graphics pipeline\n");
        vkDestroyShaderModule(device, vert_module, NULL);
        vkDestroyShaderModule(device, frag_module, NULL);
        return;
    }

    vkDestroyShaderModule(device, vert_module, NULL);
    vkDestroyShaderModule(device, frag_module, NULL);

    g_debug_renderer.initialized = 1;
    LOG_SYSTEM("Debug renderer initialized\n");
}

void CleanupDebugRenderer(VkDevice device) {
    if (!g_debug_renderer.initialized && !g_debug_renderer.vertices) return;

    if (g_debug_renderer.pipeline != VK_NULL_HANDLE) {
        vkDestroyPipeline(device, g_debug_renderer.pipeline, NULL);
    }
    if (g_debug_renderer.pipeline_layout != VK_NULL_HANDLE) {
        vkDestroyPipelineLayout(device, g_debug_renderer.pipeline_layout, NULL);
    }
    if (g_debug_renderer.vertex_buffer != VK_NULL_HANDLE) {
        vkDestroyBuffer(device, g_debug_renderer.vertex_buffer, NULL);
    }
    if (g_debug_renderer.vertex_buffer_memory != VK_NULL_HANDLE) {
        vkFreeMemory(device, g_debug_renderer.vertex_buffer_memory, NULL);
    }
    if (g_debug_renderer.vertices) {
        free(g_debug_renderer.vertices);
    }

    memset(&g_debug_renderer, 0, sizeof(struct DebugRenderer));
    LOG_SYSTEM("Debug renderer cleaned up\n");
}

void BeginDebugFrame(void) {
    g_debug_renderer.vertex_count = 0;
}

void EndDebugFrame(void) {
    // Nothing to do - data is uploaded in RenderDebugLines
}

void AddDebugLine(const float* start, const float* end, const float* color) {
    if (g_debug_renderer.vertex_count + 2 > g_debug_renderer.vertex_capacity) {
        return;  // Buffer full
    }

    struct DebugLineVertex* v1 = &g_debug_renderer.vertices[g_debug_renderer.vertex_count++];
    struct DebugLineVertex* v2 = &g_debug_renderer.vertices[g_debug_renderer.vertex_count++];

    v1->position[0] = start[0];
    v1->position[1] = start[1];
    v1->position[2] = start[2];
    v1->color[0] = color[0];
    v1->color[1] = color[1];
    v1->color[2] = color[2];

    v2->position[0] = end[0];
    v2->position[1] = end[1];
    v2->position[2] = end[2];
    v2->color[0] = color[0];
    v2->color[1] = color[1];
    v2->color[2] = color[2];
}

void AddDebugLineRGB(float x1, float y1, float z1, float x2, float y2, float z2,
                     float r, float g, float b) {
    float start[3] = {x1, y1, z1};
    float end[3] = {x2, y2, z2};
    float color[3] = {r, g, b};
    AddDebugLine(start, end, color);
}

void AddDebugGrid(float size, float spacing) {
    float half_size = size / 2.0f;
    float gray[3] = {0.3f, 0.3f, 0.3f};
    float axis_color_x[3] = {0.5f, 0.2f, 0.2f};  // Darker red for X axis line
    float axis_color_z[3] = {0.2f, 0.2f, 0.5f};  // Darker blue for Z axis line

    // Grid lines parallel to X axis (vary Z)
    for (float z = -half_size; z <= half_size; z += spacing) {
        const float* color = (fabsf(z) < 0.01f) ? axis_color_x : gray;
        AddDebugLineRGB(-half_size, 0, z, half_size, 0, z, color[0], color[1], color[2]);
    }

    // Grid lines parallel to Z axis (vary X)
    for (float x = -half_size; x <= half_size; x += spacing) {
        const float* color = (fabsf(x) < 0.01f) ? axis_color_z : gray;
        AddDebugLineRGB(x, 0, -half_size, x, 0, half_size, color[0], color[1], color[2]);
    }
}

void AddDebugAxes(const float* position, float length) {
    float x = position[0];
    float y = position[1];
    float z = position[2];

    // X axis - red
    AddDebugLineRGB(x, y, z, x + length, y, z, 1.0f, 0.0f, 0.0f);
    // Y axis - green
    AddDebugLineRGB(x, y, z, x, y + length, z, 0.0f, 1.0f, 0.0f);
    // Z axis - blue
    AddDebugLineRGB(x, y, z, x, y, z + length, 0.0f, 0.0f, 1.0f);
}

void AddDebugAxesRotated(const float* position, const float* euler_radians, float length) {
    mat4 rot_matrix;
    Mat4Identity(rot_matrix);
    Mat4RotateZ(rot_matrix, euler_radians[2]);
    Mat4RotateY(rot_matrix, euler_radians[1]);
    Mat4RotateX(rot_matrix, euler_radians[0]);

    float x_axis[3] = {length, 0.0f, 0.0f};
    float y_axis[3] = {0.0f, length, 0.0f};
    float z_axis[3] = {0.0f, 0.0f, length};

    float x_rotated[3], y_rotated[3], z_rotated[3];

    // Manually transform vectors by rotation matrix (top 3x3 part)
    x_rotated[0] = rot_matrix[0] * x_axis[0] + rot_matrix[4] * x_axis[1] + rot_matrix[8] * x_axis[2];
    x_rotated[1] = rot_matrix[1] * x_axis[0] + rot_matrix[5] * x_axis[1] + rot_matrix[9] * x_axis[2];
    x_rotated[2] = rot_matrix[2] * x_axis[0] + rot_matrix[6] * x_axis[1] + rot_matrix[10] * x_axis[2];

    y_rotated[0] = rot_matrix[0] * y_axis[0] + rot_matrix[4] * y_axis[1] + rot_matrix[8] * y_axis[2];
    y_rotated[1] = rot_matrix[1] * y_axis[0] + rot_matrix[5] * y_axis[1] + rot_matrix[9] * y_axis[2];
    y_rotated[2] = rot_matrix[2] * y_axis[0] + rot_matrix[6] * y_axis[1] + rot_matrix[10] * y_axis[2];

    z_rotated[0] = rot_matrix[0] * z_axis[0] + rot_matrix[4] * z_axis[1] + rot_matrix[8] * z_axis[2];
    z_rotated[1] = rot_matrix[1] * z_axis[0] + rot_matrix[5] * z_axis[1] + rot_matrix[9] * z_axis[2];
    z_rotated[2] = rot_matrix[2] * z_axis[0] + rot_matrix[6] * z_axis[1] + rot_matrix[10] * z_axis[2];


    float end_x[3], end_y[3], end_z[3];
    Vec3Add(position, x_rotated, end_x);
    Vec3Add(position, y_rotated, end_y);
    Vec3Add(position, z_rotated, end_z);

    // X axis - red
    AddDebugLineRGB(position[0], position[1], position[2], end_x[0], end_x[1], end_x[2], 1.0f, 0.0f, 0.0f);
    // Y axis - green
    AddDebugLineRGB(position[0], position[1], position[2], end_y[0], end_y[1], end_y[2], 0.0f, 1.0f, 0.0f);
    // Z axis - blue
    AddDebugLineRGB(position[0], position[1], position[2], end_z[0], end_z[1], end_z[2], 0.0f, 0.0f, 1.0f);
}

void AddDebugBox(const float* center, const float* half_extents, const float* color) {
    float cx = center[0], cy = center[1], cz = center[2];
    float hx = half_extents[0], hy = half_extents[1], hz = half_extents[2];

    // Bottom face
    AddDebugLineRGB(cx - hx, cy - hy, cz - hz, cx + hx, cy - hy, cz - hz, color[0], color[1], color[2]);
    AddDebugLineRGB(cx + hx, cy - hy, cz - hz, cx + hx, cy - hy, cz + hz, color[0], color[1], color[2]);
    AddDebugLineRGB(cx + hx, cy - hy, cz + hz, cx - hx, cy - hy, cz + hz, color[0], color[1], color[2]);
    AddDebugLineRGB(cx - hx, cy - hy, cz + hz, cx - hx, cy - hy, cz - hz, color[0], color[1], color[2]);

    // Top face
    AddDebugLineRGB(cx - hx, cy + hy, cz - hz, cx + hx, cy + hy, cz - hz, color[0], color[1], color[2]);
    AddDebugLineRGB(cx + hx, cy + hy, cz - hz, cx + hx, cy + hy, cz + hz, color[0], color[1], color[2]);
    AddDebugLineRGB(cx + hx, cy + hy, cz + hz, cx - hx, cy + hy, cz + hz, color[0], color[1], color[2]);
    AddDebugLineRGB(cx - hx, cy + hy, cz + hz, cx - hx, cy + hy, cz - hz, color[0], color[1], color[2]);

    // Vertical edges
    AddDebugLineRGB(cx - hx, cy - hy, cz - hz, cx - hx, cy + hy, cz - hz, color[0], color[1], color[2]);
    AddDebugLineRGB(cx + hx, cy - hy, cz - hz, cx + hx, cy + hy, cz - hz, color[0], color[1], color[2]);
    AddDebugLineRGB(cx + hx, cy - hy, cz + hz, cx + hx, cy + hy, cz + hz, color[0], color[1], color[2]);
    AddDebugLineRGB(cx - hx, cy - hy, cz + hz, cx - hx, cy + hy, cz + hz, color[0], color[1], color[2]);
}

void AddDebugSphere(const float* center, float radius, const float* color, int segments) {
    // Simplified sphere - draw 3 circles (XY, XZ, YZ planes)
    float cx = center[0], cy = center[1], cz = center[2];
    float step = 2.0f * 3.14159f / (float)segments;

    // XY plane circle (Z = 0)
    for (int i = 0; i < segments; i++) {
        float a1 = (float)i * step;
        float a2 = (float)(i + 1) * step;
        AddDebugLineRGB(cx + radius * cosf(a1), cy + radius * sinf(a1), cz,
                        cx + radius * cosf(a2), cy + radius * sinf(a2), cz,
                        color[0], color[1], color[2]);
    }

    // XZ plane circle (Y = 0)
    for (int i = 0; i < segments; i++) {
        float a1 = (float)i * step;
        float a2 = (float)(i + 1) * step;
        AddDebugLineRGB(cx + radius * cosf(a1), cy, cz + radius * sinf(a1),
                        cx + radius * cosf(a2), cy, cz + radius * sinf(a2),
                        color[0], color[1], color[2]);
    }

    // YZ plane circle (X = 0)
    for (int i = 0; i < segments; i++) {
        float a1 = (float)i * step;
        float a2 = (float)(i + 1) * step;
        AddDebugLineRGB(cx, cy + radius * cosf(a1), cz + radius * sinf(a1),
                        cx, cy + radius * cosf(a2), cz + radius * sinf(a2),
                        color[0], color[1], color[2]);
    }
}

// Helper to transform a point by a 4x4 matrix with perspective divide
static void TransformPoint(const mat4 m, const float* in, float* out) {
    float w = m[3] * in[0] + m[7] * in[1] + m[11] * in[2] + m[15];
    out[0] = (m[0] * in[0] + m[4] * in[1] + m[8]  * in[2] + m[12]) / w;
    out[1] = (m[1] * in[0] + m[5] * in[1] + m[9]  * in[2] + m[13]) / w;
    out[2] = (m[2] * in[0] + m[6] * in[1] + m[10] * in[2] + m[14]) / w;
}

void AddDebugFrustum(const float* view_matrix, const float* proj_matrix, const float* color) {
    // Calculate view-projection matrix
    mat4 vp, inv_vp;
    Mat4Multiply(proj_matrix, view_matrix, vp);

    // Invert the view-projection matrix
    if (!Mat4Inverse(vp, inv_vp)) {
        return;  // Singular matrix, can't draw frustum
    }

    // Define the 8 corners of the NDC cube (-1 to 1 for x, y, z)
    // Near plane (z = -1 in NDC for Vulkan)
    float ndc_corners[8][3] = {
        {-1, -1, 0},  // Near bottom-left
        { 1, -1, 0},  // Near bottom-right
        { 1,  1, 0},  // Near top-right
        {-1,  1, 0},  // Near top-left
        {-1, -1, 1},  // Far bottom-left
        { 1, -1, 1},  // Far bottom-right
        { 1,  1, 1},  // Far top-right
        {-1,  1, 1},  // Far top-left
    };

    // Transform corners from NDC to world space
    float world_corners[8][3];
    for (int i = 0; i < 8; i++) {
        TransformPoint(inv_vp, ndc_corners[i], world_corners[i]);
    }

    // Draw near plane rectangle
    AddDebugLine(world_corners[0], world_corners[1], color);
    AddDebugLine(world_corners[1], world_corners[2], color);
    AddDebugLine(world_corners[2], world_corners[3], color);
    AddDebugLine(world_corners[3], world_corners[0], color);

    // Draw far plane rectangle
    AddDebugLine(world_corners[4], world_corners[5], color);
    AddDebugLine(world_corners[5], world_corners[6], color);
    AddDebugLine(world_corners[6], world_corners[7], color);
    AddDebugLine(world_corners[7], world_corners[4], color);

    // Draw edges connecting near and far planes
    AddDebugLine(world_corners[0], world_corners[4], color);
    AddDebugLine(world_corners[1], world_corners[5], color);
    AddDebugLine(world_corners[2], world_corners[6], color);
    AddDebugLine(world_corners[3], world_corners[7], color);

    // Calculate camera position from inverse view matrix
    // Camera position is the negated translation column of the inverse view matrix
    mat4 inv_view;
    if (Mat4Inverse(view_matrix, inv_view)) {
        float cam_pos[3] = {inv_view[12], inv_view[13], inv_view[14]};

        // Draw camera body (small wireframe box)
        float cam_half_extents[3] = {0.3f, 0.2f, 0.4f};
        float cam_color[3] = {color[0] * 0.8f, color[1] * 0.8f, color[2] * 0.8f};
        AddDebugBox(cam_pos, cam_half_extents, cam_color);

        // Draw small axes at camera position to show orientation
        AddDebugAxes(cam_pos, 0.5f);

        // Draw lines from camera position to near plane corners (camera "cone")
        float cone_color[3] = {color[0] * 0.6f, color[1] * 0.6f, color[2] * 0.6f};
        AddDebugLine(cam_pos, world_corners[0], cone_color);
        AddDebugLine(cam_pos, world_corners[1], cone_color);
        AddDebugLine(cam_pos, world_corners[2], cone_color);
        AddDebugLine(cam_pos, world_corners[3], cone_color);
    }
}

void AddEntityOriginMarker(struct LEEntity* entity, struct TransformComponent* transform, float marker_size) {
    if (!entity || !transform) return;
    AddDebugAxesRotated(transform->position, transform->rotation, marker_size);
}

void AddAllEntityOriginMarkers(struct LevelData* level, struct LEEntityHandle selected_entity_handle, float marker_size) {
    if (!level) return;

    for (int i = 0; i < MAX_LE_ENTITIES; i++) {
        struct LEEntity* entity = &level->entity_table.entities[i];
        if (entity->id == 0) continue;

        struct LEEntityHandle handle = MakeLEEntityHandle(entity->index, entity->generation);
        int is_selected = (handle.index == selected_entity_handle.index && handle.generation == selected_entity_handle.generation);

        // Draw if global toggle is on OR if this specific entity is selected
        if (g_debug_render.show_entity_markers || is_selected) {
            struct TransformComponent* transform = GetLETransform(&level->entity_table, &level->components, handle);
            if (transform) {
                AddEntityOriginMarker(entity, transform, marker_size);
            }
        }
    }
}

void RenderDebugLines(VkCommandBuffer cmd, const float* view_proj_matrix) {
    if (!g_debug_renderer.initialized || g_debug_renderer.vertex_count == 0) {
        return;
    }

    // Upload vertex data
    struct VulkanContext* vk = GetVulkanContext();
    if (!vk) return;

    void* data;
    vkMapMemory(vk->device, g_debug_renderer.vertex_buffer_memory, 0,
                g_debug_renderer.vertex_count * sizeof(struct DebugLineVertex), 0, &data);
    memcpy(data, g_debug_renderer.vertices, g_debug_renderer.vertex_count * sizeof(struct DebugLineVertex));
    vkUnmapMemory(vk->device, g_debug_renderer.vertex_buffer_memory);

    // Bind pipeline
    vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, g_debug_renderer.pipeline);

    // Set viewport and scissor
    VkViewport viewport = {};
    viewport.x = 0.0f;
    viewport.y = 0.0f;
    viewport.width = (float)vk->swapchain_extent.width;
    viewport.height = (float)vk->swapchain_extent.height;
    viewport.minDepth = 0.0f;
    viewport.maxDepth = 1.0f;
    vkCmdSetViewport(cmd, 0, 1, &viewport);

    VkRect2D scissor = {};
    scissor.offset.x = 0;
    scissor.offset.y = 0;
    scissor.extent = vk->swapchain_extent;
    vkCmdSetScissor(cmd, 0, 1, &scissor);

    // Push view-projection matrix
    vkCmdPushConstants(cmd, g_debug_renderer.pipeline_layout, VK_SHADER_STAGE_VERTEX_BIT,
                       0, sizeof(mat4), view_proj_matrix);

    // Bind vertex buffer and draw
    VkBuffer buffers[] = {g_debug_renderer.vertex_buffer};
    VkDeviceSize offsets[] = {0};
    vkCmdBindVertexBuffers(cmd, 0, 1, buffers, offsets);
    vkCmdDraw(cmd, g_debug_renderer.vertex_count, 1, 0, 0);
}

int IsDebugRendererInitialized(void) {
    return g_debug_renderer.initialized;
}
