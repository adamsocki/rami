# Toolbar

The Toolbar provides tool selection, snapping controls, and script reload.

## Transform Tools

| Button | Key | Description |
|--------|-----|-------------|
| Select | `Q` or `1` | Click entities to select them. Hold Ctrl to multi-select. |
| Move | `W` or `2` | Drag the XYZ gizmo handles to translate the selected entity. |
| Rotate | `E` or `3` | Drag the rotation rings to rotate the selected entity. |
| Scale | `R` or `4` | Drag the scale handles to resize the selected entity. |

## Snap to Grid

When enabled, Move and Scale operations snap to increments of the **Grid Size** value (adjustable with the slider, range 0.1–5.0 units).

Snapping affects viewport gizmo dragging only — typing values directly in the Properties panel is always freeform.

## Scripts

The Scripts section shows a **Reload Scripts** button. It becomes active when script source files have been modified since the last reload.

Click it after editing any `.cpp` or `.lua` script files in `src/scripts/` to hot-reload them without restarting the engine.

## See Also

- [Keyboard Shortcuts](../shortcuts/keyboard_shortcuts.md)
- [Entity List](entity_list.md)
- [Properties Panel](properties.md)
