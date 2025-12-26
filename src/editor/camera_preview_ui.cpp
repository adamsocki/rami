#include <math.h>
#include <stdio.h>
#include <string.h>

#include "../core/entity_hierarchy.h"
#include "../math_util.h"
#include "../systems/camera_system.h"
#include "../../external/imgui/imgui.h"
#include "camera_preview_manager.h"
#include "camera_preview_ui.h"
#include "editor_state.h"

#define MAX_CAMERA_LIST 128

struct CameraListContext {
    struct LEEntityHandle* handles;
    const char** names;
    int count;
    int max;
};

static void CollectCameraEntity(struct LEEntity* entity, struct LEEntityHandle handle, void* user_data) {
    struct CameraListContext* context = (struct CameraListContext*)user_data;
    if (!context || !entity) return;
    if (context->count >= context->max) return;

    context->handles[context->count] = handle;
    context->names[context->count] = entity->name;
    context->count++;
}

static int BuildCameraList(struct LEEntityHandle* handles, const char** names, int max) {
    if (!g_editor_state.level || !handles || !names || max <= 0) return 0;

    struct CameraListContext context;
    context.handles = handles;
    context.names = names;
    context.count = 0;
    context.max = max;

    IterateLEEntitiesWithComponent(&g_editor_state.level->entity_table, Component_Camera,
                                   CollectCameraEntity, &context);
    return context.count;
}

static struct LEEntityHandle ResolveDefaultCamera(void) {
    if (!g_editor_state.level) return InvalidLEEntityHandle();

    if (IsValidLEHandle(&g_editor_state.level->entity_table, g_editor_state.selected) &&
        HasLEComponent(&g_editor_state.level->entity_table, g_editor_state.selected, Component_Camera)) {
        return g_editor_state.selected;
    }

    if (IsValidLEHandle(&g_editor_state.level->entity_table, g_camera_system.active_camera) &&
        HasLEComponent(&g_editor_state.level->entity_table, g_camera_system.active_camera, Component_Camera)) {
        return g_camera_system.active_camera;
    }

    struct LEEntityHandle handles[1];
    const char* names[1];
    if (BuildCameraList(handles, names, 1) > 0) {
        return handles[0];
    }

    return InvalidLEEntityHandle();
}

static void MarkCameraTransformDirty(struct LEEntityHandle handle) {
    if (!g_editor_state.level) return;
    EnsureHierarchyComponentsAllocated(g_editor_state.level, handle);
    struct HierarchyComponent* hier =
        GetLEHierarchy(&g_editor_state.level->entity_table, &g_editor_state.level->components, handle);
    if (hier) {
        hier->dirty = 1;
    }
    PropagateTransformDirty(g_editor_state.level, handle);
}

static int HandleCameraPreviewInput(struct LEEntityHandle camera_handle, struct PreviewContext* preview) {
    if (!g_editor_state.level || !preview) return 0;
    if (!IsValidLEHandle(&g_editor_state.level->entity_table, camera_handle)) return 0;

    struct TransformComponent* transform =
        GetLETransform(&g_editor_state.level->entity_table, &g_editor_state.level->components, camera_handle);
    struct CameraComponent* camera =
        GetLECamera(&g_editor_state.level->entity_table, &g_editor_state.level->components, camera_handle);
    if (!transform || !camera) return 0;

    int changed = 0;
    ImGuiIO& io = ImGui::GetIO();

    if (ImGui::IsItemClicked(ImGuiMouseButton_Left)) {
        SelectEntity(camera_handle);
    }

    if (ImGui::IsItemHovered()) {
        if (io.MouseWheel != 0.0f) {
            float new_fov = camera->fov - io.MouseWheel * 2.0f;
            if (new_fov < 10.0f) new_fov = 10.0f;
            if (new_fov > 120.0f) new_fov = 120.0f;
            if (fabsf(new_fov - camera->fov) > 0.001f) {
                camera->fov = new_fov;
                changed = 1;
            }
        }

        if (ImGui::IsMouseDown(ImGuiMouseButton_Right)) {
            float yaw = transform->rotation[1];
            float pitch = transform->rotation[0];
            float sensitivity = camera->mode_data.free.mouse_sensitivity;
            if (sensitivity <= 0.0f) sensitivity = 0.002f;

            float delta_x = io.MouseDelta.x * sensitivity;
            float delta_y = io.MouseDelta.y * sensitivity;

            if (io.KeyShift) {
                float front[3];
                front[0] = cosf(yaw) * cosf(pitch);
                front[1] = sinf(pitch);
                front[2] = sinf(yaw) * cosf(pitch);
                Vec3Normalize(front);

                float world_up[3] = {0.0f, 1.0f, 0.0f};
                float right[3];
                float up[3];
                Vec3Cross(front, world_up, right);
                Vec3Normalize(right);
                Vec3Cross(right, front, up);
                Vec3Normalize(up);

                float pan_speed = 0.02f;
                transform->position[0] -= right[0] * delta_x * pan_speed;
                transform->position[1] -= right[1] * delta_x * pan_speed;
                transform->position[2] -= right[2] * delta_x * pan_speed;
                transform->position[0] += up[0] * delta_y * pan_speed;
                transform->position[1] += up[1] * delta_y * pan_speed;
                transform->position[2] += up[2] * delta_y * pan_speed;
                changed = 1;
            } else {
                transform->rotation[1] += delta_x;
                transform->rotation[0] += delta_y;

                if (transform->rotation[0] > 1.5f) transform->rotation[0] = 1.5f;
                if (transform->rotation[0] < -1.5f) transform->rotation[0] = -1.5f;
                transform->rotation[2] = 0.0f;
                changed = 1;
            }
        }
    }

    if (changed) {
        MarkCameraTransformDirty(camera_handle);
        g_editor_state.unsaved_changes = 1;
        preview->request_render = 1;
    }

    return changed;
}

