# Transform Component

Every entity has a Transform. It is the only component that cannot be removed.

## Fields

| Field | Type | Description |
|-------|------|-------------|
| Position | XYZ float | World-space position (or parent-relative when parented) |
| Rotation | XYZ float (degrees) | Euler angles in degrees, applied as YXZ order |
| Scale | XYZ float | Local scale per axis |

## Parented Entities

When an entity has a parent, the Transform values shown in the Properties panel are **relative to the parent's transform**. The world-space (absolute) values are computed from the hierarchy and stored in the `HierarchyComponent` cache.

## Editing

- Use the **Move** (`W`), **Rotate** (`E`), and **Scale** (`R`) tools to edit interactively with gizmos in the viewport.
- Type values directly into the XYZ fields in the Properties panel.

## Undo

All transform changes are recorded in the undo history (up to 50 actions). Press `Ctrl+Z` to undo, `Ctrl+Y` to redo.

## See Also

- [Properties Panel](../level_editor/properties.md)
- [Toolbar](../level_editor/toolbar.md)
