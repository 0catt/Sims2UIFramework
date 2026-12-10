# Button

A clickable button with the game's wide button look.

## Options

| Option | Meaning |
|---|---|
| `id` | Name, sent to `OnClick`. |
| `x`, `y` | Top-left corner, in pixels from the window's top-left corner. |
| `width`, `height` | Size in pixels. 162 × 28 matches the game's wide buttons. |
| `text` | Caption on the button. |
| `tip` | Tooltip shown when hovering. |
| `image` | A game image `"{group,instance}"` or a file in the `Lua` folder, for example `"MyMod/button.png"`, instead of the wide button. `false` makes an invisible button, useful on top of an image. |
| `showCaption` | `false` hides the caption, for picture-only buttons. |
| `sound` | `false` makes no click sound. |
| `focus` | `false` stops it taking the keyboard focus when clicked. |

### Button images

A button image holds four pictures side by side, all the same size:

1. Disabled
2. Normal
3. Highlighted
4. Second highlight state

The game stretches each picture to the button's size and keeps its corners, so the pictures can be small. The game's wide button, for example, is 264 × 36: four 66 × 36 pictures, used on 162 × 28 buttons.

For a button made from a single picture, use an [Image](image.md) and put an invisible button on top of it.

## Functions

- `Sims2UI.SetVisible(window, name, visible)` shows or hides it.

## Events

- `OnClick(window, name)` runs when it is clicked.

## Example

```lua
L.Button({ id = "hello", x = 119, y = 120, width = 162, height = 28, text = "Say hello", tip = "Says hello" }),
```

```lua
OnClick = function(window, control)
    if control == "hello" then
        Sims2UI.SetText(window, "status", "Hello!")
    end
end,
```
