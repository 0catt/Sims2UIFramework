# Checkbox

The game's small checkbox. It has no text of its own, so put a [Text](text.md) next to it.

## Options

| Option | Meaning |
|---|---|
| `id` | Name. |
| `area` | `{ left, top, right, bottom }`. 20 × 14 fits the game's checkbox image. |
| `tip` | Tooltip. |

## Functions

- `Sims2UI.GetChecked(window, name)` returns `true` when it is checked.
- `Sims2UI.SetChecked(window, name, checked)` checks or unchecks it.

## Events

- `OnCheck(window, name, value)` runs when it changes, with `1` for checked and `0` for unchecked.

## Example

```lua
L.Checkbox({ id = "autosave", area = { 20, 64, 40, 78 } }),
L.Text({ area = { 46, 58, 300, 84 }, text = "Save automatically" }),
```

```lua
OnOpen = function(window)
    Sims2UI.SetChecked(window, "autosave", true)
end,
```
