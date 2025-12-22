# Level Editor Roadmap & Architecture Guide

## 1. Executive Summary
The current level editor provides a solid foundation with basic entity management, property editing, and project organization. However, to reach professional standards (comparable to Unity or Godot) and maximize developer productivity, we need to evolve the architecture to support more complex interactions, hierarchical data, and visual tooling.

## 2. Architectural Improvements

### 2.1. Component Metadata System
**Current State:** `RenderPropertyPanel` manually checks for each component type and hardcodes the UI widgets.
**Recommendation:** Implement a metadata/reflection-like system for components.
- **Structure:** Define a `ComponentDescriptor` struct containing the component name, size, and a list of `PropertyDescriptor`s (name, type, offset).
- **Benefit:** The UI can automatically generate property inspectors for any component, including new ones, without modifying `editor_ui.cpp`.

### 2.2. Scene Graph (Hierarchy)
**Current State:** Entities are a flat list.
**Recommendation:** Implement a parent-child relationship system.
- **Data:** Add `parent_id` and `first_child_id` / `next_sibling_id` to `LEEntity`.
- **Logic:** Transform updates must propagate from parent to children (local vs. world space transforms).
- **UI:** Update `RenderEntityListPanel` to use `ImGui::TreeNode` recursively.

### 2.3. Robust Command Pattern (Undo/Redo)
**Current State:** Basic state snapshots for specific actions.
**Recommendation:** Formalize the Command Pattern.
- **Structure:** Create an abstract `EditorCommand` interface with `Execute()` and `Undo()` functions.
- **Commands:** `CmdMoveEntity`, `CmdDeleteEntity`, `CmdChangeProperty`, `CmdReparent`.
- **Benefit:** Handles complex multi-step operations and memory management more cleanly.

### 2.4. Selection System Upgrade
**Current State:** Simple ID tracking.
**Recommendation:** robust `SelectionContext`.
- **Features:** Support mixed-type selection, "active" vs "selected" (for pivot point logic), and sub-object selection (e.g., selecting a specific mesh face or bone in the future).

## 3. UX & Workflow Enhancements

### 3.1. 3D Manipulation Gizmos
**Current State:** Keyboard shortcuts and property panel typing.
**Recommendation:** Integrate **ImGuizmo**.
- **Implementation:** Overlay 3D handles for Translation, Rotation, and Scaling directly in the viewport.
- **Features:** World/Local space toggle, snapping (already partially in state, needs visual integration).

### 3.2. Drag & Drop Workflow
**Current State:** Dropdowns and text fields for asset paths.
**Recommendation:** Full Drag & Drop support.
- **Assets -> Scene:** Drag a model from Asset Browser to Viewport to instantiate.
- **Assets -> Properties:** Drag a texture/script from Asset Browser to a property slot.
- **Hierarchy:** Drag entities to reparent them.

### 3.3. Customizable Layout (Docking)
**Current State:** Fixed windows or floating windows.
**Recommendation:** Enable ImGui Docking.
- **Setup:** Create a root dockspace node. Allow users to rearrange panels (Scene, Inspector, Console, Asset Browser) and save the layout to `imgui.ini`.

### 3.4. Visual Feedback
- **Selection Outline:** Render a stencil outline or wireframe overlay for selected entities.
- **Grid:** Infinite grid with adaptive spacing (fades out at distance).
- **Debug Icons:** Billboards for non-visible entities (Lights, Cameras, SpawnPoints) so they can be clicked in the viewport.

## 4. Advanced Features

### 4.1. Prefab / Template System
**Goal:** Reusability.
- **Implementation:** Save entity hierarchies to a `.prefab` (JSON) file.
- **Instantiation:** Spawning a prefab creates entities linked to that file.
- **Overrides:** Store only the *diff* against the prefab (e.g., different position or color) so changes to the prefab asset propagate to instances.

### 4.2. Visual Scripting / Logic Graph
**Goal:** Accessible game logic.
- **Tool:** Node-based editor (using `imgui-node-editor`).
- **Nodes:** Events (OnStart, OnCollision), Actions (Move, PlaySound), Conditions.
- **Backend:** Compile graph to bytecode or interpret at runtime.

### 4.3. Terrain & Tilemap Tools
**Goal:** World building.
- **Heightmap Editor:** Brushes for raising/lowering terrain, painting textures.
- **Tilemap:** Grid-based painting for 2D or 3D block levels (like Minecraft or old-school RPGs).

### 4.4. Animation Timeline
**Goal:** Cutscenes and complex movement.
- **Sequencer:** Keyframe properties (position, color, light intensity) over time.
- **Curve Editor:** Bezier curves for smooth transitions.

## 5. Implementation Roadmap

### Phase 1: Core UX (Immediate Value)
1.  **ImGuizmo Integration:** Visual transform tools.
2.  **Drag & Drop:** Asset to scene, asset to property.
3.  **Visual Polish:** Selection outlines and component icons (billboards).

### Phase 2: Architecture Refactor
1.  **Scene Graph:** Implement parent-child hierarchy.
2.  **Component Metadata:** Refactor property panel to be data-driven.
3.  **Prefab System:** Basic save/load of entity templates.

### Phase 3: Advanced Tooling
1.  **Visual Scripting:** Node editor integration.
2.  **Terrain System:** Heightmap and painting tools.
3.  **Animation Sequencer:** Timeline for cutscenes.

## 6. Technical Recommendations (C-Style)

While we are using C++, the project follows C-style patterns.
- **V-Tables:** For the Command pattern, use function pointers in structs (manual v-tables) or simple tagged unions if the command types are limited.
- **Data-Oriented:** Keep the Scene Graph flat in memory (arrays) but logical in structure (indices) to maintain cache locality.
- **Immediate Mode:** Stick to ImGui for all editor tools; it's efficient and fits the architecture perfectly.
