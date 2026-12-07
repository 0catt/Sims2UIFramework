# Radio button

The game's round radio button. Radio buttons with the same `group` work together: picking one unpicks the others. Like the [Checkbox](checkbox.md), it has no text of its own, so put a [Text](text.md) next to it.

## Options

| Option | Meaning |
|---|---|
| `id` | Name. |
| `group` | Name of the group it belongs to. |
| `x`, `y` | Top-left corner, in pixels from the window's top-left corner. |
| `width`, `height` | Size in pixels. 20 × 15 fits the game's radio image. |
| `tip` | Tooltip. |

## Functions

- `Sims2UI.SelectRadio(window, name)` picks it and unpicks the rest of its group.
- `Sims2UI.GetRadio(window, group)` returns the name of the picked one, or `nil` if none is.

## Events

- `OnCheck(window, name, 1)` runs for the one that was picked.

## Example

```lua
L.Radio({ id = "small", group = "size", x = 20, y = 64, width = 20, height = 15 }),
L.Text({ x = 46, y = 58, width = 150, height = 26, text = "Small" }),
L.Radio({ id = "large", group = "size", x = 20, y = 90, width = 20, height = 15 }),
L.Text({ x = 46, y = 84, width = 150, height = 26, text = "Large" }),
```

```lua
OnOpen = function(window)
    Sims2UI.SelectRadio(window, "small")
end,
OnCheck = function(window, control)
    if control == "small" or control == "large" then
        Sims2UI.Notify("Size: " .. control)
    end
end,
```
