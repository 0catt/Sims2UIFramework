# Stack

Puts controls one under the other. When one is hidden, the ones below it move up to close the gap. When it's shown again, they move back down.

Without a stack, every control has a fixed position.

## Options

| Option | Meaning |
|---|---|
| `x`, `y` | Top-left corner of the stack, in pixels from the window's top-left corner. |
| `gap` | Space in pixels between items. Default 0. |
| `children` | The items, from top to bottom. Each one is a control or a [Group](group.md). |

Each child's `x` and `y` are measured from the top-left corner of its place in the stack, not from the window. Most children use `y = 0`.

An item takes as much height as its control, or as the group's `height`.

## Functions

- `Sims2UI.SetVisible(window, name, visible)` shows or hides an item. Use the control's or the group's name. The items below move.

## Notes

- A hidden item takes no space. Items built with `visible = false` start hidden, and the stack starts closed up.
- The stack doesn't change the window's size and doesn't scroll. Leave room for the tallest it can get.
- Don't put a stack inside another stack or inside a group.

## Example

```lua
L.Stack({ x = 20, y = 60, gap = 6, children = {
    L.Text({ id = "name", x = 0, y = 0, width = 200, height = 22, text = "Name" }),
    L.Text({ id = "warning", x = 0, y = 0, width = 200, height = 22, text = "Something went wrong", visible = false }),
    L.Button({ id = "save", x = 0, y = 0, width = 120, height = 30, text = "Save" }),
} }),
```

```lua
Sims2UI.SetVisible(window, "warning", true)
```

