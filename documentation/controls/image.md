# Image

Shows an image: one of the game's, or a file of your own.

## Options

| Option | Meaning |
|---|---|
| `id` | Name, only needed if you show, hide or fill it later. |
| `x`, `y` | Top-left corner, in pixels from the window's top-left corner. |
| `width`, `height` | Size in pixels. |
| `image` | Game image as `"{group,instance}"`, for example `"{499db772,cb002265}"`, or a file in the `Lua` folder, for example `"MyMod/icon.png"`. Leave it out for an empty image, for example to fill with a [Sim thumbnail](sim-thumbnail.md). |
| `edge` | `true` (default) lets the game stretch the picture to the control's size, see [Stretching](#stretching). `false` draws it as it is, at its own size. |
| `visible` | `false` starts it hidden. |

Images come from the game's files. Package mods can also add them and be referenced here

To find the keys of the game's images, use the [export-game-images](../../tools/export-game-images) tool. To show a lot's thumbnail, see [Lot Thumbnails](../lot-thumbnails.md).

Files can be PNG, TGA, BMP or JPG. With `edge = false` the picture is not resized, so give the control the picture's size. A file is loaded once and cached. If you change it, use `reloadlua`.

Sims2UIFramework keeps the group `a99d8a12` for images loaded from files. Each file gets its own instance in that group. Package mods should not add resources to this group: they would likely conflict with the images the framework loads. The instance can change between game sessions, so always refer to your image by its path, never by its `{a99d8a12,...}` key.

## Stretching

With `edge = true` the game nine-slices the picture: the corners keep their size, the edges stretch along one axis and the center along both.

With `edge = false` the picture is not stretched. It is drawn at its own size and the rest of the control is filled with black, so give the control the picture's exact size.

## Functions

- `Sims2UI.SetVisible(window, name, visible)` shows or hides it.

## Example

```lua
L.Image({ id = "card", x = 20, y = 60, width = 100, height = 100, image = "{499db772,cb002265}" }),
L.Image({ id = "icon", x = 140, y = 60, width = 48, height = 48, image = "MyMod/icon.png", edge = false }),
```
