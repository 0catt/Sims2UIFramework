Sims2UI = Sims2UI or {}
Sims2UI.Layout = Sims2UI.Layout or {}

local Layout = Sims2UI.Layout

function Layout.Input(options)
    local singleLine = options.singleLine ~= false
    local maxLength = options.maxLength or 64
    local text = Layout.Quote(options.text)
    return "   <LEGACY clsid=GZWinTextEdit iid=IGZWinTextEdit id=" .. Layout.Id(options.id) ..
        " area=" .. Layout.Area(options) .. " fillcolor=(255,255,255) caption=\"" .. text .. "\" " ..
        Layout.Flags .. " editable=yes wrapped=" .. Layout.YesNo(not singleLine) .. " hscrollbar=no vscrollbar=" ..
        Layout.YesNo(not singleLine) .. " outline=yes opaque=yes caretvisible=yes allowinsert=yes allowundo=yes " ..
        "singleline=" .. Layout.YesNo(singleLine) .. " notifyonreturn=yes notifyonchange=yes font=GenBodyMedium " ..
        "initvalue=\"" .. text .. "\" " .. Layout.FontColors .. " caretcolor=" .. Layout.Ink ..
        " highlightcolor=(0,0,255) maxtext=" .. maxLength .. " maxglyphs=" .. maxLength ..
        " gutters=(3,5) overwrite=no insertindex=0 insertpos=(0,0) caretperiod=1000 maxundo=16384 >"
end
