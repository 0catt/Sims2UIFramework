# Scroll bar

The game's vertical scroll bar, like the one in the Credits window. The mouse wheel works over it and over its `area`.

The scroll bar only reports a value. Your code moves or shows the controls it scrolls. The game can't clip controls at an edge, so hide the ones that don't fit instead.

## Options

| Option | Meaning |
|---|---|
| `id` | Name. |
| `x`, `y` | Top-left corner, in pixels from the window's top-left corner. |
| `height` | Height in pixels. The bar is always 12 pixels wide, like all of the game's vertical bars. |
| `area` | `{ x, y, width, height }` where the mouse wheel scrolls it, usually the part of the window it scrolls. Default: the bar itself. |
| `step` | How much one wheel notch changes the value. Default 1. |
| `visible` | `false` hides it at the start. |

## Functions

- `Sims2UI.SetupScroll(window, name, total, shown, value)` sets the size of what it scrolls and how much fits at once. The value goes from 0 to `total - shown`. Call it in `OnOpen` and whenever the content changes.
- `Sims2UI.SetVisible(window, name, visible)` shows or hides it, for example when everything fits.

## Events

- `OnChange(window, name, value)` runs while it moves, from dragging, the arrows or the mouse wheel.
- `OnScrollEnd(window, name, value)` runs when the player lets go.

## Example

Ten rows of text, six shown at a time, scrolled one row per step:

```lua
L.Scroll({ id = "rowsScroll", x = 300, y = 60, height = 168, step = 1,
    area = { x = 20, y = 60, width = 292, height = 168 } }),
```

```lua
OnOpen = function(window)
    Sims2UI.SetupScroll(window, "rowsScroll", 10, 6, 0)
end,
OnChange = function(window, control, value)
    if control == "rowsScroll" then
        for row = 1, 6 do
            Sims2UI.SetText(window, "row" .. row, "Row " .. (row + value))
        end
    end
end,
```

For a tab page that's too tall, use `scroll = true` on [Tabs](tabs.md) instead. It does all of this for you.