static void RenderPreviewOverlays(const ImVec2& min_pos, const ImVec2& max_pos,
                                  struct PreviewContext* preview, struct CameraComponent* camera) {
    if (!preview || !preview->show_overlays) return;

    ImDrawList* draw_list = ImGui::GetWindowDrawList();
    ImVec2 size(max_pos.x - min_pos.x, max_pos.y - min_pos.y);

    if (preview->show_safe_frames) {
        float safe_scale = 0.9f;
        ImVec2 safe_min(min_pos.x + size.x * (1.0f - safe_scale) * 0.5f,
                        min_pos.y + size.y * (1.0f - safe_scale) * 0.5f);
        ImVec2 safe_max(max_pos.x - size.x * (1.0f - safe_scale) * 0.5f,
                        max_pos.y - size.y * (1.0f - safe_scale) * 0.5f);
        draw_list->AddRect(safe_min, safe_max, IM_COL32(255, 200, 50, 180), 0.0f, 0, 1.0f);
    }

    if (preview->show_fov_guides) {
        ImVec2 center(min_pos.x + size.x * 0.5f, min_pos.y + size.y * 0.5f);
        draw_list->AddLine(ImVec2(center.x - size.x * 0.5f, center.y),
                           ImVec2(center.x + size.x * 0.5f, center.y),
                           IM_COL32(120, 200, 255, 160), 1.0f);
        draw_list->AddLine(ImVec2(center.x, center.y - size.y * 0.5f),
                           ImVec2(center.x, center.y + size.y * 0.5f),
                           IM_COL32(120, 200, 255, 160), 1.0f);
        draw_list->AddLine(ImVec2(min_pos.x, min_pos.y), ImVec2(max_pos.x, max_pos.y),
                           IM_COL32(120, 200, 255, 80), 1.0f);
        draw_list->AddLine(ImVec2(max_pos.x, min_pos.y), ImVec2(min_pos.x, max_pos.y),
                           IM_COL32(120, 200, 255, 80), 1.0f);
    }

    if (preview->show_stats && camera) {
        char stats[128];
        snprintf(stats, sizeof(stats), "FOV %.1f | %dx%d",
                 camera->fov,
                 preview->target ? (int)preview->target->width : 0,
                 preview->target ? (int)preview->target->height : 0);
        draw_list->AddText(ImVec2(min_pos.x + 6.0f, min_pos.y + 6.0f),
                           IM_COL32(255, 255, 255, 200), stats);
    }
}

