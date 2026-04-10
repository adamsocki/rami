# Debug Panel

The Debug Panel provides runtime diagnostic information and overlay controls. Toggle it with **F3**.

## Camera Tab

Shows the state of both the editor camera and the level camera:
- **Position** (XYZ)
- **Direction** (forward vector)
- **Yaw / Pitch** (degrees)

Buttons:
- **Reset Editor Camera** — returns the editor camera to the world origin.
- **Teleport to Level Camera** — moves the editor camera to the level camera's current position.

Press **F1** to switch between the editor camera and the level camera.

## Entities Tab

Shows:
- Total entity count
- Active entity count
- Selected entity info: name, ID, role, component mask
- **Jump to Selected** button — moves the editor camera to focus on the selected entity

## Rendering Tab

Shows per-frame rendering statistics:
- Draw call count
- Instance count
- Mesh count
- Approximate GPU memory usage

## Visuals Tab

Toggles debug overlay rendering:

| Toggle | Description |
|--------|-------------|
| Grid | World grid (XZ plane) |
| Axes | World X/Y/Z axis lines at origin |
| Entity Markers | Dot markers at entity positions |
| Bounding Boxes | Wireframe collider/bounds overlays |
| Camera Frustum | Visualize the level camera's view frustum |
| Light Gizmos | Show light source position and direction |

Also includes grid color and cell size settings.

## Shortcuts

| Key | Action |
|-----|--------|
| `F1` | Toggle editor / level camera |
| `F3` | Toggle Debug Panel |

## See Also

- [Overview — Editor vs Level Camera](../getting_started/overview.md)
- [Camera Component](../components/camera.md)
