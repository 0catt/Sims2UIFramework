Sims2UI = Sims2UI or {}
Sims2UI.Layout = Sims2UI.Layout or {}

local Layout = Sims2UI.Layout

Layout.Ink = "(5,6,113)"
Layout.DisabledInk = "(84,85,105)"
Layout.Images = {
    Dialog = "{499db772,a9500615}",
    WideButton = "{499db772,a9500630}",
    Checkbox = "{499db772,ac76e160}",
    Radio = "{499db772,ac76e165}",
    Close = "{499db772,ac76e205}",
    Accept = "{499db772,ac76e180}",
    Slider = "{499db772,ca200785}",
    TabFrame = "{499db772,feedfc51}",
    NumberFrame = "{499db772,e9f50595}",
    NumberUp = "{499db772,e9f50605}",
    NumberDown = "{499db772,e9f50600}",
}

Layout.Flags = "winflag_visible=yes winflag_enabled=yes winflag_moveable=yes winflag_sortable=no winflag_pbuff=no " ..
    "winflag_pbufftrans=yes winflag_pbufferase=yes winflag_alphablend=yes winflag_acceptfocus=yes " ..
    "winflag_mousetrans=no winflag_ignoremouse=no"

Layout.FontColors = "colorfontnormal=" .. Layout.Ink .. " colorfontdisabled=" .. Layout.DisabledInk ..
    " colorfonthilited=(255,255,255) colorfontnormalbkg=(0,0,0) colorfontdisabledbkg=(0,0,0) colorfonthilitedbkg=(0,0,0)"

Layout.nextId = Layout.nextId or 0

function Layout.AutoId()
    Layout.nextId = math.mod(Layout.nextId + 1, 65536)
    return tonumber("52A30000", 16) + Layout.nextId
end

function Layout.Id(id)
    if id == nil then
        id = Layout.AutoId()
    end
    return "0x" .. string.lower(Sims2UI.ToHex(Sims2UI.ControlId(id)))
end

function Layout.Area(options)
    local area = options.area
    if not area then
        area = { options.x, options.y, options.x + options.width, options.y + options.height }
    end
    return "(" .. area[1] .. "," .. area[2] .. "," .. area[3] .. "," .. area[4] .. ")"
end

function Layout.Place(options, target)
    target.area = options.area
    target.x = options.x
    target.y = options.y
    target.width = options.width
    target.height = options.height
    return target
end

function Layout.Quote(text)
    local clean = string.gsub(tostring(text or ""), "\"", "'")
    clean = string.gsub(clean, "[\r\n]", " ")
    return clean
end

function Layout.YesNo(value)
    if value then
        return "yes"
    end
    return "no"
end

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

function Layout.Toggle(options)
    return Layout.Button(Layout.Place(options, { id = options.id, text = options.text, tip = options.tip,
        style = "toggle" }))
end

function Layout.Radio(options)
    Sims2UI.AddRadio(options.id, options.group)
    return Layout.Button(Layout.Place(options, { id = options.id, text = "", tip = options.tip, style = "radiocheck",
        image = Layout.Images.Radio, showCaption = false }))
end

Layout.TabImageWidth = 42
Layout.TabImageHeight = 39
Layout.TabTextWidth = 100
Layout.TabTextHeight = 28
Layout.TabCorner = 28
Layout.TabGap = 0
Layout.TabLineColor = "(48,57,155)"

function Layout.MoveControl(control, dx, dy, visible)
    local moved = string.gsub(control, "area=%((%-?%d+),(%-?%d+),(%-?%d+),(%-?%d+)%)", function(left, top, right, bottom)
        return "area=(" .. (left + dx) .. "," .. (top + dy) .. "," .. (right + dx) .. "," .. (bottom + dy) .. ")"
    end, 1)
    if not visible then
        moved = string.gsub(moved, "winflag_visible=yes", "winflag_visible=no", 1)
    end
    return moved
end

function Layout.ControlIdOf(control)
    local _, _, hex = string.find(control, "id=0x(%x+)")
    if not hex then
        return nil
    end
    return tonumber(hex, 16)
end

function Layout.SplitControls(children)
    local controls = {}
    for index = 1, table.getn(children or {}) do
        for line in string.gfind(children[index], "([^\r\n]+)") do
            table.insert(controls, line)
        end
    end
    return controls
end

function Layout.TabLine(left, right, y)
    return "   <LEGACY clsid=GZWinBMP iid=IGZWinBMP area=(" .. left .. "," .. (y - 1) .. "," .. right .. "," .. y ..
        ") fillcolor=" .. Layout.TabLineColor ..
        " winflag_visible=yes winflag_enabled=yes winflag_moveable=yes winflag_sortable=no winflag_pbuff=yes " ..
        "winflag_pbufftrans=yes winflag_pbufferase=yes winflag_alphablend=yes winflag_acceptfocus=yes " ..
        "winflag_mousetrans=yes winflag_ignoremouse=no notify=no transparentbkg=no edgeimage=yes >"
