Sims2UI = Sims2UI or {}
Sims2UI.Layout = Sims2UI.Layout or {}

local Layout = Sims2UI.Layout

function Layout.Button(options)
    local hasImage = options.image ~= false
    local showCaption = options.showCaption
    if showCaption == nil then
        showCaption = hasImage and options.text ~= nil and options.text ~= ""
    end
    local tip = options.tip or ""
    local image = ""
    if hasImage then
        image = " image=" .. (Layout.ImageRef(options.image) or Layout.Images.WideButton)
    end
    local flags = Layout.Flags
    if options.enabled == false then
        flags = string.gsub(flags, "winflag_enabled=yes", "winflag_enabled=no")
    end
    if options.visible == false then
        flags = string.gsub(flags, "winflag_visible=yes", "winflag_visible=no")
    end
    return "   <LEGACY clsid=GZWinBtn iid=IGZWinBtn id=" .. Layout.Id(options.id) ..
        " area=" .. Layout.Area(options) .. " fillcolor=(192,192,192) caption=\"" .. Layout.Quote(options.text) ..
        "\" " .. flags .. image .. " font=GenButton " ..
        Layout.FontColors .. " toggle=off triggerondown=off showcaption=" .. Layout.YesNo(showCaption) ..
        " fill=" .. Layout.YesNo(hasImage) .. " autosize=no wrapcaption=no shiftcaption=yes tips=" .. Layout.YesNo(tip ~= "") ..
        " tipsdelay=no tipstimeout=no style=" .. (options.style or "standard") ..
        " gutters=(0,0,0,0) tiptext=\"" .. Layout.Quote(tip) .. "\" tipoffsets=(0,0) tipflag=0x01000000 align=center " ..
        "btnclicksnd={00000000,ff33902e} >"
end
