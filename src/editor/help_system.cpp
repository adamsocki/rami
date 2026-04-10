#include "help_system.h"
#include "../../external/imgui/imgui.h"
#include <string.h>
#include <stdio.h>

// ---------------------------------------------------------------------------
// Static topic table
// ---------------------------------------------------------------------------

static const struct HelpTopic s_help_topics[] = {
    {
        "toolbar",
        "Toolbar",
        "The Toolbar provides tool selection and snapping controls.\n\n"
        "Select one of the four transform tools using the buttons or the number keys. "
        "Snap to Grid constrains movement/scale to fixed increments — adjust the grid size with the slider. "
        "The Scripts section shows a reload button when source files have changed since the last build.",
        {
            { "1  or  Q", "Select tool" },
            { "2  or  W", "Move tool" },
            { "3  or  E", "Rotate tool" },
            { "4  or  R", "Scale tool" },
        },
        4,
        "level_editor/toolbar.md"
    },
    {
        "project_explorer",
        "Project Explorer",
        "The Project Explorer shows all levels that belong to the current project.\n\n"
        "Double-click a level to load it into the editor. "
        "Use 'New Level' to create a new level file inside the project folder. "
        "A project must be opened first via File > Open Project before levels appear here.",
        {
            { "Ctrl+S",         "Save current level" },
            { "Ctrl+Shift+S",   "Save As" },
            { "Ctrl+O",         "Open level file" },
        },
        3,
        "level_editor/project_explorer.md"
    },
    {
        "entity_list",
        "Entity List",
        "Displays all entities in the loaded level as a hierarchy tree.\n\n"
        "Use the search bar to filter by name, or enable Role Filter to show only entities of a specific role. "
        "Drag an entity onto another to reparent it. "
        "Drag onto the 'Drop to Unparent' zone at the bottom to remove a parent relationship.\n\n"
        "Right-click an entity for the context menu (duplicate, delete, focus).",
        {
            { "Delete / Backspace", "Delete selected entity" },
            { "Ctrl+D",             "Duplicate selected entity" },
            { "Ctrl+Click",         "Add to multi-selection" },
        },
        3,
        "level_editor/entity_list.md"
    },
    {
        "properties",
        "Properties Panel",
        "Shows and edits all data for the selected entity.\n\n"
        "The top section shows the entity's name, tag, role, active state, and parent. "
        "Below that, each attached component has a collapsible header with an enable checkbox and a '...' menu to delete it. "
        "At the bottom, 'Add Component' opens a popup to attach a new component.\n\n"
        "Changes are recorded in the undo history (Ctrl+Z).",
        {
            { "Ctrl+Z", "Undo last change" },
            { "Ctrl+Y", "Redo" },
        },
        2,
        "level_editor/properties.md"
    },
    {
        "level_settings",
        "Level Settings",
        "Controls level-wide properties.\n\n"
        "Level Name is a human-readable label. Level ID is the string identifier used by the "
        "Transition system when referencing this level from other levels — keep it unique. "
        "Background Color and Skybox set the scene backdrop. "
        "Gravity controls the global gravity vector applied to physics objects.\n\n"
        "The Statistics section at the bottom shows entity and component counts.",
        { {NULL, NULL} },
        0,
        "level_editor/level_settings.md"
    },
    {
        "debug_panel",
        "Debug Panel",
        "The Debug Panel has four tabs.\n\n"
        "Camera: shows position, direction, yaw/pitch for both the editor and level cameras. "
        "Use the Reset button to return the editor camera to the origin.\n\n"
        "Entities: shows active entity count, selected entity info, and component mask.\n\n"
        "Rendering: shows draw call count, instance count, and frame timing.\n\n"
        "Visuals: toggles debug overlays — grid, world axes, bounding boxes, light gizmos, camera frustum.",
        {
            { "F1", "Toggle editor / level camera" },
            { "F3", "Toggle Debug Panel" },
        },
        2,
        "level_editor/debug_panel.md"
    },
    {
        "asset_browser",
        "Asset Browser",
        "The Asset Browser scans the project assets/ folder and lists models, textures, audio, and level files.\n\n"
        "Use the filter bar to narrow results by name, or the Type dropdown to show only one asset category. "
        "Select a model asset and click 'Place' to enter placement mode — then click in the viewport to drop "
        "a new entity at the cursor position.",
        { {NULL, NULL} },
        0,
        "level_editor/asset_browser.md"
    },

    // -----------------------------------------------------------------------
    // Component topics
    // -----------------------------------------------------------------------
    {
        "component_transform",
        "Transform Component",
        "Every entity has a Transform. It stores:\n"
        "  Position  — world-space XYZ coordinates\n"
        "  Rotation  — Euler angles in degrees (applied as YXZ)\n"
        "  Scale     — local scale (uniform or per-axis)\n\n"
        "When an entity has a parent, position and rotation are displayed relative to the parent. "
        "Use the Move (W), Rotate (E), and Scale (R) tools to edit transforms interactively in the viewport.",
        {
            { "Ctrl+Z / Ctrl+Y", "Undo / Redo transform changes" },
        },
        1,
        "components/transform.md"
    },
    {
        "component_render",
        "Render Component",
        "Attaches a 3D model (glTF) to the entity for rendering.\n\n"
        "Model: path to the .glb or .gltf file. Browse via the asset dropdown. "
        "Color: RGBA tint applied on top of the model's material. "
        "Visible: show/hide the mesh without removing the component. "
        "Cast Shadows / Receive Shadows control shadow map participation.",
        { {NULL, NULL} },
        0,
        "components/render.md"
    },
    {
        "component_collider",
        "Collider Component",
        "Defines a collision or trigger volume for physics detection.\n\n"
        "Shape types:\n"
        "  Box      — axis-aligned box defined by half-extents (X, Y, Z)\n"
        "  Sphere   — sphere defined by radius\n"
        "  Capsule  — upright capsule defined by radius and height\n\n"
        "Offset shifts the shape relative to the entity's transform. "
        "Enable 'Is Trigger' to detect overlaps without physical response — "
        "trigger events fire through the event system.",
        { {NULL, NULL} },
        0,
        "components/collider.md"
    },
    {
        "component_camera",
        "Camera Component",
        "Makes this entity a level camera. Camera modes:\n\n"
        "  Free     — flies freely, controlled by player input\n"
        "  Orbital  — orbits around a target entity\n"
        "  Follow   — smoothly follows a target entity\n"
        "  Fixed    — stationary; only FOV and near/far planes apply\n\n"
        "FOV is in degrees. Near/Far planes affect depth precision — keep Near as large as practical. "
        "Press F1 to switch between the editor camera and this level camera.",
        {
            { "F1", "Toggle editor / level camera" },
        },
        1,
        "components/camera.md"
    },
    {
        "component_script",
        "Script Component",
        "Binds one or more scripts to this entity.\n\n"
        "Scripts are registered in src/scripts/. After editing script source files, "
        "use the 'Reload Scripts' button in the Toolbar to hot-reload without restarting. "
        "Each script instance can have parameters that appear in the property inspector "
        "when the script is selected.",
        { {NULL, NULL} },
        0,
        "components/script.md"
    },
    {
        "component_spawnpoint",
        "Spawn Point Component",
        "Marks an entity as a named spawn location.\n\n"
        "Spawn Tag is a string identifier for this point. Transition components on other entities "
        "reference spawn tags to control where the player appears after a level transition. "
        "Enable 'Spawn On Load' to automatically spawn associated entities when the level loads.",
        { {NULL, NULL} },
        0,
        "components/spawnpoint.md"
    },
    {
        "component_transition",
        "Transition Component",
        "Triggers a level transition when the player enters the entity's collider.\n\n"
        "Target Level: the Level ID string of the destination level (set in Level Settings). "
        "Target Spawn: the spawn tag in the target level where the player should appear. "
        "Requires Input: if enabled, the player must press an action button to trigger the transition.",
        { {NULL, NULL} },
        0,
        "components/transition.md"
    },
    {
        "component_light",
        "Light Component",
        "Adds a light source to the entity. Light types:\n\n"
        "  Directional — infinite directional light (like the sun); direction from entity rotation\n"
        "  Point       — omnidirectional light with a range\n"
        "  Spot        — cone-shaped light with inner/outer cone angles\n\n"
        "Color and Intensity control the light output. Range limits how far the light reaches. "
        "Cast Shadows enables shadow maps for this light (higher GPU cost).",
        { {NULL, NULL} },
        0,
        "components/light.md"
    },
    {
        "shortcuts",
        "Keyboard Shortcuts",
        "Complete keyboard shortcut reference for the Rami level editor.",
        {
            { "1 / Q",              "Select tool" },
            { "2 / W",              "Move tool" },
            { "3 / E",              "Rotate tool" },
            { "4 / R",              "Scale tool" },
            { "Ctrl+Z",             "Undo" },
            { "Ctrl+Y",             "Redo" },
            { "Ctrl+S",             "Save level" },
            { "Ctrl+O",             "Open level" },
            { "Ctrl+D",             "Duplicate entity" },
            { "Delete/Backspace",   "Delete entity" },
            { "F1",                 "Toggle editor / level camera" },
            { "F3",                 "Toggle Debug Panel" },
        },
        12,
        "shortcuts/keyboard_shortcuts.md"
    },
};