end

function Layout.Tabs(options)
    local tabs = options.tabs or {}
    local count = table.getn(tabs)
    local gap = options.gap or Layout.TabGap
    local sizes = {}
    local tabHeight = 0
    local tabsWidth = 0
    for index = 1, count do
        local tab = tabs[index]
        local width = tab.width or options.tabWidth
        local height = tab.height or options.tabHeight
        if tab.image then
            width = width or Layout.TabImageWidth
            height = height or Layout.TabImageHeight
        else
            width = width or Layout.TabTextWidth
            height = height or Layout.TabTextHeight
        end
        sizes[index] = { width, height }
        tabsWidth = tabsWidth + width
        if index > 1 then
            tabsWidth = tabsWidth + gap
        end
        if height > tabHeight then
            tabHeight = height
        end
    end
    local selected = options.selected or 1
    local contentX = options.x
    local contentY = options.y + tabHeight
    local frameRight = options.x + options.width
    local tabsLeft = options.x + Layout.TabCorner
    local tabsRight = tabsLeft + tabsWidth
    local lines = {}
    local pages = {}
    table.insert(lines, Layout.Image({
        x = options.x,
        y = contentY - 1,
        width = options.width,
        height = options.height - tabHeight + 1,
        image = options.frame or Layout.Images.TabFrame,
    }))
    if not options.frame and frameRight - Layout.TabCorner > tabsRight then
        table.insert(lines, Layout.TabLine(tabsRight, frameRight - Layout.TabCorner - 1, contentY))
    end
    local tabX = tabsLeft
    for index = 1, count do
        local tab = tabs[index]
        local hasImage = tab.image ~= nil
        table.insert(lines, Layout.Button({
            id = tab.id,
            x = tabX,
            y = contentY - sizes[index][2],
            width = sizes[index][1],
            height = sizes[index][2],
            text = tab.text,
            tip = tab.tip,
            image = tab.image,
            showCaption = not hasImage,
            style = "toggle",
        }))
        tabX = tabX + sizes[index][1]
        if index < count and gap > 0 then
            if not options.frame then
                table.insert(lines, Layout.TabLine(tabX, tabX + gap, contentY))
            end
            tabX = tabX + gap
        end
        local ids = {}
        local children = Layout.SplitControls(tab.children)
        for child = 1, table.getn(children) do
            local id = Layout.ControlIdOf(children[child])
            if id then
                table.insert(ids, id)
            end
        end
        pages[index] = { name = tab.id, ids = ids }
    end
    for index = 1, count do
        local children = Layout.SplitControls(tabs[index].children)
        for child = 1, table.getn(children) do
            table.insert(lines, Layout.MoveControl(children[child], contentX, contentY, index == selected))
        end
    end
    Sims2UI.AddTabs(options.id, pages, selected)
    return table.concat(lines, "\r\n")
end

Layout.NumberWidth = 44
Layout.NumberHeight = 21

function Layout.Number(options)
    local x = options.x
    local y = options.y
    local width = options.width or Layout.NumberWidth
    local height = Layout.NumberHeight
    local minimum = options.min or 0
    local maximum = options.max or 100
    local value = options.value or minimum
    local digits = string.len(tostring(maximum))
    if string.len(tostring(minimum)) > digits then
        digits = string.len(tostring(minimum))
    end
    Sims2UI.AddNumber(options.id, minimum, maximum, options.step or 1)
    local text = tostring(value)
    local lines = {
        Layout.Image({ x = x, y = y, width = width, height = height, image = Layout.Images.NumberFrame }),
        "   <LEGACY clsid=GZWinTextEdit iid=IGZWinTextEdit id=" .. Layout.Id(options.id) ..
            " area=(" .. (x + 4) .. "," .. (y + 4) .. "," .. (x + width) .. "," .. (y + height - 4) ..
            ") fillcolor=(255,255,255) caption=\"" .. text .. "\" " .. Layout.Flags ..
            " editable=yes wrapped=no hscrollbar=no vscrollbar=no outline=no opaque=no caretvisible=yes " ..
            "allowinsert=yes allowundo=yes singleline=yes notifyonreturn=yes notifyonchange=yes font=OptionsText " ..
            "initvalue=\"" .. text .. "\" " .. Layout.FontColors .. " caretcolor=" .. Layout.Ink ..
            " highlightcolor=(0,0,255) maxtext=" .. digits .. " maxglyphs=" .. digits ..
            " gutters=(3,1) overwrite=no insertindex=0 insertpos=(0,0) caretperiod=1000 maxundo=16384 >",
        Layout.Button({ id = options.id .. "Up", x = x + width + 4, y = y - 2, width = 20, height = 14,
            image = Layout.Images.NumberUp, showCaption = false, tip = options.tip }),
        Layout.Button({ id = options.id .. "Down", x = x + width + 4, y = y + 10, width = 20, height = 14,
            image = Layout.Images.NumberDown, showCaption = false, tip = options.tip }),
    }
    return table.concat(lines, "\r\n")
