Sims2UI = Sims2UI or {}
Sims2UI.Layout = Sims2UI.Layout or {}

local Layout = Sims2UI.Layout

function Layout.Separator(options)
    return "   <LEGACY clsid=GZWinBMP iid=IGZWinBMP id=" .. Layout.Id(options.id) .. " area=(" .. options.x .. "," ..
        options.y .. "," .. (options.x + options.width) .. "," .. (options.y + (options.height or 1)) .. ") fillcolor=" .. Layout.TabLineColor ..
        " winflag_visible=" .. Layout.YesNo(options.visible ~= false) .. " winflag_enabled=yes winflag_moveable=yes winflag_sortable=no winflag_pbuff=yes " ..
        "winflag_pbufftrans=yes winflag_pbufferase=yes winflag_alphablend=yes winflag_acceptfocus=yes " ..
        "winflag_mousetrans=yes winflag_ignoremouse=no notify=no transparentbkg=no edgeimage=yes >"
end