static const int s_help_topic_count =
    (int)(sizeof(s_help_topics) / sizeof(s_help_topics[0]));

// ---------------------------------------------------------------------------
// State
// ---------------------------------------------------------------------------

static struct HelpSystemState s_help_state;

// ---------------------------------------------------------------------------
// Public API
// ---------------------------------------------------------------------------

void InitHelpSystem(void) {
    memset(&s_help_state, 0, sizeof(s_help_state));
}

const struct HelpTopic* FindHelpTopic(const char* topic_id) {
    if (!topic_id) return NULL;
    for (int i = 0; i < s_help_topic_count; i++) {
        if (strcmp(s_help_topics[i].topic_id, topic_id) == 0) {
            return &s_help_topics[i];
        }
    }
    return NULL;
}

void HelpButton(const char* topic_id) {
    ImGui::PushID(topic_id);
    ImGui::SameLine();
    ImGui::PushStyleColor(ImGuiCol_Button,        ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.4f, 0.4f, 0.4f, 0.3f));
    ImGui::PushStyleColor(ImGuiCol_ButtonActive,  ImVec4(0.5f, 0.5f, 0.5f, 0.4f));
    ImGui::PushStyleColor(ImGuiCol_Text,          ImVec4(0.55f, 0.55f, 0.55f, 1.0f));
    if (ImGui::SmallButton("(?)")) {
        strncpy(s_help_state.open_topic_id, topic_id, HELP_TOPIC_ID_LEN - 1);
        s_help_state.open_topic_id[HELP_TOPIC_ID_LEN - 1] = '\0';
        s_help_state.modal_open_requested = 1;
    }
    ImGui::PopStyleColor(4);
    if (ImGui::IsItemHovered()) {
        const struct HelpTopic* t = FindHelpTopic(topic_id);
        ImGui::BeginTooltip();
        if (t) {
            ImGui::Text("Help: %s", t->title);
        } else {
            ImGui::Text("Help");
        }
        ImGui::EndTooltip();
    }
    ImGui::PopID();
}

