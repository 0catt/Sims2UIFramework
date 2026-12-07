# Text and Title

A line or block of text. `L.Title` is a text in the game's big header font, centered.

## Options

| Option | Meaning |
|---|---|
| `id` | Name, only needed if you change the text later. |
| `x`, `y` | Top-left corner, in pixels from the window's top-left corner. |
| `width`, `height` | Size in pixels. |
| `text` | The text to show. |
| `font` | Game font. Default `"GenBodyMedium"`. Others: `"GenHeader"`, `"GenSubHeader"`. |
| `align` | `"lefttop"` (default), `"center"`, `"centertop"`, `"leftcenter"`. |
| `wrapped` | `false` keeps the text on one line. |

## Functions

- `Sims2UI.SetText(window, name, text)` changes the text.
- `Sims2UI.SetVisible(window, name, visible)` shows or hides it.

## Example

```lua
L.Title({ x = 20, y = 16, width = 360, height = 34, text = "My window" }),
L.Text({ id = "status", x = 20, y = 60, width = 360, height = 40, text = "Nothing happened yet." }),
```

```lua
Sims2UI.SetText(window, "status", "Something happened!")
```
