#include "model_cache.h"
#include "../log.h"
#include "cgltf.h"
#include <string.h>
#include <stdio.h>
#include <sys/stat.h>
#include <cstdlib>

struct ModelCacheEntry {
    char model_path[MODEL_CACHE_PATH_LEN];
    struct GLTFModel model;
    struct ModelDrawItem* draw_items;
    uint32_t draw_count;
    int status;  // 0 = empty, 1 = loaded, -1 = failed
};

static struct ModelCacheEntry g_model_cache[MAX_CACHED_MODELS];
static int g_model_cache_initialized = 0;

static int file_exists(const char* path) {
    if (!path || path[0] == '\0') return 0;
    
    struct stat st;
    if (stat(path, &st) != 0) return 0;
    return S_ISREG(st.st_mode) ? 1 : 0;
}

void InitModelCache(void) {
    memset(g_model_cache, 0, sizeof(g_model_cache));
    g_model_cache_initialized = 1;
}

void ClearModelCache(void) {
    for (int i = 0; i < MAX_CACHED_MODELS; i++) {
        if (g_model_cache[i].status == 1) {
            DestroyGLTFModel(&g_model_cache[i].model);
        }
        if (g_model_cache[i].draw_items) {
            free(g_model_cache[i].draw_items);
            g_model_cache[i].draw_items = NULL;
        }
        g_model_cache[i].draw_count = 0;
        g_model_cache[i].status = 0;
        g_model_cache[i].model_path[0] = '\0';
    }
    g_model_cache_initialized = 0;
}

static struct ModelCacheEntry* find_entry(const char* model_path) {
    for (int i = 0; i < MAX_CACHED_MODELS; i++) {
        if (g_model_cache[i].status != 0 &&
            strcmp(g_model_cache[i].model_path, model_path) == 0) {
            return &g_model_cache[i];
        }
    }
    return NULL;
}

static struct ModelCacheEntry* find_free_slot(void) {
    for (int i = 0; i < MAX_CACHED_MODELS; i++) {
        if (g_model_cache[i].status == 0) return &g_model_cache[i];
    }
    return NULL;
}

static void build_draw_items(struct ModelCacheEntry* entry, const char* full_file_path) {
    if (!entry || !full_file_path) return;
    if (entry->status != 1) return;
    if (entry->draw_items) return;
    if (entry->model.mesh_count == 0 || !entry->model.mesh_indices) return;
    
    cgltf_options options = {};
    cgltf_data* data = NULL;
    
    if (cgltf_parse_file(&options, full_file_path, &data) != cgltf_result_success) {
        return;
    }
    if (cgltf_load_buffers(&options, data, full_file_path) != cgltf_result_success) {
        cgltf_free(data);
        return;
    }
    
    const cgltf_scene* scene = data->scene;
    if (!scene && data->scenes_count > 0) {
        scene = &data->scenes[0];
    }
    if (!scene) {
        cgltf_free(data);
        return;
    }
    
    // Prefix-sum mapping from cgltf_mesh -> start index in entry->model.mesh_indices
    uint32_t* primitive_starts = (uint32_t*)malloc(sizeof(uint32_t) * data->meshes_count);
    if (!primitive_starts) {
        cgltf_free(data);
        return;
    }
    
    uint32_t cursor = 0;
    for (cgltf_size i = 0; i < data->meshes_count; i++) {
        primitive_starts[i] = cursor;
        cursor += (uint32_t)data->meshes[i].primitives_count;
    }
    
    cgltf_size node_stack_cap = data->nodes_count > 0 ? data->nodes_count : 1024;
    const cgltf_node** node_stack = (const cgltf_node**)malloc(sizeof(cgltf_node*) * (size_t)node_stack_cap);
    if (!node_stack) {
        free(primitive_starts);
        cgltf_free(data);
        return;
    }

    // Count instances in the default scene
    uint32_t instance_count = 0;
    for (cgltf_size i = 0; i < scene->nodes_count; i++) {
        const cgltf_node* root = scene->nodes[i];
        if (!root) continue;

        cgltf_size stack_count = 0;
        node_stack[stack_count++] = root;

        while (stack_count > 0) {
            const cgltf_node* n = node_stack[--stack_count];
            if (!n) continue;

            if (n->mesh) {
                instance_count += (uint32_t)n->mesh->primitives_count;
            }

            for (cgltf_size c = 0; c < n->children_count; c++) {
                if (stack_count < node_stack_cap) {
                    node_stack[stack_count++] = n->children[c];
                }
            }
        }
    }
    
    if (instance_count == 0) {
        free(primitive_starts);
        cgltf_free(data);
        return;
    }
    
    entry->draw_items = (struct ModelDrawItem*)malloc(sizeof(struct ModelDrawItem) * instance_count);
    if (!entry->draw_items) {
        free(primitive_starts);
        cgltf_free(data);
        return;
    }
    entry->draw_count = 0;
    
    // Helper: compute accurate world matrix by multiplying ancestor local matrices (root -> node)
    const cgltf_node* parent_chain[256];

    // Fill draw items
    for (cgltf_size i = 0; i < scene->nodes_count; i++) {
        const cgltf_node* root = scene->nodes[i];
        if (!root) continue;

        cgltf_size stack_count = 0;
        node_stack[stack_count++] = root;

        while (stack_count > 0) {
            const cgltf_node* n = node_stack[--stack_count];
            if (!n) continue;

            if (n->mesh) {
                mat4 world;
                Mat4Identity(world);

                int chain_count = 0;
                const cgltf_node* cur = n;
                while (cur && chain_count < 256) {
                    parent_chain[chain_count++] = cur;
                    cur = cur->parent;
                }

                for (int ci = chain_count - 1; ci >= 0; ci--) {
                    float local[16];
                    cgltf_node_transform_local(parent_chain[ci], local);

                    mat4 combined;
                    Mat4Multiply(world, local, combined);
                    memcpy(world, combined, sizeof(mat4));
                }

                cgltf_size mesh_idx = (cgltf_size)(n->mesh - data->meshes);
                uint32_t start = (mesh_idx < data->meshes_count) ? primitive_starts[mesh_idx] : 0;

                for (cgltf_size p = 0; p < n->mesh->primitives_count; p++) {
                    uint32_t primitive_global = start + (uint32_t)p;
                    if (primitive_global >= entry->model.mesh_count) continue;

                    struct ModelDrawItem* item = &entry->draw_items[entry->draw_count++];
                    item->mesh_index = entry->model.mesh_indices[primitive_global];
                    memcpy(item->node_transform, world, sizeof(mat4));
                }
            }

            for (cgltf_size c = 0; c < n->children_count; c++) {
                if (stack_count < node_stack_cap) {
                    node_stack[stack_count++] = n->children[c];
                }
            }
        }
    }

    free(node_stack);
    free(primitive_starts);
    cgltf_free(data);
}

