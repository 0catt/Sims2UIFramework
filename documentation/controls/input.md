# Text input

A box the player can type in.

## Options

| Option | Meaning |
|---|---|
| `id` | Name. |
| `x`, `y` | Top-left corner, in pixels from the window's top-left corner. |
| `width`, `height` | Size in pixels. 24 pixels high fits one line. |
| `text` | Starting text. |
| `maxLength` | Most characters allowed. Default 64. |
| `singleLine` | `false` allows several lines, with a scroll bar. |

## Functions

- `Sims2UI.GetInput(window, name)` returns what was typed.
- `Sims2UI.SetInput(window, name, text)` replaces it.

## Example

```lua
L.Input({ id = "name", x = 20, y = 60, width = 210, height = 24, text = "Type a name" }),
L.Button({ id = "ok", x = 20, y = 96, width = 162, height = 28, text = "Use name" }),
```

```lua
OnClick = function(window, control)
    if control == "ok" then
        Sims2UI.SetText(window, "status", "Hi " .. Sims2UI.GetInput(window, "name"))
    end
end,
```
