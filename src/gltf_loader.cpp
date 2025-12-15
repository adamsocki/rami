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
#include <ctype.h>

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

static int contains_substring_ci(const char* haystack, const char* needle) {
    if (!haystack || !needle || needle[0] == '\0') return 0;

    size_t needle_len = strlen(needle);
    for (const char* p = haystack; *p; p++) {
        size_t i = 0;
        while (i < needle_len) {
            char a = p[i];
            char b = needle[i];
            if (!a) break;
            if (tolower((unsigned char)a) != tolower((unsigned char)b)) break;
            i++;
        }
        if (i == needle_len) return 1;
    }
    return 0;
}

static int get_alpha_mode(const cgltf_material* mat) {
    if (!mat) return 0;
    if (mat->alpha_mode == cgltf_alpha_mode_mask) return 1;
    if (mat->alpha_mode == cgltf_alpha_mode_blend) return 2;
    return 0;
}

// Load texture from glTF image
static int32_t load_gltf_texture(const cgltf_image* image, const char* base_dir) {
    unsigned char* pixels = NULL;
    int width, height, channels;
    
    if (image->buffer_view) {
        // Embedded texture data
        const unsigned char* data = (const unsigned char*)image->buffer_view->buffer->data + image->buffer_view->offset;
        pixels = stbi_load_from_memory(data, (int)image->buffer_view->size, &width, &height, &channels, 4);
    } else if (image->uri) {
        // External texture file
        char full_path[512];
        snprintf(full_path, sizeof(full_path), "%s%s", base_dir, image->uri);
        pixels = stbi_load(full_path, &width, &height, &channels, 4);
        
        if (!pixels) {
            fprintf(stderr, "Failed to load texture: %s\n", full_path);
            return -1;
        }
    } else {
        fprintf(stderr, "Invalid image data in glTF\n");
        return -1;
    }
    
    if (!pixels) {
        fprintf(stderr, "Failed to decode texture image\n");
        return -1;
    }
    
    int32_t texture_index = CreateTexture(pixels, (uint32_t)width, (uint32_t)height, 4);
    stbi_image_free(pixels);
    
    return texture_index;
}

// Load material from glTF material
static int32_t load_gltf_material(const cgltf_material* material, const int32_t* texture_map, uint32_t texture_count) {
    int32_t base_color_tex = -1;
    int32_t metallic_roughness_tex = -1;
    int32_t normal_tex = -1;
    float base_color_factor[4] = {1.0f, 1.0f, 1.0f, 1.0f};
    float metallic = 1.0f;
    float roughness = 1.0f;
    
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
    
    int alpha_mode = get_alpha_mode(material);
    float alpha_cutoff = (material && material->alpha_cutoff > 0.0f) ? material->alpha_cutoff : 0.5f;

    return CreatePBRMaterial(base_color_tex, metallic_roughness_tex, normal_tex,
                             base_color_factor, metallic, roughness, alpha_mode, alpha_cutoff);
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
    
    // Load textures first
    if (data->images_count > 0) {
        result->texture_indices = (int32_t*)malloc(data->images_count * sizeof(int32_t));
        result->texture_count = (uint32_t)data->images_count;
        
        for (cgltf_size i = 0; i < data->images_count; i++) {
            result->texture_indices[i] = load_gltf_texture(&data->images[i], base_dir);
            if (result->texture_indices[i] >= 0) {
                LOG_SYSTEM("  Loaded texture %zu\n", i);
            }
        }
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
                        if (img_idx < result->texture_count) {
                            metallic_roughness_tex = result->texture_indices[img_idx];
                        }
                    }
                }
            }
            
            if (mat->normal_texture.texture) {
                cgltf_image* img = mat->normal_texture.texture->image;
                if (img) {
                    cgltf_size img_idx = (cgltf_size)(img - data->images);
                    if (img_idx < result->texture_count) {
                        normal_tex = result->texture_indices[img_idx];
                    }
                }
            }
            
            float base_color[4] = {1.0f, 1.0f, 1.0f, 1.0f};
            float metallic_factor = 1.0f;
            float roughness_factor = 1.0f;
            
            if (mat->has_pbr_metallic_roughness) {
                base_color[0] = mat->pbr_metallic_roughness.base_color_factor[0];
                base_color[1] = mat->pbr_metallic_roughness.base_color_factor[1];
                base_color[2] = mat->pbr_metallic_roughness.base_color_factor[2];
                base_color[3] = mat->pbr_metallic_roughness.base_color_factor[3];
                metallic_factor = mat->pbr_metallic_roughness.metallic_factor;
                roughness_factor = mat->pbr_metallic_roughness.roughness_factor;
            }

            int alpha_mode = get_alpha_mode(mat);
            float alpha_cutoff = (mat->alpha_cutoff > 0.0f) ? mat->alpha_cutoff : 0.5f;

            if (contains_substring_ci(mat->name, "glass") || contains_substring_ci(mat->name, "window")) {
                alpha_mode = 2;  // blend
                base_color[0] = 0.55f;
                base_color[1] = 0.75f;
                base_color[2] = 0.95f;
                base_color[3] = 0.25f;
                metallic_factor = 0.0f;
                roughness_factor = 0.10f;
                base_color_tex = -1;
                metallic_roughness_tex = -1;
                normal_tex = -1;
            }
            
            result->material_indices[i] = CreatePBRMaterial(
                base_color_tex, metallic_roughness_tex, normal_tex,
                base_color, metallic_factor, roughness_factor, alpha_mode, alpha_cutoff);
            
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
                
                // Find position, normal, and texcoord accessors
                const cgltf_accessor* pos_accessor = NULL;
                const cgltf_accessor* norm_accessor = NULL;
                const cgltf_accessor* uv_accessor = NULL;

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
    for (uint32_t i = 0; i < model->texture_count; i++) {
        if (model->texture_indices[i] >= 0) {
            DestroyTexture(model->texture_indices[i]);
        }
    }
    
    FreeGLTFModel(model);
}
