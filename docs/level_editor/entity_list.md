# Entity List

The Entity List displays all entities in the loaded level as a hierarchy tree.

## Selecting Entities

- **Left-click** an entity to select it (clears previous selection).
- **Ctrl+Click** to add an entity to a multi-selection.
- **Right-click** an entity for the context menu (duplicate, delete, focus camera).

The selected entity's data appears in the **Properties** panel.

## Filtering

- **Search bar** — Type to filter entities by name. Matches are shown regardless of hierarchy depth.
- **Role Filter** — Check the box and pick a role (Scene, Prop, Character, System) to show only entities of that type.

## Hierarchy

Entities are displayed with indentation showing parent–child relationships. Click the disclosure arrow to collapse/expand a parent.

### Reparenting

Drag an entity and drop it onto another to make it a child of that entity. The child's world transform is preserved during reparenting.

Drag to the **"Drop to Unparent"** zone at the bottom of the list to remove an entity from its parent (making it a root entity).

## Creating and Deleting

- Click **+** (or right-click in empty space) to create a new entity.
- Press `Delete` or `Backspace` to delete the selected entity.
- Press `Ctrl+D` to duplicate the selected entity.

## Shortcuts

| Key | Action |
|-----|--------|
| `Delete` / `Backspace` | Delete selected entity |
| `Ctrl+D` | Duplicate selected entity |
| `Ctrl+Click` | Add to multi-selection |

## See Also

- [Properties Panel](properties.md)
- [Toolbar](toolbar.md)
