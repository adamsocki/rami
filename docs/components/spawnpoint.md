# Spawn Point Component

Marks an entity as a named spawn location.

## Fields

| Field | Description |
|-------|-------------|
| Spawn Tag | A string identifier for this spawn point (e.g. `"entrance"`, `"respawn"`) |
| Spawn On Load | If checked, entities associated with this spawn point appear automatically when the level loads |

## How Spawn Points Work

Spawn points are referenced by their **Spawn Tag** string. Other systems reference spawn points by tag:

- The **Transition component** on a door entity specifies a `Target Spawn` tag — when the transition fires, the player appears at the spawn point with that tag in the target level.
- The spawn tag must exactly match between the Transition's target and the Spawn Point's tag.

## Multiple Spawn Points

A level can have multiple spawn points with different tags. For example:
- `"entrance"` — where the player arrives from the previous level
- `"respawn"` — where the player reappears after dying
- `"secret_path"` — for alternate entrances

## See Also

- [Transition Component](transition.md)
- [Level Settings](../level_editor/level_settings.md)
