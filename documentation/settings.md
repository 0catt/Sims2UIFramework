# Settings

The gear on the mod bar opens the settings window. Each mod can add its own tab to it. The first tab is always Sims2UIFramework's.

Saves occur on confirm only

## Adding a tab

Put your page in `Sims2UISettingsQueue`.

```lua
Sims2UISettingsQueue = Sims2UISettingsQueue or {}
table.insert(Sims2UISettingsQueue, {
    id = "mymod",
    title = "My Mod",
    icon = "MyMod/assets/icon.png",
    controls = function(L, width)
        return {
            L.Title({ x = 16, y = 10, width = width - 32, height = 30, text = "My Mod" }),
            L.Text({ x = 16, y = 52, width = 300, height = 24, text = "How many times to say Hi" }),
            L.Number({ id = "myModCount", x = 330, y = 52, min = 1, max = 5,
                value = Sims2UI.GetModSetting("mymod", "count", 1) }),
        }
    end,
    save = function(window)
        Sims2UI.SetModSetting("mymod", "count", Sims2UI.GetNumber(window, "myModCount"))
    end,
})
```

| Field | Meaning |
|---|---|
| `id` | A unique name. Adding the same id again replaces the tab. |
| `title` | The tab's tooltip, and its text when there's no icon. |
| `icon` | Optional. A 4 state image, like the mod bar icons. |
| `iconWidth`, `iconHeight` | Size of one icon state. Default 30x30. |
| `controls` | Returns the tab's controls. Runs each time the window opens. `width` is the page width. Positions start at the page's top-left corner. |
| `save` | Runs when the checkmark is clicked. Read your controls and save them here. |
| `handlers` | Optional. The usual [events](controls/window.md), for buttons that do something straight away. Every tab gets every event, so check your control names. |

Once the framework is loaded you can also call `Sims2UI.AddSettings(page)` with the same fields.

Give your controls names no other mod will use, like `myModCount` rather than `count`.

## Saving values

Every mod saves to one shared file, `Lua/Sims2UIFramework/modsettings.ini`, with a section per mod:

```ini
[mymod]
count = 3
```

- `Sims2UI.GetModSetting(mod, key, default)` returns the saved value, or `default` if there is none. The value has the same type as `default`: a number default gives a number, `true` or `false` gives a boolean. Without a default you get the text.
- `Sims2UI.SetModSetting(mod, key, value)` saves a value and writes the file straight away.

Mod and key names ignore case. Releases don't ship this file, so updating a mod never resets its settings.

The file is read once. If you edit it by hand while the game runs, use `reloadlua`.

## The framework's settings

These are in the `[sims2uiframework]` section:

| Key | Meaning | Default |
|---|---|---|
| `modbar` | `off` hides the mod bar. Also the "Show the mod bar" checkbox. | `on` |
| `notificationseconds` | How long notifications stay on screen. `0` keeps them until clicked. | `30` |
| `debug` | `true` shows the Debugging buttons in the settings window. Only in this file. | `false` |
| `settingswidth`, `settingsheight` | Size of the settings window. | `720`, `580` |
