# List

A list box with a scroll bar. The player picks one line.

## Options

| Option | Meaning |
|---|---|
| `id` | Name. |
| `x`, `y` | Top-left corner, in pixels from the window's top-left corner. |
| `width`, `height` | Size in pixels. |

## Functions

Lines are counted from 1.

- `Sims2UI.ListAdd(window, name, text)` adds a line at the end.
- `Sims2UI.ListClear(window, name)` removes every line.
- `Sims2UI.ListCount(window, name)` returns the number of lines.
- `Sims2UI.ListGetSelected(window, name)` returns the picked line, or `nil`.
- `Sims2UI.ListSetSelected(window, name, line)` picks a line.

## Events

- `OnSelect(window, name, line)` runs when the player picks a line.

## Example

```lua
L.List({ id = "colors", x = 20, y = 60, width = 210, height = 120 }),
```

```lua
OnOpen = function(window)
    Sims2UI.ListAdd(window, "colors", "Red")
    Sims2UI.ListAdd(window, "colors", "Blue")
    Sims2UI.ListSetSelected(window, "colors", 1)
end,
OnSelect = function(window, control, line)
    Sims2UI.SetText(window, "status", "Picked line " .. line)
end,
```
