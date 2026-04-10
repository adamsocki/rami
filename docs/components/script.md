# Script Component

Binds one or more scripts to an entity.

## How Scripts Work

Scripts are registered in `src/scripts/` and appear in the script dropdown inside the component. Each entity can have a Script component with multiple script instances attached.

Each script instance can define **parameters** (strings, numbers, booleans, entity references). These parameters appear in the Properties panel when the script is selected and can be edited without recompiling.

## Reloading Scripts

After editing script source files, click the **Reload Scripts** button in the [Toolbar](../level_editor/toolbar.md). The button becomes active when the engine detects that script files have changed.

## Script Parameters

Parameters are key-value pairs defined by the script's registration. Supported types vary by script — hover over a parameter label in the Properties panel to see its description.

## See Also

- [Toolbar — Scripts Section](../level_editor/toolbar.md)
- [Properties Panel](../level_editor/properties.md)
