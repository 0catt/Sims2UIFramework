# Window

The window itself, with the game's dialog background. It holds every other control.

## Options

| Option | Meaning |
|---|---|
| `width`, `height` | Size in pixels. The game places the window in the middle of the screen. |
| `children` | The controls inside the window. |
| `close` | Set to `false` to leave out the Close button. |
| `accept` | Adds the game's checkmark button next to Close, with this name. |
| `acceptTip` | Tooltip for the checkmark. Default `"Accept"`. |

## Functions

- `Sims2UI.Open(layout, handlers)` shows the window. It returns `nil` and a reason if it could not open.
- `Sims2UI.Close(window)` closes it.

## Events

- `OnOpen(window)` runs once the window is shown. Fill lists and set values here.
- `OnClick(window, name)` runs for the checkmark, with the name you gave in `accept`.

## Example

```lua
local L = Sims2UI.Layout
local layout = L.Window({
    width = 400,
    height = 200,
    accept = "MyMod_Save",
    acceptTip = "Save",
    children = {
        L.Title({ area = { 20, 16, 380, 50 }, text = "Settings" }),
    },
})

Sims2UI.Open(layout, {
    OnClick = function(window, control)
        if control == "MyMod_Save" then
            Sims2UI.Close(window)
        end
    end,
})
```