end

function Layout.Separator(options)
    return "   <LEGACY clsid=GZWinBMP iid=IGZWinBMP id=" .. Layout.Id(options.id) .. " area=(" .. options.x .. "," ..
        options.y .. "," .. (options.x + options.width) .. "," .. (options.y + 1) .. ") fillcolor=" .. Layout.TabLineColor ..
        " winflag_visible=yes winflag_enabled=yes winflag_moveable=yes winflag_sortable=no winflag_pbuff=yes " ..
        "winflag_pbufftrans=yes winflag_pbufferase=yes winflag_alphablend=yes winflag_acceptfocus=yes " ..
        "winflag_mousetrans=yes winflag_ignoremouse=no notify=no transparentbkg=no edgeimage=yes >"
end

function Layout.Checkbox(options)
    return Layout.Button(Layout.Place(options, { id = options.id, text = "", tip = options.tip, style = "radiocheck",
        image = Layout.Images.Checkbox, showCaption = false }))
end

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

function Layout.List(options)
    return "   <LEGACY clsid=GZWinListBox iid=IGZWinListBox id=" .. Layout.Id(options.id) ..
        " area=" .. Layout.Area(options) .. " fillcolor=(255,255,255) " .. Layout.Flags ..
        " vscrollbar=yes hscrollbar=no colorfontnormal=" .. Layout.Ink .. " colorfontdisabled=" .. Layout.DisabledInk ..
        " colorfonthilited=(255,255,255) highlightcolor=(17,34,102) outlinecolor=(119,136,255)(255,255,255) " ..
        "sunken=yes outline=yes scrollbargutters=(3,0) gutters=(3,1) sort=no drop=no initselection=-1 >"
end

function Layout.Slider(options)
    return "   <LEGACY clsid=GZWinSlider iid=IGZWinSlider id=" .. Layout.Id(options.id) ..
        " area=" .. Layout.Area(options) .. " fillcolor=(0,0,0) " .. Layout.Flags ..
        " minmaxvalue=(" .. (options.min or 0) .. "," .. (options.max or 100) .. ") direction=horizontal image=" ..
        Layout.Images.Slider .. " initvalue=" .. (options.value or 0) .. " >"
end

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

function Layout.CloseButton(width, height, left, tip)
    left = left or (math.floor(width / 2) - 21)
    return Layout.Button({ id = Sims2UI.CloseButton, x = left, y = height - 40, width = 42, height = 33,
        text = tip or "Close", image = Layout.Images.Close, showCaption = false, tip = tip or "Close" })
end

function Layout.AcceptButton(id, width, height, left, tip)
    left = left or (math.floor(width / 2) - 21)
    return Layout.Button({ id = id, x = left, y = height - 40, width = 42, height = 33,
        text = tip or "Accept", image = Layout.Images.Accept, showCaption = false, tip = tip or "Accept" })
end

function Layout.Frame(options, exact)
    local width = options.width
    local height = options.height
    local backgroundArea = "(1,1," .. (width + 2) .. "," .. (height + 6)
    local sortable = "yes"
    if exact then
        backgroundArea = "(0,0," .. width .. "," .. height
        sortable = "no"
    end
    local lines = {
        "<LEGACY clsid=GZWinGen iid=IGZWinGen id=" .. Layout.Id(options.id) ..
            " area=(0,0," .. width .. "," .. height .. ") fillcolor=(0,0,0) winflag_visible=yes winflag_enabled=yes " ..
            "winflag_moveable=no winflag_sortable=" .. sortable .. " winflag_pbuff=no winflag_pbufftrans=yes winflag_pbufferase=yes " ..
            "winflag_alphablend=yes winflag_acceptfocus=yes winflag_mousetrans=no winflag_ignoremouse=no blttype=tiled " ..
            "userdata=0 moveable=no sizeable=no defaultkeys=no closevisible=no gobackvisible=no minmaxvisible=no " ..
            "closedisabled=no gobackdisabled=no minmaxdisabled=no titlebar=no fill=no outline=no paint=yes sidebar=no " ..
            "gutters=(10,10) >",
        "<CHILDREN>",
    }
    if options.background ~= false then
        table.insert(lines, "   <LEGACY clsid=GZWinBMP iid=IGZWinBMP area=" .. backgroundArea ..
            ") fillcolor=(0,0,0) wparam=\"0x0300d422,uint32,1\" winflag_visible=yes winflag_enabled=yes " ..
            "winflag_moveable=yes winflag_sortable=no winflag_pbuff=yes winflag_pbufftrans=yes winflag_pbufferase=yes " ..
            "winflag_alphablend=yes winflag_acceptfocus=yes winflag_mousetrans=no winflag_ignoremouse=no image=" ..
            (Layout.ImageRef(options.background) or Layout.Images.Dialog) .. " notify=no transparentbkg=no edgeimage=" ..
            Layout.YesNo(options.edge ~= false) .. " >")
    end
    local children = options.children or {}
    for index = 1, table.getn(children) do
        table.insert(lines, children[index])
    end
    return lines
