# Toggle

A wide button that stays pressed in or out when clicked.

## Options

`id`, `x`, `y`, `width`, `height`, `text` and `tip`, like a [Button](button.md).

## Functions

- `Sims2UI.GetChecked(window, name)` returns `true` when it is pressed in.
- `Sims2UI.SetChecked(window, name, on)` presses it in or out.

## Events

- `OnClick(window, name)` runs when it is clicked.
- `OnCheck(window, name, value)` runs when it changes, with `1` for in and `0` for out.

## Example

```lua
L.Toggle({ id = "music", x = 20, y = 60, width = 162, height = 28, text = "Music" }),
```

```lua
OnCheck = function(window, control, value)
    if control == "music" then
        Sims2UI.SetText(window, "status", value == 1 and "Music on" or "Music off")
    end
end,
```
