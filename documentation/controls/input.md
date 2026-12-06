# Text input

A box the player can type in.

## Options

| Option | Meaning |
|---|---|
| `id` | Name. |
| `area` | `{ left, top, right, bottom }`. 24 pixels high fits one line. |
| `text` | Starting text. |
| `maxLength` | Most characters allowed. Default 64. |
| `singleLine` | `false` allows several lines, with a scroll bar. |

## Functions

- `Sims2UI.GetInput(window, name)` returns what was typed.
- `Sims2UI.SetInput(window, name, text)` replaces it.

## Example

```lua
L.Input({ id = "name", area = { 20, 60, 230, 84 }, text = "Type a name" }),
L.Button({ id = "ok", area = { 20, 96, 182, 124 }, text = "Use name" }),
```

```lua
OnClick = function(window, control)
    if control == "ok" then
        Sims2UI.SetText(window, "status", "Hi " .. Sims2UI.GetInput(window, "name"))
    end
end,
```
