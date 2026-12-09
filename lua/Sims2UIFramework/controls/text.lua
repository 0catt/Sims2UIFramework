Sims2UI = Sims2UI or {}
Sims2UI.Layout = Sims2UI.Layout or {}

local Layout = Sims2UI.Layout

function Layout.Text(options)
    local flags = Layout.Flags
    if options.visible == false then
        flags = string.gsub(flags, "winflag_visible=yes", "winflag_visible=no")
    end
    return "   <LEGACY clsid=GZWinText iid=IGZWinText id=" .. Layout.Id(options.id) ..
        " area=" .. Layout.Area(options) .. " fillcolor=(0,128,0) caption=\"" .. Layout.Quote(options.text) ..
        "\" " .. flags .. " font=" .. (options.font or "GenBodyMedium") .. " align=" .. (options.align or "lefttop") ..
        " notify=no wrapped=" .. Layout.YesNo(options.wrapped ~= false) .. " opaque=no forecolor=" .. Layout.Ink ..
        " bkgcolor=(0,0,0) gutters=(3,5) textoffsets=(0,0) >"
end

function Layout.Title(options)
    return Layout.Text(Layout.Place(options, { id = options.id, text = options.text, font = "GenHeader",
        align = "centertop", wrapped = false }))
end
