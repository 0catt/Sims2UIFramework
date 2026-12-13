Sims2UI = Sims2UI or {}

function Sims2UI.ImageFile(path)
    local full = string.gsub(tostring(path), "\\", "/")
    if string.find(full, "^%a:/") or string.find(full, "^/") then
        return full
    end
    return string.gsub(GetUserDirectory(), "\\", "/") .. "/Lua/" .. full
end

Sims2UI.imageKeys = {}

function Sims2UI.LoadImages(paths)
    if not S2UI_LoadImages then
        return nil, "this version of Sims2UIFramework cannot load image files"
    end
    local images = {}
    local failed = {}
    local missing = {}
    local files = {}
    for index = 1, table.getn(paths) do
        local key = Sims2UI.imageKeys[paths[index]]
        if key then
            images[paths[index]] = key
        else
            table.insert(missing, paths[index])
            table.insert(files, Sims2UI.ImageFile(paths[index]))
        end
    end
    if table.getn(missing) == 0 then
        return images, failed
    end
    local keys = S2UI_LoadImages(table.concat(files, "\n") .. "\n")
    local index = 0
    for key in string.gfind(keys or "", "([^\n]*)\n") do
        index = index + 1
        local path = missing[index]
        if path then
            if key ~= "" then
                images[path] = key
                Sims2UI.imageKeys[path] = key
            else
                table.insert(failed, path)
            end
        end
    end
    return images, failed
end

function Sims2UI.Image(path)
    local images = Sims2UI.LoadImages({ path })
    return images and images[path]
end

function Sims2UI.ReadUInt32(text, first)
    local value = 0
    for index = first, first + 3 do
        value = value * 256 + string.byte(text, index)
    end
    return value
end

function Sims2UI.PngSize(path)
    local file = Sims2UI.OpenFile(Sims2UI.ImageFile(path), "rb")
    if not file then
        return nil, "was not found"
    end
    local head = file:read(24)
    file:close()
    if not head or string.len(head) < 24 or string.sub(head, 2, 4) ~= "PNG" then
        return nil, "is not a PNG"
    end
    return Sims2UI.ReadUInt32(head, 17), Sims2UI.ReadUInt32(head, 21)
end
