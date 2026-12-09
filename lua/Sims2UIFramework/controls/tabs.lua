Sims2UI = Sims2UI or {}
Sims2UI.Layout = Sims2UI.Layout or {}

local Layout = Sims2UI.Layout

Layout.TabImageWidth = 42
Layout.TabImageHeight = 39
Layout.TabTextWidth = 100
Layout.TabTextHeight = 28
Layout.TabCorner = 28
Layout.TabGap = 0
Layout.TabLineColor = "(48,57,155)"

function Layout.TabLine(left, right, y)
    return "   <LEGACY clsid=GZWinBMP iid=IGZWinBMP id=" .. Layout.Id() .. " area=(" .. left .. "," .. (y - 1) .. "," ..
        right .. "," .. y .. ") fillcolor=" .. Layout.TabLineColor ..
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
        local controls = Layout.ParseChildren(tab.children)
        local ids = {}
        for control = 1, table.getn(controls) do
            table.insert(ids, controls[control].id)
        end
        pages[index] = { name = tab.id, ids = ids, controls = controls }
    end
    for index = 1, count do
        local controls = pages[index].controls
        for control = 1, table.getn(controls) do
            table.insert(lines, Layout.MoveControl(controls[control], contentX, contentY, index ~= selected))
        end
        pages[index].controls = nil
    end
    Sims2UI.AddTabs(options.id, pages, selected)
    return table.concat(lines, "\r\n")
end

Sims2UI.tabGroups = Sims2UI.tabGroups or {}
Sims2UI.tabOf = Sims2UI.tabOf or {}
Sims2UI.tabExpected = {}
Sims2UI.layoutTabs = {}

function Sims2UI.AddTabs(group, pages, selected)
    table.insert(Sims2UI.layoutTabs, group)
    Sims2UI.tabGroups[group] = { pages = pages, selected = selected }
    for index = 1, table.getn(pages) do
        Sims2UI.tabOf[pages[index].name] = { group = group, index = index }
    end
end

function Sims2UI.SetTabChecked(window, name, checked)
    if Sims2UI.GetChecked(window, name) == checked then
        return
    end
    Sims2UI.tabExpected[name] = checked and 1 or 0
    Sims2UI.SetChecked(window, name, checked)
end

function Sims2UI.ShowTab(window, group)
    local tabs = Sims2UI.tabGroups[group]
    if not tabs then
        return
    end
    for index = 1, table.getn(tabs.pages) do
        local page = tabs.pages[index]
        local shown = index == tabs.selected
        Sims2UI.SetTabChecked(window, page.name, shown)
        for child = 1, table.getn(page.ids) do
            Sims2UI.SetVisible(window, page.ids[child], shown)
        end
    end
end

function Sims2UI.SelectTab(window, tab)
    local where = Sims2UI.tabOf[tab]
    if not where then
        return nil, "no tab " .. tostring(tab)
    end
    Sims2UI.tabGroups[where.group].selected = where.index
    Sims2UI.ShowTab(window, where.group)
    return true
end

function Sims2UI.GetTab(group)
    local tabs = Sims2UI.tabGroups[group]
    if not tabs then
        return nil
    end
    return tabs.pages[tabs.selected].name
end

function Sims2UI.ShowAllTabs(window, groups)
    for index = 1, table.getn(groups) do
        Sims2UI.ShowTab(window, groups[index])
    end
end

function Sims2UI.HandleTab(window, control, value)
    local name = Sims2UI.ControlName(control)
    local where = Sims2UI.tabOf[name]
    if not where then
        return false
    end
    local expected = Sims2UI.tabExpected[name]
    Sims2UI.tabExpected[name] = nil
    if expected == value then
        return true
    end
    local tabs = Sims2UI.tabGroups[where.group]
    if tabs.selected == where.index then
        Sims2UI.SetTabChecked(window, name, true)
        return true
    end
    tabs.selected = where.index
    Sims2UI.ShowTab(window, where.group)
    return false, where.group, name
end

function Sims2UI.FirstTabPage(group)
    local tabs = Sims2UI.tabGroups[group]
    local first = tabs and tabs.pages[1]
    return first and first.name
end
