# Button

A clickable button with the game's wide button look.

## Options

| Option | Meaning |
|---|---|
| `id` | Name, sent to `OnClick`. |
| `area` | `{ left, top, right, bottom }` in pixels. 162 × 28 matches the game's wide buttons. |
| `text` | Caption on the button. |
| `tip` | Tooltip shown when hovering. |
| `image` | A game image `"{group,instance}"` instead of the wide button. `false` makes an invisible button, useful on top of an image. |
| `showCaption` | `false` hides the caption, for picture-only buttons. |

## Functions

- `Sims2UI.SetText(window, name, text)` changes the caption.
- `Sims2UI.SetVisible(window, name, visible)` shows or hides it.

## Events

- `OnClick(window, name)` runs when it is clicked.

## Example

```lua
L.Button({ id = "hello", area = { 119, 120, 281, 148 }, text = "Say hello", tip = "Says hello" }),
```

```lua
OnClick = function(window, control)
    if control == "hello" then
        Sims2UI.SetText(window, "status", "Hello!")
    end
end,
```