int GetOrLoadModel(const char* model_path, const struct GLTFModel** out_model) {
    if (out_model) *out_model = NULL;
    if (!model_path || model_path[0] == '\0') return 0;
    
    if (!g_model_cache_initialized) {
        InitModelCache();
    }
    
    struct ModelCacheEntry* existing = find_entry(model_path);
    if (existing) {
        if (existing->status == 1) {
            if (out_model) *out_model = &existing->model;
            return 1;
        }
        return 0;
    }
    
    struct ModelCacheEntry* slot = find_free_slot();
    if (!slot) {
        LOG_ERROR("Model cache full (%d)\n", MAX_CACHED_MODELS);
        return 0;
    }
    
    memset(slot, 0, sizeof(*slot));
    strncpy(slot->model_path, model_path, sizeof(slot->model_path) - 1);
    
    char full_path[MODEL_CACHE_PATH_LEN * 2];
    const char* prefixes[] = {"assets/", "../assets/", "../../assets/"};
    
    int loaded = 0;
    char loaded_path[MODEL_CACHE_PATH_LEN * 2];
    loaded_path[0] = '\0';
    for (int i = 0; i < 3; i++) {
        snprintf(full_path, sizeof(full_path), "%s%s", prefixes[i], model_path);
        if (!file_exists(full_path)) continue;
        if (LoadGLTF(full_path, &slot->model)) {
            loaded = 1;
            strncpy(loaded_path, full_path, sizeof(loaded_path) - 1);
            break;
        }
    }
    
    if (!loaded) {
        if (LoadGLTF(model_path, &slot->model)) {
            loaded = 1;
            strncpy(loaded_path, model_path, sizeof(loaded_path) - 1);
        }
    }
    
    if (!loaded) {
        slot->status = -1;
        LOG_ERROR("Model cache: failed to load '%s'\n", model_path);
        return 0;
    }
    
    slot->status = 1;
    build_draw_items(slot, loaded_path);
    if (out_model) *out_model = &slot->model;
    return 1;
}

int GetOrLoadModelDrawItems(const char* model_path, const struct ModelDrawItem** out_items, uint32_t* out_count) {
    if (out_items) *out_items = NULL;
    if (out_count) *out_count = 0;
    if (!model_path || model_path[0] == '\0') return 0;
    
    const struct GLTFModel* model = NULL;
    if (!GetOrLoadModel(model_path, &model)) return 0;
    
    struct ModelCacheEntry* entry = find_entry(model_path);
    if (!entry || entry->status != 1) return 0;
    if (!entry->draw_items || entry->draw_count == 0) return 0;
    
    if (out_items) *out_items = entry->draw_items;
    if (out_count) *out_count = entry->draw_count;
    return 1;
}
