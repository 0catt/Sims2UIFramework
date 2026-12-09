Sims2UI = Sims2UI or {}
Sims2UI.Layout = Sims2UI.Layout or {}

local Layout = Sims2UI.Layout

function Layout.Slider(options)
    return "   <LEGACY clsid=GZWinSlider iid=IGZWinSlider id=" .. Layout.Id(options.id) ..
        " area=" .. Layout.Area(options) .. " fillcolor=(0,0,0) " .. Layout.Flags ..
        " minmaxvalue=(" .. (options.min or 0) .. "," .. (options.max or 100) .. ") direction=horizontal image=" ..
        Layout.Images.Slider .. " initvalue=" .. (options.value or 0) .. " >"
end