void OpenHelpTopic(const char* topic_id) {
    strncpy(s_help_state.open_topic_id, topic_id, HELP_TOPIC_ID_LEN - 1);
    s_help_state.open_topic_id[HELP_TOPIC_ID_LEN - 1] = '\0';
    s_help_state.modal_open_requested = 1;
}

void RenderHelpModal(void) {
    if (s_help_state.modal_open_requested) {
        ImGui::OpenPopup("##HelpModal");
        s_help_state.modal_open_requested = 0;
    }

    ImGuiIO& io = ImGui::GetIO();
    ImGui::SetNextWindowPos(
        ImVec2(io.DisplaySize.x * 0.5f, io.DisplaySize.y * 0.5f),
        ImGuiCond_Always,
        ImVec2(0.5f, 0.5f)
    );
    ImGui::SetNextWindowSize(ImVec2(540.0f, 0.0f), ImGuiCond_Always);

    ImGuiWindowFlags modal_flags =
        ImGuiWindowFlags_AlwaysAutoResize |
        ImGuiWindowFlags_NoTitleBar       |
        ImGuiWindowFlags_NoMove;

    if (ImGui::BeginPopupModal("##HelpModal", NULL, modal_flags)) {
        const struct HelpTopic* topic = FindHelpTopic(s_help_state.open_topic_id);

        if (topic) {
            // Title
            ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 1.0f, 1.0f, 1.0f));
            ImGui::TextUnformatted(topic->title);
            ImGui::PopStyleColor();
            ImGui::Separator();
            ImGui::Spacing();

            // Body
            ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + 500.0f);
            ImGui::TextUnformatted(topic->body);
            ImGui::PopTextWrapPos();

            // Shortcut table
            if (topic->shortcut_count > 0) {
                ImGui::Spacing();
                ImGui::Separator();
                ImGui::TextDisabled("SHORTCUTS");
                ImGui::Spacing();
                for (int i = 0; i < topic->shortcut_count; i++) {
                    ImGui::TextDisabled("%-26s", topic->shortcuts[i].keys);
                    ImGui::SameLine();
                    ImGui::TextUnformatted(topic->shortcuts[i].description);
                }
            }

            // Doc reference footer
            if (topic->doc_ref && topic->doc_ref[0] != '\0') {
                ImGui::Spacing();
                ImGui::Separator();
                ImGui::TextDisabled("See also: docs/%s", topic->doc_ref);
            }
        } else {
            ImGui::TextDisabled("No help found.");
        }

        ImGui::Spacing();
        ImGui::Separator();
        if (ImGui::Button("Close", ImVec2(120.0f, 0.0f)) ||
            ImGui::IsKeyPressed(ImGuiKey_Escape)) {
            s_help_state.open_topic_id[0] = '\0';
            ImGui::CloseCurrentPopup();
        }

        ImGui::EndPopup();
    }
}
