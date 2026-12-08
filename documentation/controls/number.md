# Number box

A small number box with up and down arrows

## Options

| Option | Meaning |
|---|---|
| `id` | Name. |
| `x`, `y` | Top-left corner of the box. The arrows sit to its right. |
| `width` | Width of the box. Default 44. |
| `min`, `max` | Range. Default 0 to 100. |
| `step` | How much each arrow click changes the number. Default 1. |
| `value` | Starting value. Default `min`. |
| `tip` | Tooltip for the arrows. |


## Functions

- `Sims2UI.GetNumber(window, name)` returns the number, always inside the range.
- `Sims2UI.SetNumber(window, name, value)` sets it.

## Events

- `OnChange(window, name, value)` runs when an arrow changes the number.

## Example

```lua
L.Number({ id = "hours", x = 20, y = 70, min = 1, max = 12, value = 3 }),
```

```lua
OnChange = function(window, control, value)
    if control == "hours" then
        Sims2UI.SetText(window, "status", value .. " hours")
    end
end,
```
