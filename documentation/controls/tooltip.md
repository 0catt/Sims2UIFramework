# Tooltip

A tooltip on top of something that has none, like an image. In the game, only buttons show tooltips, so this is an invisible, silent button laid over the area.

## Options

| Option | Meaning |
|---|---|
| `id` | Name. |
| `x`, `y` | Top-left corner, in pixels from the window's top-left corner. |
| `width`, `height` | Size in pixels. Use the same area as the thing it describes. |
| `tip` | The tooltip text. |
| `visible` | `false` hides it at the start. |

## Tooltip text

Plain text shows as one line. For a bold title with a line under it, write `"Title|Text|||"`, the way the game's own tooltips are written:

```lua
tip = "Business|Career|||"
```

## Functions

- `Sims2UI.SetVisible(window, name, visible)` shows or hides it. Hide it together with the thing it describes.

## Events

It sends `OnClick` like a button, but makes no sound. You can ignore it.

## Example

```lua
L.Image({ id = "jobIcon", x = 20, y = 60, width = 40, height = 44, image = "{7f778eb6,00000001}" }),
L.Tip({ id = "jobIconTip", x = 20, y = 60, width = 40, height = 44, tip = "Work|Career|||" }),
```
