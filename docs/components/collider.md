# Collider Component

Defines a collision or trigger volume for physics detection.

## Shape Types

| Shape | Parameters | Use Case |
|-------|-----------|----------|
| Box | Half-extents XYZ | Rectangular objects, walls, floors |
| Sphere | Radius | Rounded objects, projectiles |
| Capsule | Radius + Height | Characters, upright cylinders |

The shape is axis-aligned and positioned relative to the entity's Transform.

## Fields

| Field | Description |
|-------|-------------|
| Shape | Box, Sphere, or Capsule |
| Is Trigger | If checked, overlaps fire trigger events but cause no physical response |
| Offset | XYZ offset from the entity's Transform position |
| Half Extents / Radius / Height | Shape size parameters (vary by shape type) |

## Trigger vs Solid

- **Solid** (Is Trigger unchecked): blocks movement and fires Collision events.
- **Trigger** (Is Trigger checked): passes through but fires TriggerEnter / TriggerExit / TriggerStay events via the event system.

Triggers are commonly used for pickup zones, damage areas, and level transitions.

## See Also

- [Transition Component](transition.md) (uses triggers for level changes)
- [Script Component](script.md) (scripts can respond to collision events)
