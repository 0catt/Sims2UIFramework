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

Sims2UI.LotThumbnailType = 2238569388
Sims2UI.LotThumbnailTries = {
    { 902430722, 4294967295 },
    { 2, 4294967295 },
    { 902430720, 4294901760 },
    { 0, 4294901760 },
}
Sims2UI.lotThumbnailTry = {}

function Sims2UI.LotPackageImage(path, size)
    local tries = Sims2UI.LotThumbnailTries
    local known = Sims2UI.lotThumbnailTry[path]
    if known then
        local key = S2UI_LoadPackageImage(path, Sims2UI.LotThumbnailType, tries[known][1], tries[known][2], size)
        if key then
            return key
        end
    end
    local problem = nil
    for index = 1, table.getn(tries) do
        if index ~= known then
            local key
            key, problem = S2UI_LoadPackageImage(path, Sims2UI.LotThumbnailType, tries[index][1], tries[index][2], size)
            if key then
                Sims2UI.lotThumbnailTry[path] = index
                return key
            end
        end
    end
    return nil, problem
end

function Sims2UI.LotImage(lot, size)
    if not S2UI_LotFileName or not S2UI_LoadPackageImage then
        return nil, "this version of Sims2UIFramework cannot load lot images"
    end
    local name, problem = S2UI_LotFileName(lot)
    if not name then
        return nil, problem
    end
    local _, _, prefix = string.find(name, "^([^_]+)_")
    local folder = string.gsub(GetUserDirectory(), "\\", "/") .. "/Neighborhoods/" .. (prefix or name) .. "/Lots/"
    local key = nil
    key, problem = Sims2UI.LotPackageImage(folder .. name .. ".package", size)
    if not key and prefix then
        key, problem = Sims2UI.LotPackageImage(folder .. prefix .. "_Lot" .. lot .. ".package", size)
    end
    return key, problem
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
