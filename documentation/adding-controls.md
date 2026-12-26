# Adding and removing controls

Changes which controls an open window has, without closing and opening it again. Use it when part of a window changes shape, for example a list of cards that is different for each Sim. Needs Sims2UIFramework 0.5.0 or newer.

## Functions

- `Sims2UI.AddControls(window, children)` adds controls to an open window. `children` is a list of controls, the same as a window's `children`. Returns how many controls were added, or `nil` and the problem.
- `Sims2UI.RemoveControl(window, name)` removes a control. Returns `true` if it was removed.

## Notes

- Controls are placed the same way as in a window: `x` and `y` are measured from the window's top-left corner.
- New controls are drawn on top of the ones already in the window.
- A removed control is hidden straight away, and changing it afterwards does nothing. It's freed on the next frame, not right away, so removing a control you're hovering or clicking is safe.
- After removing a control you can add a new one with the same name. It works like a new control.
- A [Stack](controls/stack.md) can be added. Removing a control or a [Group](controls/group.md) from a stack closes the gap.
- [Number](controls/number.md) and [Tabs](controls/tabs.md) don't work when added this way yet.
- With an older framework, `AddControls` returns `nil` and `RemoveControl` only hides the control.

## Example

Swaps a Sim's card for another one when the button is clicked:

```lua
local L = Sims2UI.Layout

local function Card(text)
    return {
        L.Image({ id = "card", x = 20, y = 60, width = 200, height = 60, image = L.Images.Dialog }),
        L.Text({ id = "cardText", x = 30, y = 80, width = 180, height = 22, text = text }),
    }
end

local children = Card("First Sim")
table.insert(children, L.Button({ id = "next", x = 20, y = 140, width = 120, height = 30, text = "Next" }))

Sims2UI.Open(L.Window({ width = 240, height = 220, children = children }), {
    OnClick = function(window, control)
        if control == "next" then
            Sims2UI.RemoveControl(window, "card")
            Sims2UI.RemoveControl(window, "cardText")
            Sims2UI.AddControls(window, Card("Second Sim"))
        end
    end,
})
```
