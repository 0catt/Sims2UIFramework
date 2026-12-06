# Image

Shows one of the game's images.

## Options

| Option | Meaning |
|---|---|
| `id` | Name, only needed if you show, hide or fill it later. |
| `area` | `{ left, top, right, bottom }` in pixels. |
| `image` | Game image as `"{group,instance}"`, for example `"{499db772,cb002265}"`. Leave it out for an empty image, for example to fill with a [Sim thumbnail](sim-thumbnail.md). |
| `edge` | `false` stretches the whole picture over the area. By default the game draws it as a frame and keeps its corners. |
| `visible` | `false` starts it hidden. |

Images come from the game's files, so they look like the rest of the game. Package mods can also add them and be referenced here

## Functions

- `Sims2UI.SetVisible(window, name, visible)` shows or hides it.

## Example

```lua
L.Image({ id = "card", area = { 20, 60, 120, 160 }, image = "{499db772,cb002265}" }),
```
