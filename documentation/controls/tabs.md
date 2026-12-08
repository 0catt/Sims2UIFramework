# Tabs

A row of tabs over a framed area, like the Game Tip Encyclopedia. Clicking a tab shows its page.

## Options

| Option | Meaning |
|---|---|
| `id` | Name of the tab group. |
| `x`, `y` | Top-left corner of the tabs and frame. |
| `width`, `height` | Size of the whole control, tabs included. |
| `tabs` | The tabs, in order. See below. |
| `selected` | Which tab is open first. Default 1. |
| `gap` | Pixels between the tabs. Default 0. |
| `frame` | An image instead of the game's frame. |

Each tab has:

| Field | Meaning |
|---|---|
| `id` | Name of the tab. |
| `text` | The tab's caption. Text tabs are 100 x 28. |
| `image` | A four-state image instead of text, see [Button](button.md). Image tabs are 42 x 39. |
| `width`, `height` | Size of this tab, if the default doesn't fit. |
| `tip` | Tooltip. |
| `children` | The controls on this page. Their `x` and `y` start at the top-left corner of the frame. |

## Functions

- `Sims2UI.SelectTab(window, tab)` opens a tab.
- `Sims2UI.GetTab(group)` returns the name of the open tab.

## Events

- `OnTab(window, group, tab)` runs when the player opens another tab.

The controls on a page are part of the window like any other, so their events go to the window's handlers as usual. If you hide one of them with `Sims2UI.SetVisible`, it shows again when its tab is opened.

## Example

```lua
L.Tabs({ id = "pages", x = 20, y = 56, width = 400, height = 220, tabs = {
    { id = "general", text = "General", children = {
        L.Text({ x = 12, y = 12, width = 340, height = 24, text = "General settings" }),
    } },
    { id = "about", text = "About", children = {
        L.Text({ x = 12, y = 12, width = 340, height = 24, text = "MyMod 1.0" }),
    } },
} }),
```

```lua
OnTab = function(window, group, tab)
    Sims2UI.SetText(window, "status", "Opened " .. tab)
end,
```
