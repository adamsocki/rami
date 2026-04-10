# Properties Panel

The Properties panel shows and edits all data for the selected entity.

## Entity Header

At the top:
- **Name** — The entity's display name. Must be unique.
- **Tag** — A shared string label. Multiple entities can have the same tag.
- **Role** — Scene, Prop, Character, or System. Determines which components are valid.
- **Active** checkbox — Enables or disables the entity at runtime.
- **Persistent** checkbox — If checked, the entity survives level transitions.
- **Parent** — Shows the current parent entity. Click **Clear** to unparent.

## Component List

Each attached component appears as a collapsible section with:
- A **checkbox** to enable/disable the component without removing it.
- A **collapsing header** — click to expand/collapse the component's fields.
- A **`...` menu** (kebab) on the right — contains Delete and **Help...** options.

## Adding Components

Scroll to the bottom of the panel and click **Add Component**. A popup lists all available component types. Selecting one attaches it to the entity.

Duplicate components are not allowed (each entity can have at most one of each type).

## Undo / Redo

All property changes (transform values, component fields, entity name, etc.) are recorded in the undo history.

| Key | Action |
|-----|--------|
| `Ctrl+Z` | Undo |
| `Ctrl+Y` | Redo |

## See Also

- [Components](../components/README.md)
- [Entity List](entity_list.md)
- [Undo / Redo](../getting_started/overview.md)
