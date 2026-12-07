# Checkbox

The game's small checkbox. It has no text of its own, so put a [Text](text.md) next to it.

## Options

| Option | Meaning |
|---|---|
| `id` | Name. |
| `x`, `y` | Top-left corner, in pixels from the window's top-left corner. |
| `width`, `height` | Size in pixels. 20 × 14 fits the game's checkbox image. |
| `tip` | Tooltip. |

## Functions

- `Sims2UI.GetChecked(window, name)` returns `true` when it is checked.
- `Sims2UI.SetChecked(window, name, checked)` checks or unchecks it.

## Events

- `OnCheck(window, name, value)` runs when it changes, with `1` for checked and `0` for unchecked.

## Example

```lua
L.Checkbox({ id = "autosave", x = 20, y = 64, width = 20, height = 14 }),
L.Text({ x = 46, y = 58, width = 254, height = 26, text = "Save automatically" }),
```

```lua
OnOpen = function(window)
    Sims2UI.SetChecked(window, "autosave", true)
end,
```
