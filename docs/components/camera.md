# Camera Component

Makes an entity a level camera. Press **F1** to switch between the editor camera and this level camera.

## Camera Modes

| Mode | Description |
|------|-------------|
| Free | Flies freely; direction and movement controlled by input |
| Orbital | Orbits around a target entity at a fixed distance |
| Follow | Smoothly follows a target entity from behind |
| Fixed | Stationary; only FOV and clipping planes apply |

## Fields

| Field | Description |
|-------|-------------|
| Mode | Camera mode (see above) |
| FOV | Field of view in degrees (typically 60–90) |
| Near | Near clipping plane (keep as large as practical to preserve depth precision) |
| Far | Far clipping plane |
| Target Entity | For Orbital and Follow modes: the entity to orbit/follow |
| View Offset | Offset from the target's position to look at |
| Look-at Offset | Offset applied to the look-at point |

## Camera Rig Component

For advanced camera behavior (smoothing, spring damping, collision avoidance), use the **Camera Rig** component alongside the Camera component. It provides 7 modules that can be enabled independently.

## Shortcuts

| Key | Action |
|-----|--------|
| `F1` | Toggle editor / level camera |

## See Also

- [Debug Panel — Camera Tab](../level_editor/debug_panel.md)
- [Overview — Editor vs Level Camera](../getting_started/overview.md)
