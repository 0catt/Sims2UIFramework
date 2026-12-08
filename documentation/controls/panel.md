# Panel

A panel stays on screen while the game runs, like the game's own panels. Unlike a window, it doesn't pause the game or block clicks around it. It holds any other control.

## Options

| Option | Meaning |
|---|---|
| `width`, `height` | Size in pixels. |
| `children` | The controls inside the panel. |
| `background` | An image instead of the game's dialog background: a game image `"{group,instance}"` or a file in the `Lua` folder. `false` for no background. |
| `edge` | `true` (default) lets the game stretch the background to the panel's size, keeping its corners, see [Stretching](image.md#stretching). `false` draws it at its own size. |

## Placing it

The third argument of `Sims2UI.OpenPanel` says where the panel goes.

| Option | Meaning |
|---|---|
| `anchor` | Which side or corner to line up with, from `Sims2UI.Anchor`: `TopLeft`, `Top`, `TopRight`, `Left`, `Center`, `Right`, `BottomLeft`, `Bottom`, `BottomRight`. Default `TopLeft`. |
| `x`, `y` | Offset from the anchor, in pixels. |
| `attach` | A game window to place the panel against instead of the screen: `Sims2UI.Attach.Wants` or `Sims2UI.Attach.Needs`. The panel follows it and hides when it hides. |
| `inside` | With `attach`, `true` places the panel inside the game window's edges instead of next to them. |
| `modes` | The game modes the panel shows in, from `Sims2UI.Mode`: `Live`, `Buy`, `Build`, `CreateASim`, `Neighborhood`. Default all. |
| `layer` | With `attach`, `Sims2UI.Layer.Under` puts the panel under the game window, so the game's UI draws over it. Default `Sims2UI.Layer.Over`. |
| `tuck` | With `Layer.Under`, how many pixels at the bottom of the panel go under everything the game draws there. |

Without `attach`, the anchor is the screen, so `Anchor.BottomRight` puts the panel in the bottom right corner at any resolution.

With `attach`, outside anchors place the panel next to the game window: `Top` sits on its top edge, `Left` to its left. `Anchor.Top` follows the game window's top edge, so the panel moves when the game window changes size, such as the Wants panel of a Sim with more wish slots.

## Under the game's UI

A panel under the game's UI loses its clicks: the game gives a click to the top window whose area contains the mouse, even where that window draws nothing. Use `Layer.Under` only for backgrounds. Put buttons in a second panel over it, at the same place, with `background = false`.

## Functions

- `Sims2UI.OpenPanel(layout, handlers, options)` shows the panel. It returns `nil` and a reason if it could not open.
- `Sims2UI.ShowPanel(panel, visible)` hides or shows it.
- `Sims2UI.ClosePanel(panel)` removes it.
- `Sims2UI.GetMode()` returns the current game mode, or `nil` while the game is loading.
- `Sims2UI.AttachLayout(attach)` returns which layout the game window uses: for Wants, `"expanded"` when the Sim has more wish slots, otherwise `"normal"`.

## Events

- `OnOpen(panel)` runs once the panel is created.
- `OnClick(panel, name)` runs when a button in it is clicked.

## Example

A background tucked under the Wants panel, with a button over it:

```lua
local L = Sims2UI.Layout
local place = {
    modes = { Sims2UI.Mode.Live },
    attach = Sims2UI.Attach.Wants,
    anchor = Sims2UI.Anchor.Top,
}

local background = L.Panel({ width = 120, height = 46, background = "MyMod/bar.png" })
Sims2UI.OpenPanel(background, {}, {
    modes = place.modes,
    attach = place.attach,
    anchor = place.anchor,
    y = -8,
    layer = Sims2UI.Layer.Under,
    tuck = 8,
})

local buttons = L.Panel({
    width = 120,
    height = 38,
    background = false,
    children = {
        L.Button({ id = "MyMod_Open", x = 45, y = 4, width = 30, height = 30, image = "MyMod/icon.png", showCaption = false }),
    },
})
Sims2UI.OpenPanel(buttons, {
    OnClick = function(panel, name)
        Sims2UI.Notify("clicked " .. name)
    end,
}, place)
```
