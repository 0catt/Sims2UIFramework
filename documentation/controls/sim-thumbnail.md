# Sim thumbnail

A Sim's thumbnail. It goes into an empty [Image](image.md).

## Function

- `Sims2UI.SetSimThumbnail(window, name, simGuid)` draws the Sim's head into the image, at the image's size. It returns `true`, or `false` and a reason.

## The Sim's GUID

It takes the Sim's **GUID**. In the game's Lua:

```lua
local guid = CachedNeighbor:new(neighborId):getGUID()
```

## Good to know

- The first time the game draws the image it may take a moment depending on the computer. After that the game caches it.
- If the head can't be drawn, the image stays empty and the reason is written to `Sims2UIFramework.log`.

## Example

```lua
L.Image({ id = "head", x = 20, y = 60, width = 52, height = 52, edge = false }),
```

```lua
OnOpen = function(window)
    local guid = CachedNeighbor:new(neighborId):getGUID()
    local shown, problem = Sims2UI.SetSimThumbnail(window, "head", guid)
    if not shown then
        Sims2UI.Notify("no thumbnail: " .. tostring(problem))
    end
end,
```
