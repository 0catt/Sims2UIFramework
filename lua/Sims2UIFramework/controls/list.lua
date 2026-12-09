Sims2UI = Sims2UI or {}
Sims2UI.Layout = Sims2UI.Layout or {}

local Layout = Sims2UI.Layout

function Layout.List(options)
    return "   <LEGACY clsid=GZWinListBox iid=IGZWinListBox id=" .. Layout.Id(options.id) ..
        " area=" .. Layout.Area(options) .. " fillcolor=(255,255,255) " .. Layout.Flags ..
        " vscrollbar=yes hscrollbar=no colorfontnormal=" .. Layout.Ink .. " colorfontdisabled=" .. Layout.DisabledInk ..
        " colorfonthilited=(255,255,255) highlightcolor=(17,34,102) outlinecolor=(119,136,255)(255,255,255) " ..
        "sunken=yes outline=yes scrollbargutters=(3,0) gutters=(3,1) sort=no drop=no initselection=-1 >"
end
