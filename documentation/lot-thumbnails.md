# Lot Thumbnails

Shows the thumbnail the game saved of a lot, the same one the neighborhood view uses.

```lua
local image, problem = Sims2UI.LotImage(lot, 150)
```

`lot` is the lot number. The second value is optional: the size in pixels of the square taken from the middle of the thumbnail. Leave it out for the whole 300x300 thumbnail.

It gives back a `"{group,instance}"` key for the `image` option of an [Image](controls/image.md), or `nil` and the reason it failed. Use `edge = false` and give the image the same size:

```lua
local image = Sims2UI.LotImage(lot, 150)
L.Image({ id = "lot", x = 20, y = 60, width = 150, height = 150, image = image, edge = false })
```

The game saves several thumbnails of each lot: one with the roof and one per floor. This uses the one with the roof, or the top floor when the lot has none.

It works for every lot of the loaded neighborhood, including its downtown, shopping, vacation and university lots. A lot that was never saved with a thumbnail gives back `nil`.

## Images from other packages

To load any image out of a `.package` file:

```lua
local image, problem = S2UI_LoadPackageImage(path, type, instance, mask, size)
```

- `path` is the full path of the `.package` file.
- `type` and `instance` are the resource's numbers.
- `mask` is optional. When given, only the bits it keeps have to match, and the highest matching instance is used.
- `size` is optional and works the same as for lot thumbnails.

## Limits

- `size` cuts out the middle; it does not shrink the thumbnail.