end

function Layout.Panel(options)
    local lines = Layout.Frame(options, true)
    table.insert(lines, "</CHILDREN>")
    return table.concat(lines, "\r\n") .. "\r\n"
end

function Layout.Window(options)
    local width = options.width
    local height = options.height
    local lines = Layout.Frame(options)
    local middle = math.floor(width / 2)
    if options.accept and options.close ~= false then
        table.insert(lines, Layout.AcceptButton(options.accept, width, height, middle - 46, options.acceptTip))
        table.insert(lines, Layout.CloseButton(width, height, middle + 4, options.closeTip))
    elseif options.accept then
        table.insert(lines, Layout.AcceptButton(options.accept, width, height, nil, options.acceptTip))
    elseif options.close ~= false then
        table.insert(lines, Layout.CloseButton(width, height, nil, options.closeTip))
    end
    table.insert(lines, "</CHILDREN>")
    return table.concat(lines, "\r\n") .. "\r\n"
end

function Layout.Group(options)
    return { group = true, id = options.id, height = options.height, visible = options.visible ~= false,
        children = options.children or {} }
end

function Layout.ParseControls(text, controls)
    local lines = {}
    for line in string.gfind(text, "([^\r\n]+)") do
        local _, _, hex = string.find(line, "id=0x(%x+)")
        local _, _, left, top, right, bottom = string.find(line, "area=%((%-?%d+),(%-?%d+),(%-?%d+),(%-?%d+)%)")
        if hex and left then
            table.insert(controls, { id = tonumber(hex, 16), left = tonumber(left), top = tonumber(top),
                right = tonumber(right), bottom = tonumber(bottom), visible = string.find(line, "winflag_visible=no") == nil,
                line = line })
        else
            table.insert(lines, line)
        end
    end
    return lines
end

function Layout.StackItem(child)
    local item = { controls = {} }
    if type(child) == "table" and child.group then
        item.group = true
        item.id = child.id and Sims2UI.ControlId(child.id)
        item.visible = child.visible
        for index = 1, table.getn(child.children) do
            Layout.ParseControls(child.children[index], item.controls)
        end
    else
        Layout.ParseControls(child, item.controls)
        item.visible = false
        for index = 1, table.getn(item.controls) do
            if item.controls[index].visible then
                item.visible = true
            end
        end
    end
    local height = 0
    for index = 1, table.getn(item.controls) do
        height = math.max(height, item.controls[index].bottom)
    end
    item.height = type(child) == "table" and child.height or height
    return item
end

function Layout.Stack(options)
    local stack = { x = options.x or 0, y = options.y or 0, gap = options.gap or 0, items = {}, members = {} }
    Sims2UI.layoutStacks = Sims2UI.layoutStacks or {}
    table.insert(Sims2UI.layoutStacks, stack)
    local lines = {}
    local top = stack.y
    for index = 1, table.getn(options.children or {}) do
        local item = Layout.StackItem(options.children[index])
        table.insert(stack.items, item)
        item.top = top
        if item.group and item.id then
            stack.members[item.id] = { stack = stack, item = item }
        end
        for control = 1, table.getn(item.controls) do
            local entry = item.controls[control]
            stack.members[entry.id] = { stack = stack, item = item, control = entry }
            local line = string.gsub(entry.line, "area=%(%-?%d+,%-?%d+,%-?%d+,%-?%d+%)", "area=(" ..
                (stack.x + entry.left) .. "," .. (top + entry.top) .. "," .. (stack.x + entry.right) .. "," ..
                (top + entry.bottom) .. ")")
            if item.group and not item.visible then
                line = string.gsub(line, "winflag_visible=yes", "winflag_visible=no")
            end
            table.insert(lines, line)
        end
        if item.visible then
            top = top + item.height + stack.gap
        end
    end
    return table.concat(lines, "\r\n")
end
