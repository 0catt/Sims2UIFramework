# Text and Title

A line or block of text. `L.Title` is a text in the game's big header font, centered.

## Options

| Option | Meaning |
|---|---|
| `id` | Name, only needed if you change the text later. |
| `area` | `{ left, top, right, bottom }` in pixels. |
| `text` | The text to show. |
| `font` | Game font. Default `"GenBodyMedium"`. Others: `"GenHeader"`, `"GenSubHeader"`. |
| `align` | `"lefttop"` (default), `"center"`, `"centertop"`, `"leftcenter"`. |
| `wrapped` | `false` keeps the text on one line. |

## Functions

- `Sims2UI.SetText(window, name, text)` changes the text.
- `Sims2UI.SetVisible(window, name, visible)` shows or hides it.

## Example

```lua
L.Title({ area = { 20, 16, 380, 50 }, text = "My window" }),
L.Text({ id = "status", area = { 20, 60, 380, 100 }, text = "Nothing happened yet." }),
```

```lua
Sims2UI.SetText(window, "status", "Something happened!")
```
