Sims2UI = Sims2UI or {}
Sims2UI.Layout = Sims2UI.Layout or {}

local Layout = Sims2UI.Layout

function Layout.ImageRef(image)
    if not image or string.sub(image, 1, 1) == "{" then
        return image
    end
    return Sims2UI.Image(image)
end

function Layout.Image(options)
    local image = Layout.ImageRef(options.image)
    return "   <LEGACY clsid=GZWinBMP iid=IGZWinBMP id=" .. Layout.Id(options.id) ..
        " area=" .. Layout.Area(options) .. " fillcolor=(0,0,0) winflag_visible=" ..
        Layout.YesNo(options.visible ~= false) .. " winflag_enabled=yes " ..
        "winflag_moveable=yes winflag_sortable=no winflag_pbuff=yes winflag_pbufftrans=yes winflag_pbufferase=yes " ..
        "winflag_alphablend=yes winflag_acceptfocus=no winflag_mousetrans=yes winflag_ignoremouse=no " ..
        (image and ("image=" .. image .. " ") or "") .. "notify=no transparentbkg=no edgeimage=" .. Layout.YesNo(options.edge ~= false) .. " >"
end
