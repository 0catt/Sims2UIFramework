# Slider

The game's horizontal slider.

## Options

| Option | Meaning |
|---|---|
| `id` | Name. |
| `x`, `y` | Top-left corner, in pixels from the window's top-left corner. |
| `width`, `height` | Size in pixels. 12 pixels high fits the game's slider. |
| `min`, `max` | Range. Default 0 to 100. |
| `value` | Starting value. |

## Functions

- `Sims2UI.GetValue(window, name)` returns the value.
- `Sims2UI.SetValue(window, name, value)` moves it.
- `Sims2UI.SetRange(window, name, min, max)` changes the range.

## Events

- `OnChange(window, name, value)` runs while it moves.
- `OnRelease(window, name, value)` runs when the player lets go.

## Example

```lua
L.Slider({ id = "volume", x = 20, y = 70, width = 250, height = 12, min = 0, max = 10, value = 5 }),
```

```lua
OnRelease = function(window, control, value)
    Sims2UI.SetText(window, "status", "Volume " .. value)
end,
```
