# Group

Holds several controls as one item in a [Stack](stack.md), so they move, show and hide together.

## Options

| Option | Meaning |
|---|---|
| `id` | Name. Needed to show or hide the group. |
| `height` | How much space the group takes in the stack, in pixels. |
| `visible` | `false` to start hidden. Default `true`. |
| `children` | The controls. Their `x` and `y` are measured from the group's top-left corner. |

## Functions

- `Sims2UI.SetVisible(window, name, visible)` shows or hides the whole group. The items below it in the stack move.

## Notes

- A group only works inside a stack.
- Hiding a group hides all its controls. Showing it again brings back the ones that were visible before, so a control you hid on its own stays hidden.
- You can still show or hide single controls inside a group. That doesn't move anything, because the group keeps its height.

## Example

```lua
L.Stack({ x = 20, y = 60, gap = 4, children = {
    L.Group({ id = "player", height = 40, children = {
        L.Image({ id = "playerPicture", x = 0, y = 0, width = 36, height = 36 }),
        L.Text({ id = "playerName", x = 44, y = 8, width = 150, height = 22 }),
    } }),
    L.Group({ id = "details", height = 60, visible = false, children = {
        L.Text({ id = "detailsText", x = 0, y = 0, width = 200, height = 56 }),
    } }),
} }),
```

```lua
Sims2UI.SetVisible(window, "details", true)
```
