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
    local sound = " btnclicksnd={00000000,ff33902e}"
    if options.sound == false then
        sound = ""
    end
    local flags = Layout.Flags
    if options.enabled == false then
        flags = string.gsub(flags, "winflag_enabled=yes", "winflag_enabled=no")
    end
    if options.visible == false then
        flags = string.gsub(flags, "winflag_visible=yes", "winflag_visible=no")
    end
    if options.focus == false then
        flags = string.gsub(flags, "winflag_acceptfocus=yes", "winflag_acceptfocus=no")
    end
    return "   <LEGACY clsid=GZWinBtn iid=IGZWinBtn id=" .. Layout.Id(options.id) ..
        " area=" .. Layout.Area(options) .. " fillcolor=(192,192,192) caption=\"" .. Layout.Quote(options.text) ..
        "\" " .. flags .. image .. " font=GenButton " ..
        Layout.FontColors .. " toggle=off triggerondown=off showcaption=" .. Layout.YesNo(showCaption) ..
        " fill=" .. Layout.YesNo(hasImage) .. " autosize=no wrapcaption=no shiftcaption=yes tips=" .. Layout.YesNo(tip ~= "") ..
        " tipsdelay=no tipstimeout=no style=" .. (options.style or "standard") ..
        " gutters=(0,0,0,0) tiptext=\"" .. Layout.Quote(tip) .. "\" tipoffsets=(0,0) tipflag=0x01000000 align=center" ..
        sound .. " >"
end

function Layout.Tip(options)
    return Layout.Button({ id = options.id, x = options.x, y = options.y, width = options.width,
        height = options.height, text = "", tip = options.tip, image = false, showCaption = false,
        visible = options.visible, sound = false, focus = false })
end