static void RenderCameraPreviewWindow(struct PreviewContext* preview) {
    if (!preview) return;

    struct LEEntityHandle handles[MAX_CAMERA_LIST];
    const char* names[MAX_CAMERA_LIST];
    int camera_count = BuildCameraList(handles, names, MAX_CAMERA_LIST);

    int current_index = -1;
    const char* current_name = "None";
    for (int i = 0; i < camera_count; i++) {
        if (CompareLEEntityHandles(handles[i], preview->camera)) {
            current_index = i;
            current_name = names[i];
            break;
        }
    }

    if (current_index < 0 && camera_count > 0) {
        preview->camera = handles[0];
        current_index = 0;
        current_name = names[0];
        preview->request_render = 1;
    }

    char title[128];
    snprintf(title, sizeof(title), "Camera Preview: %s###camera_preview_%d",
             current_name, preview->preview_id);

    bool open = preview->is_open != 0;
    if (!ImGui::Begin(title, &open)) {
        preview->is_open = open ? 1 : 0;
        ImGui::End();
        return;
    }
    preview->is_open = open ? 1 : 0;

    preview->is_visible = !ImGui::IsWindowCollapsed();
    preview->is_focused = ImGui::IsWindowFocused(ImGuiFocusedFlags_RootAndChildWindows);

    ImGui::PushItemWidth(180.0f);
    if (ImGui::BeginCombo("Camera", current_name)) {
        for (int i = 0; i < camera_count; i++) {
            int is_selected = (i == current_index);
            if (ImGui::Selectable(names[i], is_selected)) {
                preview->camera = handles[i];
                preview->request_render = 1;
            }
            if (is_selected) {
                ImGui::SetItemDefaultFocus();
            }
        }
        ImGui::EndCombo();
    }
    ImGui::PopItemWidth();

    ImGui::SameLine();
    char settings_id[64];
    snprintf(settings_id, sizeof(settings_id), "PreviewSettings##%d", preview->preview_id);
    if (ImGui::Button("Settings")) {
        ImGui::OpenPopup(settings_id);
    }

    if (ImGui::BeginPopup(settings_id)) {
        ImGui::Checkbox("Realtime", (bool*)&preview->update_every_frame);
        ImGui::Checkbox("Overlays", (bool*)&preview->show_overlays);
        ImGui::Checkbox("Safe Frames", (bool*)&preview->show_safe_frames);
        ImGui::Checkbox("FOV Guides", (bool*)&preview->show_fov_guides);
        ImGui::Checkbox("Stats", (bool*)&preview->show_stats);
        ImGui::SliderFloat("Resolution Scale", &preview->resolution_scale, 0.25f, 1.0f, "%.2f");
        ImGui::EndPopup();
    }

    ImVec2 avail = ImGui::GetContentRegionAvail();
    if (avail.x < 1.0f) avail.x = 1.0f;
    if (avail.y < 1.0f) avail.y = 1.0f;

    int target_width = (int)(avail.x * preview->resolution_scale);
    int target_height = (int)(avail.y * preview->resolution_scale);
    if (target_width < 1) target_width = 1;
    if (target_height < 1) target_height = 1;

    preview->desired_width = target_width;
    preview->desired_height = target_height;

    if (preview->is_visible) {
        EnsurePreviewRenderTarget(preview, target_width, target_height);
    }

    if (preview->target && preview->target->descriptor_set != VK_NULL_HANDLE) {
        ImGui::Image((ImTextureID)preview->target->descriptor_set, avail);
    } else {
        ImGui::Dummy(avail);
    }

    if (preview->target && preview->target->descriptor_set != VK_NULL_HANDLE) {
        HandleCameraPreviewInput(preview->camera, preview);
    }

    ImVec2 image_min = ImGui::GetItemRectMin();
    ImVec2 image_max = ImGui::GetItemRectMax();

    struct CameraComponent* camera = NULL;
    if (g_editor_state.level &&
        IsValidLEHandle(&g_editor_state.level->entity_table, preview->camera)) {
        camera = GetLECamera(&g_editor_state.level->entity_table,
                             &g_editor_state.level->components, preview->camera);
    }
    RenderPreviewOverlays(image_min, image_max, preview, camera);

    if (preview->is_visible && preview->target) {
        struct CameraPreviewManager* manager = GetCameraPreviewManager();
        int interval = preview->is_focused ? 2 : 6;
        if (preview->update_every_frame) {
            preview->request_render = 1;
        } else if (manager &&
                   (manager->frame_index - preview->last_render_frame) >= interval) {
            preview->request_render = 1;
        }
    }

    ImGui::End();
}

void RenderCameraPreviewWindows(void) {
    if (!IsEditorActive()) return;

    struct CameraPreviewManager* manager = GetCameraPreviewManager();
    if (!manager) return;

    CameraPreviewManager_BeginFrame();

    int index = 0;
    while (index < manager->preview_count) {
        struct PreviewContext* preview = &manager->previews[index];
        RenderCameraPreviewWindow(preview);
        if (!preview->is_open) {
            RemoveCameraPreview(index);
            continue;
        }
        index++;
    }
}

void OpenNewCameraPreview(void) {
    struct LEEntityHandle camera = ResolveDefaultCamera();
    if (camera.index < 0) {
        return;
    }
    AddCameraPreview(camera);
}
