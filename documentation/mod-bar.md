# Mod bar

A universal mod bar so modders can use it to trigger specific UI's or events in game. The modbar is shown by default. Can be hidden in the .ini file (modsettings.ini) or by typing mod bar in the cheats bar.

## Adding an icon

The mod bar receives icons, either existing in game icons (check [Image](controls/image.md) for more info) or PNGs. The icons need to be 4 state icons like the in game ones. 

Put your button in `Sims2UIBarQueue`. 

```lua
Sims2UIBarQueue = Sims2UIBarQueue or {}
table.insert(Sims2UIBarQueue, {
    id = "mymod",
    image = "MyMod/assets/icon.png",
    tip = "MyMod",
    onClick = function()
        MyMod_TogglePanel()
    end,
})
```

| Field | Meaning |
|---|---|
| `id` | A unique name. Adding the same id again replaces the button and keeps its place. |
| `image` | The icon: a file in the `Lua` folder or a game image `"{group,instance}"`. |
| `tip` | Tooltip. |
| `onClick` | Runs when the icon is clicked. |
| `order` | Position on the bar. Lower comes first. Default 100. |

Once the framework is loaded you can also call `Sims2UI.AddBarButton(button)` with the same fields.

## The icon image

Four 30x30 states side by side, 120x30 in all, in the order the [Button](controls/button.md) page lists. A file icon with another size shows a notification when it's added.

## Functions

- `Sims2UI.AddBarButton(button)` adds or replaces an icon.
- `Sims2UI.RemoveBarButton(id)` removes it.
- `Sims2UI.SetBarButton(id, state)` changes an icon. `state` can have:
  - `enabled = false` greys it out and ignores clicks.
  - `selected = true` keeps it highlighted, for example while your panel is open.
  - `tip` changes the tooltip.

## Example

An icon that opens a panel and stays highlighted while it's open:

```lua
function MyMod_TogglePanel()
    if MyModPanel then
        Sims2UI.ClosePanel(MyModPanel)
        MyModPanel = nil
        Sims2UI.SetBarButton("mymod", { selected = false })
        return
    end
    local L = Sims2UI.Layout
    MyModPanel = Sims2UI.OpenPanel(L.Panel({
        width = 220,
        height = 60,
        children = {
            L.Text({ x = 12, y = 18, width = 196, height = 24, text = "Hello from MyMod" }),
        },
    }), {}, {
        modes = { Sims2UI.Mode.Live },
        attach = Sims2UI.Attach.Wants,
        anchor = Sims2UI.Anchor.Top,
        y = 50,
    })
    Sims2UI.SetBarButton("mymod", { selected = true })
end

Sims2UIBarQueue = Sims2UIBarQueue or {}
table.insert(Sims2UIBarQueue, {
    id = "mymod",
    image = "MyMod/assets/icon.png",
    tip = "MyMod",
    onClick = function()
        MyMod_TogglePanel()
    end,
})
```

A complete mod that adds an icon and opens a window: [TestModLua](examples/TestModLua/testmod.lua). Copy its folder into the `Lua` folder to try it.

## Turning the bar off

- The `modbar` cheat hides or shows the bar until the game closes.
- To turn it off for good, untick "Show the mod bar" in the [settings](settings.md) window, or set `modbar = off` under `[sims2uiframework]` in `Lua/Sims2UIFramework/modsettings.ini`. The `modbar` cheat still brings it back for the current game.
