# Level Settings

The Level Settings panel controls properties that apply to the entire level.

## Name vs ID

- **Name** — Human-readable label shown in the Project Explorer. Can contain spaces.
- **ID** — A unique string identifier used by the [Transition component](../components/transition.md) to reference this level from other levels. Keep it short and unique (e.g. `"level_01"`).

## Background

- **Background Color** — The clear color shown behind all geometry.
- **Skybox** — Select a skybox preset from the dropdown, or leave empty for a solid color background.

## Gravity

Sets the global gravity vector applied to all physics objects in the level. Default is `(0, -9.8, 0)` (downward).

## Statistics

The bottom of the panel shows read-only statistics:
- Total entity count
- Active entity count
- Component counts by type

## See Also

- [Project Explorer](project_explorer.md)
- [Transition Component](../components/transition.md)
- [Spawn Point Component](../components/spawnpoint.md)
