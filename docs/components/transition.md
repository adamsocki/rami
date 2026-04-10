# Transition Component

Triggers a level transition when a player enters the entity's collider.

## Fields

| Field | Description |
|-------|-------------|
| Target Level | The **Level ID** string of the destination level (set in that level's Level Settings) |
| Target Spawn | The spawn tag in the target level where the player should appear |
| Requires Input | If checked, the player must press an action button while inside the collider to trigger the transition |

## Setup Checklist

1. Add a **Collider** component to the same entity (typically with Is Trigger enabled).
2. Set **Target Level** to the `ID` field of the destination level (not its name).
3. Set **Target Spawn** to the `Spawn Tag` of a Spawn Point entity in the destination level.
4. In the destination level, make sure a Spawn Point entity has a matching tag.

## Example

- Door entity in `level_01` has a Transition with `Target Level = "level_02"` and `Target Spawn = "entrance"`.
- `level_02` has a Spawn Point entity with tag `"entrance"`.
- When the player walks through the door, they appear at the entrance of level 2.

## See Also

- [Spawn Point Component](spawnpoint.md)
- [Level Settings — Level ID](../level_editor/level_settings.md)
- [Collider Component](collider.md)
