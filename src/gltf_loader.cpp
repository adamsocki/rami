#define CGLTF_IMPLEMENTATION
#include "../external/cgltf.h"

#define STB_IMAGE_IMPLEMENTATION
#include "../external/stb_image.h"

#include "gltf_loader.h"
#include "vulkan.h"
#include "log.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

// Helper to get directory from filepath
static void get_directory(const char* filepath, char* dir, size_t dir_size) {
    const char* last_slash = strrchr(filepath, '/');
    const char* last_backslash = strrchr(filepath, '\\');
    const char* last_sep = last_slash > last_backslash ? last_slash : last_backslash;
    
    if (last_sep) {
        size_t len = (size_t)(last_sep - filepath + 1);
        if (len >= dir_size) len = dir_size - 1;
        strncpy(dir, filepath, len);
        dir[len] = '\0';
    } else {
        dir[0] = '\0';
    }
}

static float vec3_dot(const float* a, const float* b) {
    return a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
}

static void vec3_cross(const float* a, const float* b, float* out) {
    out[0] = a[1] * b[2] - a[2] * b[1];
    out[1] = a[2] * b[0] - a[0] * b[2];
    out[2] = a[0] * b[1] - a[1] * b[0];
}

static float vec3_length(const float* v) {
    return sqrtf(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
}

static void vec3_normalize(float* v) {
    float len = vec3_length(v);
    if (len > 0.000001f) {
        float inv = 1.0f / len;
        v[0] *= inv;
        v[1] *= inv;
        v[2] *= inv;
    }
}

static void set_default_tangent(const float normal[3], float tangent[4]) {
    if (vec3_length(normal) < 0.000001f) {
        tangent[0] = 1.0f;
        tangent[1] = 0.0f;
        tangent[2] = 0.0f;
        tangent[3] = 1.0f;
        return;
    }

    float axis[3] = {1.0f, 0.0f, 0.0f};
    if (fabsf(normal[0]) > 0.9f) {
        axis[0] = 0.0f;
        axis[1] = 1.0f;
        axis[2] = 0.0f;
    }

    float t[3];
    vec3_cross(axis, normal, t);
    vec3_normalize(t);

    tangent[0] = t[0];
    tangent[1] = t[1];
    tangent[2] = t[2];
    tangent[3] = 1.0f;
}

static void normalize_tangent(const float normal[3], float tangent[4]) {
    float n[3] = {normal[0], normal[1], normal[2]};
    float t[3] = {tangent[0], tangent[1], tangent[2]};

    if (vec3_length(n) < 0.000001f || vec3_length(t) < 0.000001f) {
        set_default_tangent(normal, tangent);
        return;
    }

    float dot_nt = vec3_dot(n, t);
    t[0] -= n[0] * dot_nt;
    t[1] -= n[1] * dot_nt;
    t[2] -= n[2] * dot_nt;
    vec3_normalize(t);

    tangent[0] = t[0];
    tangent[1] = t[1];
    tangent[2] = t[2];
    if (fabsf(tangent[3]) < 0.5f) {
        tangent[3] = 1.0f;
    }
}

static void compute_tangents(struct Vertex* vertices, uint32_t vertex_count,
                             const uint32_t* indices, uint32_t index_count) {
    if (!vertices || !indices || vertex_count == 0 || index_count < 3) {
        return;
    }

    float* tan1 = (float*)malloc(vertex_count * 3 * sizeof(float));
    float* tan2 = (float*)malloc(vertex_count * 3 * sizeof(float));
    if (!tan1 || !tan2) {
        if (tan1) free(tan1);
        if (tan2) free(tan2);
        return;
    }
    memset(tan1, 0, vertex_count * 3 * sizeof(float));
    memset(tan2, 0, vertex_count * 3 * sizeof(float));

    for (uint32_t i = 0; i + 2 < index_count; i += 3) {
        uint32_t i0 = indices[i];
        uint32_t i1 = indices[i + 1];
        uint32_t i2 = indices[i + 2];
        if (i0 >= vertex_count || i1 >= vertex_count || i2 >= vertex_count) {
            continue;
        }

        const float* p0 = vertices[i0].position;
        const float* p1 = vertices[i1].position;
        const float* p2 = vertices[i2].position;

        float e1[3] = {p1[0] - p0[0], p1[1] - p0[1], p1[2] - p0[2]};
        float e2[3] = {p2[0] - p0[0], p2[1] - p0[1], p2[2] - p0[2]};

        float du1 = vertices[i1].uv[0] - vertices[i0].uv[0];
        float dv1 = vertices[i1].uv[1] - vertices[i0].uv[1];
        float du2 = vertices[i2].uv[0] - vertices[i0].uv[0];
        float dv2 = vertices[i2].uv[1] - vertices[i0].uv[1];

        float denom = du1 * dv2 - dv1 * du2;
        if (fabsf(denom) < 0.000001f) {
            continue;
        }
        float inv = 1.0f / denom;

        float tangent[3] = {
            (e1[0] * dv2 - e2[0] * dv1) * inv,
            (e1[1] * dv2 - e2[1] * dv1) * inv,
            (e1[2] * dv2 - e2[2] * dv1) * inv
        };
        float bitangent[3] = {
            (e2[0] * du1 - e1[0] * du2) * inv,
            (e2[1] * du1 - e1[1] * du2) * inv,
            (e2[2] * du1 - e1[2] * du2) * inv
        };

        tan1[i0 * 3 + 0] += tangent[0];
        tan1[i0 * 3 + 1] += tangent[1];
        tan1[i0 * 3 + 2] += tangent[2];
        tan1[i1 * 3 + 0] += tangent[0];
        tan1[i1 * 3 + 1] += tangent[1];
        tan1[i1 * 3 + 2] += tangent[2];
        tan1[i2 * 3 + 0] += tangent[0];
        tan1[i2 * 3 + 1] += tangent[1];
        tan1[i2 * 3 + 2] += tangent[2];

        tan2[i0 * 3 + 0] += bitangent[0];
        tan2[i0 * 3 + 1] += bitangent[1];
        tan2[i0 * 3 + 2] += bitangent[2];
        tan2[i1 * 3 + 0] += bitangent[0];
        tan2[i1 * 3 + 1] += bitangent[1];
        tan2[i1 * 3 + 2] += bitangent[2];
        tan2[i2 * 3 + 0] += bitangent[0];
        tan2[i2 * 3 + 1] += bitangent[1];
        tan2[i2 * 3 + 2] += bitangent[2];
    }

    for (uint32_t v = 0; v < vertex_count; v++) {
        float n[3] = {vertices[v].normal[0], vertices[v].normal[1], vertices[v].normal[2]};
        float t[3] = {tan1[v * 3 + 0], tan1[v * 3 + 1], tan1[v * 3 + 2]};
        float b[3] = {tan2[v * 3 + 0], tan2[v * 3 + 1], tan2[v * 3 + 2]};

        if (vec3_length(t) < 0.000001f || vec3_length(n) < 0.000001f) {
            set_default_tangent(n, vertices[v].tangent);
            continue;
        }

        float dot_nt = vec3_dot(n, t);
        t[0] -= n[0] * dot_nt;
        t[1] -= n[1] * dot_nt;
        t[2] -= n[2] * dot_nt;
        vec3_normalize(t);

        float cross_nt[3];
        vec3_cross(n, t, cross_nt);
        float handedness = 1.0f;
        if (vec3_length(b) > 0.000001f) {
            handedness = (vec3_dot(cross_nt, b) < 0.0f) ? -1.0f : 1.0f;
        }

        vertices[v].tangent[0] = t[0];
        vertices[v].tangent[1] = t[1];
        vertices[v].tangent[2] = t[2];
        vertices[v].tangent[3] = handedness;
    }

    free(tan1);
    free(tan2);
}

static int get_alpha_mode(const cgltf_material* mat) {
    if (!mat) return 0;
    if (mat->alpha_mode == cgltf_alpha_mode_mask) return 1;
    if (mat->alpha_mode == cgltf_alpha_mode_blend) return 2;
    return 0;
}

// Load pixels from a glTF image (always returns RGBA data)
static unsigned char* load_gltf_image_pixels(const cgltf_image* image, const char* base_dir,
                                             int* out_width, int* out_height, int* out_channels) {
    if (!image || !out_width || !out_height || !out_channels) return NULL;

    unsigned char* pixels = NULL;
    int width = 0;
    int height = 0;
    int channels = 0;

    if (image->buffer_view) {
        const unsigned char* data = (const unsigned char*)image->buffer_view->buffer->data + image->buffer_view->offset;
        pixels = stbi_load_from_memory(data, (int)image->buffer_view->size, &width, &height, &channels, 4);
    } else if (image->uri) {
        char full_path[512];
        snprintf(full_path, sizeof(full_path), "%s%s", base_dir, image->uri);
        pixels = stbi_load(full_path, &width, &height, &channels, 4);
        if (!pixels) {
            fprintf(stderr, "Failed to load texture: %s\n", full_path);
            return NULL;
        }
    } else {
        fprintf(stderr, "Invalid image data in glTF\n");
        return NULL;
    }

    if (!pixels) {
        fprintf(stderr, "Failed to decode texture image\n");
        return NULL;
    }

    *out_width = width;
    *out_height = height;
    *out_channels = 4;
    return pixels;
}

// Load material from glTF material
static int32_t load_gltf_material(const cgltf_material* material, const int32_t* texture_map, uint32_t texture_count) {
    int32_t base_color_tex = -1;
    int32_t metallic_roughness_tex = -1;
    int32_t normal_tex = -1;
    int32_t occlusion_tex = -1;
    int32_t emissive_tex = -1;
    float base_color_factor[4] = {1.0f, 1.0f, 1.0f, 1.0f};
    float emissive_factor[3] = {0.0f, 0.0f, 0.0f};
    float metallic = 1.0f;
    float roughness = 1.0f;
    float occlusion_strength = 1.0f;
    float emissive_strength = 1.0f;
    
    if (material->has_pbr_metallic_roughness) {
        const cgltf_pbr_metallic_roughness* pbr = &material->pbr_metallic_roughness;
        
        // Base color factor
        base_color_factor[0] = pbr->base_color_factor[0];
        base_color_factor[1] = pbr->base_color_factor[1];
        base_color_factor[2] = pbr->base_color_factor[2];
        base_color_factor[3] = pbr->base_color_factor[3];
        
        // Metallic and roughness factors
        metallic = pbr->metallic_factor;
        roughness = pbr->roughness_factor;
        
        // Base color texture
        if (pbr->base_color_texture.texture && pbr->base_color_texture.texture->image) {
            cgltf_size image_index = pbr->base_color_texture.texture->image - pbr->base_color_texture.texture->image;
            // Find the image index in the data
            for (cgltf_size i = 0; i < texture_count; i++) {
                // We'll use a simple mapping - texture_map[i] corresponds to textures[i]
            }
            // For now, use a simpler approach - find the texture index
            base_color_tex = texture_map ? texture_map[0] : -1;  // Simplified
        }
        
        // Metallic-roughness texture
        if (pbr->metallic_roughness_texture.texture && pbr->metallic_roughness_texture.texture->image) {
            metallic_roughness_tex = texture_map ? texture_map[1] : -1;  // Simplified
        }
    }
    
    // Normal texture
    if (material->normal_texture.texture && material->normal_texture.texture->image) {
        normal_tex = texture_map ? texture_map[2] : -1;  // Simplified
    }

    if (material->has_emissive_strength) {
        emissive_strength = material->emissive_strength.emissive_strength;
    }
    emissive_factor[0] = material->emissive_factor[0] * emissive_strength;
    emissive_factor[1] = material->emissive_factor[1] * emissive_strength;
    emissive_factor[2] = material->emissive_factor[2] * emissive_strength;

    if (material->occlusion_texture.texture) {
        occlusion_strength = material->occlusion_texture.scale;
    }
    
    int alpha_mode = get_alpha_mode(material);
    float alpha_cutoff = (material && material->alpha_cutoff > 0.0f) ? material->alpha_cutoff : 0.5f;

    return CreatePBRMaterial(base_color_tex, metallic_roughness_tex, normal_tex,
                             occlusion_tex, emissive_tex,
                             base_color_factor, emissive_factor,
                             metallic, roughness, occlusion_strength, alpha_mode, alpha_cutoff);
}

static void get_primary_uv_info_from_material(const cgltf_material* material, int* out_uv_set,
                                             int* out_has_transform,
                                             float out_offset[2], float out_scale[2], float* out_rotation) {
    if (out_uv_set) *out_uv_set = 0;
    if (out_has_transform) *out_has_transform = 0;
    if (out_offset) {
        out_offset[0] = 0.0f;
        out_offset[1] = 0.0f;
    }
    if (out_scale) {
        out_scale[0] = 1.0f;
        out_scale[1] = 1.0f;
    }
    if (out_rotation) *out_rotation = 0.0f;

    if (!material) return;

    const cgltf_texture_view* view = NULL;

    if (material->has_pbr_metallic_roughness) {
        if (material->pbr_metallic_roughness.base_color_texture.texture) {
            view = &material->pbr_metallic_roughness.base_color_texture;
        } else if (material->pbr_metallic_roughness.metallic_roughness_texture.texture) {
            view = &material->pbr_metallic_roughness.metallic_roughness_texture;
        }
    }

    if (!view) {
        if (material->normal_texture.texture) {
            view = &material->normal_texture;
        }
    }

    if (!view) {
        if (material->occlusion_texture.texture) {
            view = &material->occlusion_texture;
        }
    }

    if (!view) {
        if (material->emissive_texture.texture) {
            view = &material->emissive_texture;
        }
    }

    if (!view) return;

    int uv_set = (int)view->texcoord;
    int has_transform = 0;
    float offset[2] = {0.0f, 0.0f};
    float scale[2] = {1.0f, 1.0f};
    float rotation = 0.0f;

    if (view->has_transform) {
        has_transform = 1;
        offset[0] = view->transform.offset[0];
        offset[1] = view->transform.offset[1];
        scale[0] = view->transform.scale[0];
        scale[1] = view->transform.scale[1];
        rotation = view->transform.rotation;
        if (view->transform.has_texcoord) {
            uv_set = (int)view->transform.texcoord;
        }
    }

    if (out_uv_set) *out_uv_set = uv_set;
    if (out_has_transform) *out_has_transform = has_transform;
    if (out_offset) {
        out_offset[0] = offset[0];
        out_offset[1] = offset[1];
    }
    if (out_scale) {
        out_scale[0] = scale[0];
        out_scale[1] = scale[1];
    }
    if (out_rotation) *out_rotation = rotation;
}

int LoadGLTF(const char* filepath, struct GLTFModel* result) {
    if (!filepath || !result) {
        return 0;
    }
    
    memset(result, 0, sizeof(struct GLTFModel));
    
    // Parse the glTF file
    cgltf_options options = {};
    cgltf_data* data = NULL;
    
    cgltf_result parse_result = cgltf_parse_file(&options, filepath, &data);
    if (parse_result != cgltf_result_success) {
        fprintf(stderr, "Failed to parse glTF file: %s (error: %d)\n", filepath, parse_result);
        return 0;
    }
    
    // Load buffers
    cgltf_result load_result = cgltf_load_buffers(&options, data, filepath);
    if (load_result != cgltf_result_success) {
        fprintf(stderr, "Failed to load glTF buffers: %s\n", filepath);
        cgltf_free(data);
        return 0;
    }
    
    LOG_SYSTEM("Loading glTF: %s\n", filepath);
    LOG_SYSTEM("  Meshes: %zu, Materials: %zu, Textures: %zu\n", 
               data->meshes_count, data->materials_count, data->textures_count);
    
    // Get base directory for loading external resources
    char base_dir[512];
    get_directory(filepath, base_dir, sizeof(base_dir));
    
    // Load textures first (separate sRGB and linear textures)
    if (data->images_count > 0) {
        result->texture_indices = (int32_t*)malloc(data->images_count * sizeof(int32_t));
        result->texture_indices_linear = (int32_t*)malloc(data->images_count * sizeof(int32_t));
        result->texture_count = (uint32_t)data->images_count;

        if (!result->texture_indices || !result->texture_indices_linear) {
            fprintf(stderr, "Failed to allocate texture index arrays\n");
            if (result->texture_indices) {
                free(result->texture_indices);
                result->texture_indices = NULL;
            }
            if (result->texture_indices_linear) {
                free(result->texture_indices_linear);
                result->texture_indices_linear = NULL;
            }
            cgltf_free(data);
            return 0;
        }

        for (cgltf_size i = 0; i < data->images_count; i++) {
            result->texture_indices[i] = -1;
            result->texture_indices_linear[i] = -1;
        }

        int* image_need_srgb = (int*)calloc(data->images_count, sizeof(int));
        int* image_need_linear = (int*)calloc(data->images_count, sizeof(int));
        if (!image_need_srgb || !image_need_linear) {
            fprintf(stderr, "Failed to allocate texture usage flags\n");
            if (image_need_srgb) free(image_need_srgb);
            if (image_need_linear) free(image_need_linear);
            free(result->texture_indices);
            free(result->texture_indices_linear);
            result->texture_indices = NULL;
            result->texture_indices_linear = NULL;
            cgltf_free(data);
            return 0;
        }

        for (cgltf_size i = 0; i < data->materials_count; i++) {
            const cgltf_material* mat = &data->materials[i];
            if (mat->has_pbr_metallic_roughness) {
                if (mat->pbr_metallic_roughness.base_color_texture.texture) {
                    cgltf_image* img = mat->pbr_metallic_roughness.base_color_texture.texture->image;
                    if (img) {
                        cgltf_size img_idx = (cgltf_size)(img - data->images);
                        if (img_idx < data->images_count) {
                            image_need_srgb[img_idx] = 1;
                        }
                    }
                }
                if (mat->pbr_metallic_roughness.metallic_roughness_texture.texture) {
                    cgltf_image* img = mat->pbr_metallic_roughness.metallic_roughness_texture.texture->image;
                    if (img) {
                        cgltf_size img_idx = (cgltf_size)(img - data->images);
                        if (img_idx < data->images_count) {
                            image_need_linear[img_idx] = 1;
                        }
                    }
                }
            }

            if (mat->normal_texture.texture) {
                cgltf_image* img = mat->normal_texture.texture->image;
                if (img) {
                    cgltf_size img_idx = (cgltf_size)(img - data->images);
                    if (img_idx < data->images_count) {
                        image_need_linear[img_idx] = 1;
                    }
                }
            }

            if (mat->occlusion_texture.texture) {
                cgltf_image* img = mat->occlusion_texture.texture->image;
                if (img) {
                    cgltf_size img_idx = (cgltf_size)(img - data->images);
                    if (img_idx < data->images_count) {
                        image_need_linear[img_idx] = 1;
                    }
                }
            }

            if (mat->emissive_texture.texture) {
                cgltf_image* img = mat->emissive_texture.texture->image;
                if (img) {
                    cgltf_size img_idx = (cgltf_size)(img - data->images);
                    if (img_idx < data->images_count) {
                        image_need_srgb[img_idx] = 1;
                    }
                }
            }
        }

        for (cgltf_size i = 0; i < data->images_count; i++) {
            if (!image_need_srgb[i] && !image_need_linear[i]) {
                continue;
            }

            int width = 0;
            int height = 0;
            int channels = 0;
            unsigned char* pixels = load_gltf_image_pixels(&data->images[i], base_dir,
                                                           &width, &height, &channels);
            if (!pixels) {
                continue;
            }

            if (image_need_srgb[i]) {
                result->texture_indices[i] = CreateTextureWithFormat(pixels, (uint32_t)width,
                                                                     (uint32_t)height, (uint32_t)channels,
                                                                     VK_FORMAT_R8G8B8A8_SRGB);
                if (result->texture_indices[i] >= 0) {
                    LOG_SYSTEM("  Loaded sRGB texture %zu\n", i);
                }
            }

            if (image_need_linear[i]) {
                result->texture_indices_linear[i] = CreateTextureWithFormat(pixels, (uint32_t)width,
                                                                            (uint32_t)height, (uint32_t)channels,
                                                                            VK_FORMAT_R8G8B8A8_UNORM);
                if (result->texture_indices_linear[i] >= 0) {
                    LOG_SYSTEM("  Loaded linear texture %zu\n", i);
                }
            }

            stbi_image_free(pixels);
        }

        free(image_need_srgb);
        free(image_need_linear);
    }
    
    // Load materials
    if (data->materials_count > 0) {
        result->material_indices = (int32_t*)malloc(data->materials_count * sizeof(int32_t));
        result->material_count = (uint32_t)data->materials_count;
        
        for (cgltf_size i = 0; i < data->materials_count; i++) {
            const cgltf_material* mat = &data->materials[i];
            
            // Map texture indices
            int32_t base_color_tex = -1;
            int32_t metallic_roughness_tex = -1;
            int32_t normal_tex = -1;
            int32_t occlusion_tex = -1;
            int32_t emissive_tex = -1;
            
            if (mat->has_pbr_metallic_roughness) {
                if (mat->pbr_metallic_roughness.base_color_texture.texture) {
                    cgltf_image* img = mat->pbr_metallic_roughness.base_color_texture.texture->image;
                    if (img) {
                        cgltf_size img_idx = (cgltf_size)(img - data->images);
                        if (img_idx < result->texture_count) {
                            base_color_tex = result->texture_indices[img_idx];
                        }
                    }
                }
                if (mat->pbr_metallic_roughness.metallic_roughness_texture.texture) {
                    cgltf_image* img = mat->pbr_metallic_roughness.metallic_roughness_texture.texture->image;
                    if (img) {
                        cgltf_size img_idx = (cgltf_size)(img - data->images);
                        if (img_idx < result->texture_count && result->texture_indices_linear) {
                            metallic_roughness_tex = result->texture_indices_linear[img_idx];
                        }
                    }
                }
            }
            
            if (mat->normal_texture.texture) {
                cgltf_image* img = mat->normal_texture.texture->image;
                if (img) {
                    cgltf_size img_idx = (cgltf_size)(img - data->images);
                    if (img_idx < result->texture_count && result->texture_indices_linear) {
                        normal_tex = result->texture_indices_linear[img_idx];
                    }
                }
            }

            if (mat->occlusion_texture.texture) {
                cgltf_image* img = mat->occlusion_texture.texture->image;
                if (img) {
                    cgltf_size img_idx = (cgltf_size)(img - data->images);
                    if (img_idx < result->texture_count && result->texture_indices_linear) {
                        occlusion_tex = result->texture_indices_linear[img_idx];
                    }
                }
            }

            if (mat->emissive_texture.texture) {
                cgltf_image* img = mat->emissive_texture.texture->image;
                if (img) {
                    cgltf_size img_idx = (cgltf_size)(img - data->images);
                    if (img_idx < result->texture_count) {
                        emissive_tex = result->texture_indices[img_idx];
                    }
                }
            }
            
            float base_color[4] = {1.0f, 1.0f, 1.0f, 1.0f};
            float emissive_factor[3] = {0.0f, 0.0f, 0.0f};
            float metallic_factor = 1.0f;
            float roughness_factor = 1.0f;
            float emissive_strength = 1.0f;
            float occlusion_strength = 1.0f;
            
            if (mat->has_pbr_metallic_roughness) {
                base_color[0] = mat->pbr_metallic_roughness.base_color_factor[0];
                base_color[1] = mat->pbr_metallic_roughness.base_color_factor[1];
                base_color[2] = mat->pbr_metallic_roughness.base_color_factor[2];
                base_color[3] = mat->pbr_metallic_roughness.base_color_factor[3];
                metallic_factor = mat->pbr_metallic_roughness.metallic_factor;
                roughness_factor = mat->pbr_metallic_roughness.roughness_factor;
            }

            if (mat->has_emissive_strength) {
                emissive_strength = mat->emissive_strength.emissive_strength;
            }
            emissive_factor[0] = mat->emissive_factor[0] * emissive_strength;
            emissive_factor[1] = mat->emissive_factor[1] * emissive_strength;
            emissive_factor[2] = mat->emissive_factor[2] * emissive_strength;

            if (mat->occlusion_texture.texture) {
                occlusion_strength = mat->occlusion_texture.scale;
            }

            int alpha_mode = get_alpha_mode(mat);
            float alpha_cutoff = (mat->alpha_cutoff > 0.0f) ? mat->alpha_cutoff : 0.5f;
            
            result->material_indices[i] = CreatePBRMaterial(
                base_color_tex, metallic_roughness_tex, normal_tex,
                occlusion_tex, emissive_tex,
                base_color, emissive_factor,
                metallic_factor, roughness_factor, occlusion_strength, alpha_mode, alpha_cutoff);
            
            LOG_SYSTEM("  Created material %zu\n", i);
        }
    }
    
    // Count total primitives (each primitive becomes a mesh)
    uint32_t total_primitives = 0;
    for (cgltf_size i = 0; i < data->meshes_count; i++) {
        total_primitives += (uint32_t)data->meshes[i].primitives_count;
    }
    
    // Load meshes
    if (total_primitives > 0) {
        result->mesh_indices = (int32_t*)malloc(total_primitives * sizeof(int32_t));
        result->mesh_count = 0;
        
        for (cgltf_size mesh_idx = 0; mesh_idx < data->meshes_count; mesh_idx++) {
            const cgltf_mesh* mesh = &data->meshes[mesh_idx];
            
            for (cgltf_size prim_idx = 0; prim_idx < mesh->primitives_count; prim_idx++) {
                const cgltf_primitive* primitive = &mesh->primitives[prim_idx];
                
                // Only support triangles
                if (primitive->type != cgltf_primitive_type_triangles) {
                    LOG_SYSTEM("  Skipping non-triangle primitive\n");
                    result->mesh_indices[result->mesh_count++] = -1;
                    continue;
                }
                
                // Find position, normal, tangent, and texcoord accessors
                const cgltf_accessor* pos_accessor = NULL;
                const cgltf_accessor* norm_accessor = NULL;
                const cgltf_accessor* uv_accessor = NULL;
                const cgltf_accessor* tan_accessor = NULL;

                int uv_set = 0;
                int uv_has_transform = 0;
                float uv_offset[2] = {0.0f, 0.0f};
                float uv_scale[2] = {1.0f, 1.0f};
                float uv_rotation = 0.0f;
                get_primary_uv_info_from_material(primitive->material, &uv_set, &uv_has_transform,
                                                  uv_offset, uv_scale, &uv_rotation);
                
                for (cgltf_size attr_idx = 0; attr_idx < primitive->attributes_count; attr_idx++) {
                    const cgltf_attribute* attr = &primitive->attributes[attr_idx];
                    if (attr->type == cgltf_attribute_type_position) {
                        pos_accessor = attr->data;
                    } else if (attr->type == cgltf_attribute_type_normal) {
                        norm_accessor = attr->data;
                    } else if (attr->type == cgltf_attribute_type_tangent) {
                        tan_accessor = attr->data;
                    } else if (attr->type == cgltf_attribute_type_texcoord && (int)attr->index == uv_set) {
                        uv_accessor = attr->data;
                    }
                }
                
                if (!pos_accessor) {
                    fprintf(stderr, "  Mesh primitive missing position data\n");
                    result->mesh_indices[result->mesh_count++] = -1;
                    continue;
                }
                
                uint32_t vertex_count = (uint32_t)pos_accessor->count;
                
                // Allocate vertices
                struct Vertex* vertices = (struct Vertex*)malloc(vertex_count * sizeof(struct Vertex));
                if (!vertices) {
                    fprintf(stderr, "  Failed to allocate vertices\n");
                    result->mesh_indices[result->mesh_count++] = -1;
                    continue;
                }
                
                // Read vertex data
                for (uint32_t v = 0; v < vertex_count; v++) {
                    // Position
                    cgltf_accessor_read_float(pos_accessor, v, vertices[v].position, 3);
                    
                    // Normal (default to up if not present)
                    if (norm_accessor) {
                        cgltf_accessor_read_float(norm_accessor, v, vertices[v].normal, 3);
                    } else {
                        vertices[v].normal[0] = 0.0f;
                        vertices[v].normal[1] = 1.0f;
                        vertices[v].normal[2] = 0.0f;
                    }

                    // Tangent (optional, will be computed if missing)
                    if (tan_accessor) {
                        cgltf_accessor_read_float(tan_accessor, v, vertices[v].tangent, 4);
                        normalize_tangent(vertices[v].normal, vertices[v].tangent);
                    } else {
                        vertices[v].tangent[0] = 0.0f;
                        vertices[v].tangent[1] = 0.0f;
                        vertices[v].tangent[2] = 0.0f;
                        vertices[v].tangent[3] = 1.0f;
                    }
                    
                    // UV (default to 0,0 if not present)
                    if (uv_accessor) {
                        cgltf_accessor_read_float(uv_accessor, v, vertices[v].uv, 2);
                        if (uv_has_transform) {
                            float u = vertices[v].uv[0] * uv_scale[0];
                            float w = vertices[v].uv[1] * uv_scale[1];
                            float c = cosf(uv_rotation);
                            float s = sinf(uv_rotation);
                            float ru = c * u - s * w;
                            float rv = s * u + c * w;
                            vertices[v].uv[0] = ru + uv_offset[0];
                            vertices[v].uv[1] = rv + uv_offset[1];
                        }
                    } else {
                        vertices[v].uv[0] = 0.0f;
                        vertices[v].uv[1] = 0.0f;
                    }
                    
                    // Color (default white)
                    vertices[v].color[0] = 1.0f;
                    vertices[v].color[1] = 1.0f;
                    vertices[v].color[2] = 1.0f;
                }
                
                // Read indices
                uint32_t index_count = 0;
                uint32_t* indices = NULL;
                
                if (primitive->indices) {
                    index_count = (uint32_t)primitive->indices->count;
                    indices = (uint32_t*)malloc(index_count * sizeof(uint32_t));
                    
                    for (uint32_t idx = 0; idx < index_count; idx++) {
                        indices[idx] = (uint32_t)cgltf_accessor_read_index(primitive->indices, idx);
                    }
                } else {
                    // Generate indices for non-indexed geometry
                    index_count = vertex_count;
                    indices = (uint32_t*)malloc(index_count * sizeof(uint32_t));
                    for (uint32_t idx = 0; idx < index_count; idx++) {
                        indices[idx] = idx;
                    }
                }

                if (!tan_accessor) {
                    if (uv_accessor && indices && index_count >= 3) {
                        compute_tangents(vertices, vertex_count, indices, index_count);
                    } else {
                        for (uint32_t v = 0; v < vertex_count; v++) {
                            set_default_tangent(vertices[v].normal, vertices[v].tangent);
                        }
                    }
                }
                
                // Get material index
                int32_t material_index = -1;
                if (primitive->material && result->material_indices) {
                    cgltf_size mat_idx = (cgltf_size)(primitive->material - data->materials);
                    if (mat_idx < result->material_count) {
                        material_index = result->material_indices[mat_idx];
                    }
                }
                
                // Create mesh
                int32_t mesh_index = CreateMesh(vertices, vertex_count, indices, index_count, material_index);
                result->mesh_indices[result->mesh_count++] = mesh_index;
                
                LOG_SYSTEM("  Created mesh %d (%u verts, %u indices, material %d)\n", 
                          mesh_index, vertex_count, index_count, material_index);
                
                free(vertices);
                free(indices);
            }
        }
    }
    
    cgltf_free(data);
    
    LOG_SYSTEM("glTF loaded successfully: %u meshes, %u materials, %u textures\n",
               result->mesh_count, result->material_count, result->texture_count);
    
    return 1;
}

void FreeGLTFModel(struct GLTFModel* model) {
    if (!model) return;
    
    if (model->mesh_indices) {
        free(model->mesh_indices);
        model->mesh_indices = NULL;
    }
    if (model->material_indices) {
        free(model->material_indices);
        model->material_indices = NULL;
    }
    if (model->texture_indices) {
        free(model->texture_indices);
        model->texture_indices = NULL;
    }
    if (model->texture_indices_linear) {
        free(model->texture_indices_linear);
        model->texture_indices_linear = NULL;
    }
    
    model->mesh_count = 0;
    model->material_count = 0;
    model->texture_count = 0;
}

void DestroyGLTFModel(struct GLTFModel* model) {
    if (!model) return;
    
    // Destroy meshes
    for (uint32_t i = 0; i < model->mesh_count; i++) {
        if (model->mesh_indices[i] >= 0) {
            DestroyMesh(model->mesh_indices[i]);
        }
    }
    
    // Destroy materials
    for (uint32_t i = 0; i < model->material_count; i++) {
        if (model->material_indices[i] >= 0) {
            DestroyMaterial(model->material_indices[i]);
        }
    }
    
    // Destroy textures
    if (model->texture_indices) {
        for (uint32_t i = 0; i < model->texture_count; i++) {
            if (model->texture_indices[i] >= 0) {
                DestroyTexture(model->texture_indices[i]);
            }
        }
    }
    if (model->texture_indices_linear) {
        for (uint32_t i = 0; i < model->texture_count; i++) {
            if (model->texture_indices_linear[i] >= 0) {
                DestroyTexture(model->texture_indices_linear[i]);
            }
        }
    }
    
    FreeGLTFModel(model);
}
