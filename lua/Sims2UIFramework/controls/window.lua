Sims2UI = Sims2UI or {}
Sims2UI.Layout = Sims2UI.Layout or {}

local Layout = Sims2UI.Layout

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
