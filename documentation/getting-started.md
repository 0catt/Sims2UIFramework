# Getting started

This guide makes a small window with a text and a button. When you press the button, the text changes.

## 1. Create your mod's file

Make a folder for your mod and a `.lua` file inside it:

```
Documents\EA Games\The Sims 2 Legacy\Lua\MyMod\mymod.lua
```

## 2. Paste this into it

```lua
MyMod = MyMod or {}

function MyMod.OpenWindow()
    local L = Sims2UI.Layout
    local layout = L.Window({
        width = 400,
        height = 220,
        children = {
            L.Title({ x = 20, y = 16, width = 360, height = 34, text = "My first window" }),
            L.Text({ id = "status", x = 20, y = 60, width = 360, height = 40, text = "Press the button." }),
            L.Button({ id = "hello", x = 119, y = 120, width = 162, height = 28, text = "Say hello" }),
        },
    })

    return Sims2UI.Open(layout, {
        OnClick = function(window, control)
            if control == "hello" then
                Sims2UI.SetText(window, "status", "Hello from Lua!")
            end
        end,
    })
end

RegisterCheat("mywindow", "mywindow: Opens my window.", function()
    if not Sims2UI or not Sims2UI.Layout or not Sims2UI.Available() then
        nUI.ShowTextNotification(1, "MyMod needs Sims2UIFramework.")
        return
    end
    MyMod.OpenWindow()
end)
```

## 3. Try it

Start the game (scripts are only loaded at startup), load a lot, open the cheat console with `Ctrl + Shift + C` and type:

```
mywindow
```

## How it works

### The window

`L.Window` makes a window with the game's dialog background and a Close button at the bottom. `width` and `height` are its size in pixels. The game places it in the middle of the screen.

To add the game's checkmark button next to Close, give the window `accept = "MyMod_Save"` (and optionally `acceptTip = "Save"`). Clicking it calls your `OnClick` with that name. Close still closes the window.

### Controls

Everything inside `children` is a control. Each one has a position and a size:

```lua
x = 119, y = 120, width = 162, height = 28
```

`x` and `y` are where the control's top-left corner goes, measured from the window's top-left corner. `width` and `height` are its size. All four are in pixels.

The older form still works:

```lua
area = { left, top, right, bottom }
```

Each control has its own page with its options and a small example:

| Control | Builder | Page |
|---|---|---|
| Window | `L.Window` | [Window](controls/window.md) |
| Panel | `L.Panel` | [Panel](controls/panel.md) |
| Text and Title | `L.Text`, `L.Title` | [Text](controls/text.md) |
| Button | `L.Button` | [Button](controls/button.md) |
| Toggle | `L.Toggle` | [Toggle](controls/toggle.md) |
| Checkbox | `L.Checkbox` | [Checkbox](controls/checkbox.md) |
| Radio button | `L.Radio` | [Radio button](controls/radio.md) |
| Image | `L.Image` | [Image](controls/image.md) |
| Sim thumbnail | `Sims2UI.SetSimThumbnail` | [Sim thumbnail](controls/sim-thumbnail.md) |
| List | `L.List` | [List](controls/list.md) |
| Slider | `L.Slider` | [Slider](controls/slider.md) |
| Text input | `L.Input` | [Text input](controls/input.md) |
| Number box | `L.Number` | [Number box](controls/number.md) |
| Tabs | `L.Tabs` | [Tabs](controls/tabs.md) |
| Scroll bar | `L.Scroll` | [Scroll bar](controls/scroll.md) |
| Tooltip | `L.Tip` | [Tooltip](controls/tooltip.md) |
| Stack | `L.Stack` | [Stack](controls/stack.md) |
| Group | `L.Group` | [Group](controls/group.md) |

To show a message without a window, see [Notifications](notifications.md). To show a lot's thumbnail, see [Lot Thumbnails](lot-thumbnails.md). To ask a yes/no question, see [Confirm](confirm.md).

To add an icon to the bar above the Wants panel, see [Mod bar](mod-bar.md). To add your own tab to the settings window, see [Settings](settings.md).

### Names

Give a control a name with `id` if you want to change it or react to it later:

```lua
L.Button({ id = "hello", ... })
```

The title has no name because nothing changes it.

Names only need to be different inside the same window. Another mod can use `"hello"` in its own window without any problem. The name `"close"` is taken by the Close button.

### Reacting to clicks

`Sims2UI.Open` shows the window. The table after the layout says what happens when something is used. `OnClick` runs every time a button is clicked, with the name of that button:

```lua
OnClick = function(window, control)
    if control == "hello" then
        ...
    end
end
```

### Changing the window

While the window is open you can change it, and the change shows right away:

```lua
Sims2UI.SetText(window, "status", "Hello from Lua!")
```

To add or remove controls while the window is open, see [Adding and removing controls](adding-controls.md).

To show text from the game, such as an object's string lists, see [Game text](game-text.md).

### Checking for the framework

The cheat checks that Sims2UIFramework is installed before opening the window, so players without it get a clear message instead of an error.

## Good to know

- The game uses Lua 5.0. Write `math.mod(a, b)` instead of `a % b`, and `table.getn(t)` instead of `#t`.
- After editing your file, restart the game.
- Error shows in a notification in game.
