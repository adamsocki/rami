# Components

Components attach data and behavior to entities. Each entity stores a bitmask of which components it has, allowing O(1) component presence checks.

## Component Types

| Component | Description |
|-----------|-------------|
| [Transform](transform.md) | Position, rotation, scale (every entity has one) |
| [Render](render.md) | Attach a 3D model for rendering |
| [Collider](collider.md) | Collision or trigger volume |
| [Camera](camera.md) | Level camera with four modes |
| [Script](script.md) | Attach scripts with parameters |
| [Spawn Point](spawnpoint.md) | Named spawn location for entities |
| [Transition](transition.md) | Trigger a level transition |
| [Light](light.md) | Directional, point, or spot light |

## Adding / Removing Components

In the **Properties** panel, scroll to the bottom and click **Add Component**. To remove a component, click the `...` menu on its header and choose **Delete**.

## Enabled State

Each component has an enable checkbox. A disabled component remains attached but is ignored by its system (e.g. a disabled Collider does not participate in physics).

## Entity Roles and Valid Components

Entity roles restrict which components can be attached:

| Role | Typical Components |
|------|--------------------|
| Scene | Transform, Render, Light, Camera |
| Prop | Transform, Render, Collider |
| Character | Transform, Render, Collider, Script, Camera |
| System | Transform, Script, SpawnPoint, Transition |

## See Also

- [Properties Panel](../level_editor/properties.md)
- [Entity List](../level_editor/entity_list.md)
