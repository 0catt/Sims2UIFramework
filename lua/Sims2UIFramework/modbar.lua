Sims2UI = Sims2UI or {}
Sims2UI.bar = Sims2UI.bar or { buttons = {}, page = 1, sequence = 0 }
Sims2UI.bar.expected = {}
Sims2UI.BarSettingsIcon = "Sims2UIFramework/assets/settings.png"
Sims2UI.BarBackground = "Sims2UIFramework/assets/modbar2.png"
Sims2UI.BarCustomBackground = "Sims2UIFramework/assets/custom/modbar.png"
Sims2UI.BarCustomSettings = "Sims2UIFramework/assets/custom/modbar.txt"
Sims2UI.BarCustomExpandedBackground = "Sims2UIFramework/assets/custom/modbar_expanded.png"
Sims2UI.BarIconWidth = 30
Sims2UI.BarIconHeight = 30
Sims2UI.BarPadding = 4
Sims2UI.BarTuck = 8 -- bar tuck is just extra height to hide the bar under the game's own ui. so it looks blended in
Sims2UI.BarSidePadding = 8
Sims2UI.BarGap = 2
Sims2UI.BarInset = 8
Sims2UI.BarExpandedShrink = 14
Sims2UI.BarOffset = 0
Sims2UI.BarWidth = 223
Sims2UI.BarShift = 0
Sims2UI.BarPrevious = "{499db772,cb002305}"
Sims2UI.BarNext = "{499db772,cb002300}"
Sims2UI.BarArrowWidth = 20
Sims2UI.BarArrowHeight = 21
Sims2UI.BarSeparator = "{499db772,ca2b0135}"
Sims2UI.BarSeparatorSpace = 10
Sims2UI.BarSeparatorHeight = 30
Sims2UI.BarDefaultOrder = 100
Sims2UIBarQueue = Sims2UIBarQueue or {}

function Sims2UI.BarEnabled()
    return Sims2UI.GetModSetting(Sims2UI.FrameworkId, "modbar", true)
end

function Sims2UI.BarHidden()
    if Sims2UIBarHidden == nil then
        return not Sims2UI.BarEnabled()
    end
    return Sims2UIBarHidden
end

function Sims2UI.CheckBarImage(button)
    if string.find(button.image, "^{") then
        return
    end
    local width, height = Sims2UI.PngSize(button.image)
    if not width then
        Sims2UI.Notify("Sims2UI: the bar icon for " .. button.id .. " " .. height .. ": " .. button.image)
        return
    end
    if width ~= 4 * Sims2UI.BarIconWidth or height ~= Sims2UI.BarIconHeight then
        Sims2UI.Notify("Sims2UI: the bar icon for " .. button.id .. " is " .. width .. "x" .. height ..
            ". Bar icons need four " .. Sims2UI.BarIconWidth .. "x" .. Sims2UI.BarIconHeight ..
            " states side by side (" .. (4 * Sims2UI.BarIconWidth) .. "x" .. Sims2UI.BarIconHeight .. ").")
    end
end

function Sims2UI.SortBarButtons()
    table.sort(Sims2UI.bar.buttons, function(first, second)
        local firstOrder = first.order or Sims2UI.BarDefaultOrder
        local secondOrder = second.order or Sims2UI.BarDefaultOrder
        if firstOrder ~= secondOrder then
            return firstOrder < secondOrder
        end
        return first.sequence < second.sequence
    end)
end

function Sims2UI.FindBarButton(id)
    for index = 1, table.getn(Sims2UI.bar.buttons) do
        if Sims2UI.bar.buttons[index].id == id then
            return Sims2UI.bar.buttons[index], index
        end
    end
    return nil
end

function Sims2UI.AddBarButton(button)
    if not button or not button.id or not button.image then
        return nil, "a bar button needs an id and an image"
    end
    Sims2UI.CheckBarImage(button)
    local existing, index = Sims2UI.FindBarButton(button.id)
    if existing then
        button.sequence = existing.sequence
        if button.enabled == nil then
            button.enabled = existing.enabled
        end
        if button.selected == nil then
            button.selected = existing.selected
        end
        Sims2UI.bar.buttons[index] = button
    else
        Sims2UI.bar.sequence = Sims2UI.bar.sequence + 1
        button.sequence = Sims2UI.bar.sequence
        table.insert(Sims2UI.bar.buttons, button)
    end
    Sims2UI.SortBarButtons()
    Sims2UI.RebuildBar()
    return true
end

function Sims2UI.SetBarButton(id, state)
    local button = Sims2UI.FindBarButton(id)
    if not button then
        return nil, "no bar button " .. tostring(id)
    end
    state = state or {}
    if state.enabled ~= nil then
        button.enabled = state.enabled and true or false
    end
    if state.selected ~= nil then
        button.selected = state.selected and true or false
    end
    if state.tip ~= nil then
        button.tip = state.tip
        Sims2UI.RebuildBar()
    elseif Sims2UIBarWindow then
        Sims2UI.ShowBarPage(Sims2UIBarWindow)
    end
    return true
end

function Sims2UI.RemoveBarButton(id)
    local button, index = Sims2UI.FindBarButton(id)
    if not button then
        return false
    end
    table.remove(Sims2UI.bar.buttons, index)
    Sims2UI.RebuildBar()
    return true
end

function Sims2UI.TakeBarQueue()
    if table.getn(Sims2UIBarQueue) > 0 then
        local queue = Sims2UIBarQueue
        Sims2UIBarQueue = {}
        for index = 1, table.getn(queue) do
            local ran, ok, problem = pcall(Sims2UI.AddBarButton, queue[index])
            if not ran then
                problem = ok
            end
            if not ran or not ok then
                Sims2UI.Notify("Sims2UI: could not add a bar button: " .. tostring(problem))
            end
        end
    end
end

function Sims2UI.BarIconsPerPage(width)
    local step = Sims2UI.BarIconWidth + Sims2UI.BarGap
    local space = width - 2 * Sims2UI.BarSidePadding - Sims2UI.BarIconWidth - Sims2UI.BarSeparatorSpace
    local count = table.getn(Sims2UI.bar.buttons)
    if count * step - Sims2UI.BarGap <= space then
        return count, false
    end
    space = space - 2 * (Sims2UI.BarArrowWidth + Sims2UI.BarGap)
    local perPage = math.floor((space + Sims2UI.BarGap) / step)
    if perPage < 1 then
        perPage = 1
    end
    return perPage, true
end

function Sims2UI.BarPageCount()
    local count = table.getn(Sims2UI.bar.buttons)
    local perPage = Sims2UI.bar.perPage or count
    if perPage < 1 or count == 0 then
        return 1
    end
    return math.ceil(count / perPage)
end

function Sims2UI.BarFrameWidth()
    local left, _, right = Sims2UI.AttachTopArea(Sims2UI.Attach.Wants)
    if left then
        return right - left
    end
    return nil
end


---CleanUI has a slightly different UI size so simply replacing the asset is not enough
---created a file modfile.txt with configurable values that allows to set this for your own asset, if you use something that is not clean ui.
Sims2UI.BarCustomOptions = {
    inset = { field = "BarInset" },
    padding = { field = "BarSidePadding" },
    gap = { field = "BarGap" },
    shrink = { field = "BarExpandedShrink" },
    tuck = { field = "BarTuck" },
    offset = { field = "BarOffset", signed = true },
    shift = { field = "BarShift", signed = true },
}

Sims2UI.BarDefaults = {}
for _, option in pairs(Sims2UI.BarCustomOptions) do
    Sims2UI.BarDefaults[option.field] = Sims2UI[option.field]
end

function Sims2UI.HasBarCustomBackground()
    return Sims2UI.PngSize(Sims2UI.BarCustomBackground) or Sims2UI.PngSize(Sims2UI.BarCustomExpandedBackground)
end

function Sims2UI.ReadBarCustomSettings()
    local sections = { default = {}, expanded = {} }
    local text = Sims2UI.ReadTextFile(Sims2UI.ImageFile(Sims2UI.BarCustomSettings))
    if not text then
        return sections
    end
    local section = sections.default
    for line in string.gfind(text, "[^\r\n]+") do
        local _, _, header = string.find(line, "^%s*%[%s*(%a+)%s*%]%s*$")
        if header then
            section = sections[string.lower(header)]
        elseif section then
            local _, _, name, value = string.find(line, "^%s*(%a+)%s*=%s*(%-?%d+)%s*$")
            local option = name and Sims2UI.BarCustomOptions[string.lower(name)]
            local number = tonumber(value)
            if option and number and (option.signed or number >= 0) then
                section[option.field] = number
            end
        end
    end
    return sections
end

function Sims2UI.ApplyBarCustomSettings(expanded)
    for field, value in pairs(Sims2UI.BarDefaults) do
        Sims2UI[field] = value
    end
    if not Sims2UI.HasBarCustomBackground() then
        return
    end
    local sections = Sims2UI.ReadBarCustomSettings()
    for field, value in pairs(sections.default) do
        Sims2UI[field] = value
    end
    if expanded then
        for field, value in pairs(sections.expanded) do
            Sims2UI[field] = value
        end
    end
end

function Sims2UI.BuildBarLayout()
    local L = Sims2UI.Layout
    local count = table.getn(Sims2UI.bar.buttons)
    local width = Sims2UI.BarWidth
    local frameWidth = Sims2UI.BarFrameWidth()
    Sims2UI.bar.frameWidth = frameWidth
    local expanded = frameWidth ~= nil and Sims2UI.AttachLayout(Sims2UI.Attach.Wants) == "expanded"
    Sims2UI.bar.expanded = expanded
    Sims2UI.ApplyBarCustomSettings(expanded)
    if frameWidth then
        local inset = Sims2UI.BarInset
        local narrowest = 2 * Sims2UI.BarSidePadding + Sims2UI.BarIconWidth
        if frameWidth - 2 * inset < narrowest then
            inset = Sims2UI.BarDefaults.BarInset
        end
        width = frameWidth - 2 * inset
        if expanded then
            width = width - Sims2UI.BarExpandedShrink
        end
    end
    local height = Sims2UI.BarIconHeight + 2 * Sims2UI.BarPadding
    Sims2UI.bar.width = width
    Sims2UI.bar.height = height
    local perPage, paged = Sims2UI.BarIconsPerPage(width)
    Sims2UI.bar.perPage = perPage
    Sims2UI.bar.paged = paged
    local settingsX = width - Sims2UI.BarSidePadding - Sims2UI.BarIconWidth
    local iconsX = Sims2UI.BarSidePadding
    local children = {}
    if paged then
        local arrowY = Sims2UI.BarPadding + math.floor((Sims2UI.BarIconHeight - Sims2UI.BarArrowHeight) / 2)
        local nextX = settingsX - Sims2UI.BarSeparatorSpace - Sims2UI.BarArrowWidth
        iconsX = iconsX + Sims2UI.BarArrowWidth + Sims2UI.BarGap
        if expanded then
            local space = nextX - Sims2UI.BarGap - iconsX
            local used = perPage * Sims2UI.BarIconWidth + (perPage - 1) * Sims2UI.BarGap
            iconsX = iconsX + math.floor((space - used) / 2)
        end
        local arrows = {
            { "bar_previous", Sims2UI.BarSidePadding, Sims2UI.BarPrevious, "Previous" },
            { "bar_next", nextX, Sims2UI.BarNext, "Next" },
        }
        for index = 1, 2 do
            local arrow = arrows[index]
            table.insert(children, L.Button({ id = arrow[1], x = arrow[2], y = arrowY, width = Sims2UI.BarArrowWidth,
                height = Sims2UI.BarArrowHeight, image = arrow[3], tip = arrow[4], showCaption = false }))
            table.insert(children, L.Button({ id = arrow[1] .. "Off", x = arrow[2], y = arrowY, width = Sims2UI.BarArrowWidth,
                height = Sims2UI.BarArrowHeight, image = arrow[3], showCaption = false, enabled = false }))
        end
    end
    for index = 1, count do
        local button = Sims2UI.bar.buttons[index]
        local slot = math.mod(index - 1, perPage)
        local x = iconsX + slot * (Sims2UI.BarIconWidth + Sims2UI.BarGap)
        local twins = {
            { "", "standard", true },
            { "Off", "standard", false },
            { "On", "toggle", true },
        }
        for twin = 1, 3 do
            table.insert(children, L.Button({
                id = "bar_" .. button.id .. twins[twin][1],
                x = x,
                y = Sims2UI.BarPadding,
                width = Sims2UI.BarIconWidth,
                height = Sims2UI.BarIconHeight,
                image = button.image,
                tip = button.tip,
                showCaption = false,
                style = twins[twin][2],
                enabled = twins[twin][3],
            }))
        end
    end
    table.insert(children, L.Image({
        x = settingsX - math.floor(Sims2UI.BarSeparatorSpace / 2) - 2,
        y = Sims2UI.BarPadding + math.floor((Sims2UI.BarIconHeight - Sims2UI.BarSeparatorHeight) / 2),
        width = 3,
        height = Sims2UI.BarSeparatorHeight,
        image = Sims2UI.BarSeparator,
        edge = false,
    }))
    table.insert(children, L.Button({
        id = "bar_settings",
        x = settingsX,
        y = Sims2UI.BarPadding,
        width = Sims2UI.BarIconWidth,
        height = Sims2UI.BarIconHeight,
        image = Sims2UI.BarSettingsIcon,
        tip = "Mod settings",
        showCaption = false,
    }))
    return L.Panel({ width = width, height = height, background = false, children = children })
end

function Sims2UI.BarBackgroundImage()
    if Sims2UI.bar.expanded and Sims2UI.PngSize(Sims2UI.BarCustomExpandedBackground) then
        return Sims2UI.BarCustomExpandedBackground
    end
    if Sims2UI.PngSize(Sims2UI.BarCustomBackground) then
        return Sims2UI.BarCustomBackground
    end
    return Sims2UI.BarBackground
end

function Sims2UI.BuildBarBackgroundLayout()
    return Sims2UI.Layout.Panel({
        width = Sims2UI.bar.width,
        height = Sims2UI.bar.height + Sims2UI.BarTuck,
        background = Sims2UI.BarBackgroundImage(),
    })
end

function Sims2UI.ShowBarPage(window)
    local pages = Sims2UI.BarPageCount()
    if Sims2UI.bar.page > pages then
        Sims2UI.bar.page = pages
    end
    if Sims2UI.bar.page < 1 then
        Sims2UI.bar.page = 1
    end
    local perPage = Sims2UI.bar.perPage
    local first = (Sims2UI.bar.page - 1) * perPage + 1
    for index = 1, table.getn(Sims2UI.bar.buttons) do
        local button = Sims2UI.bar.buttons[index]
        local name = "bar_" .. button.id
        local shown = index >= first and index < first + perPage
        local enabled = button.enabled ~= false
        local selected = enabled and button.selected and true or false
        Sims2UI.SetVisible(window, name, shown and enabled and not selected)
        Sims2UI.SetVisible(window, name .. "Off", shown and not enabled)
        Sims2UI.SetVisible(window, name .. "On", shown and selected)
        if selected then
            Sims2UI.KeepBarChecked(window, name .. "On")
        end
    end
    if Sims2UI.bar.paged then
        local hasPrevious = Sims2UI.bar.page > 1
        local hasNext = Sims2UI.bar.page < pages
        Sims2UI.SetVisible(window, "bar_previous", hasPrevious)
        Sims2UI.SetVisible(window, "bar_previousOff", not hasPrevious)
        Sims2UI.SetVisible(window, "bar_next", hasNext)
        Sims2UI.SetVisible(window, "bar_nextOff", not hasNext)
    end
end

function Sims2UI.KeepBarChecked(window, name)
    if Sims2UI.GetChecked(window, name) then
        return
    end
    Sims2UI.bar.expected[name] = 1
    Sims2UI.SetChecked(window, name, true)
end

function Sims2UI.BarCheck(window, control, value)
    local expected = Sims2UI.bar.expected[control]
    Sims2UI.bar.expected[control] = nil
    if expected == value then
        return
    end
    if value == 0 and string.find(control, "On$") then
        Sims2UI.KeepBarChecked(window, control)
    end
end

function Sims2UI.BarClick(window, control)
    if control == "bar_settings" then
        Sims2UI.OpenSettings()
        return
    end
    if control == "bar_previous" or control == "bar_next" then
        if control == "bar_previous" then
            Sims2UI.bar.page = Sims2UI.bar.page - 1
        else
            Sims2UI.bar.page = Sims2UI.bar.page + 1
        end
        Sims2UI.ShowBarPage(window)
        return
    end
    for index = 1, table.getn(Sims2UI.bar.buttons) do
        local button = Sims2UI.bar.buttons[index]
        local name = "bar_" .. button.id
        if (control == name or control == name .. "On") and button.onClick then
            local ok, problem = pcall(button.onClick)
            if not ok then
                Sims2UI.Notify("Sims2UI: the " .. button.id .. " button failed: " .. tostring(problem))
            end
            return
        end
    end
end

local function LogStatus(name)
    if S2UI_LogStatus then
        S2UI_LogStatus(name)
    end
end

function Sims2UI.OpenBar()
    if Sims2UIBarWindow or Sims2UI.BarHidden() then
        return
    end
    local layout = Sims2UI.BuildBarLayout()
    Sims2UIBarBackground = Sims2UI.OpenPanel(Sims2UI.BuildBarBackgroundLayout(), {}, {
        modes = { Sims2UI.Mode.Live },
        attach = Sims2UI.Attach.Wants,
        anchor = Sims2UI.Anchor.Top,
        x = Sims2UI.BarShift,
        y = Sims2UI.BarOffset - Sims2UI.BarTuck,
        layer = Sims2UI.Layer.Under,
        tuck = Sims2UI.BarTuck,
    })
    local window, problem = Sims2UI.OpenPanel(layout, { OnOpen = Sims2UI.ShowBarPage, OnClick = Sims2UI.BarClick, OnCheck = Sims2UI.BarCheck }, {
        modes = { Sims2UI.Mode.Live },
        attach = Sims2UI.Attach.Wants,
        anchor = Sims2UI.Anchor.Top,
        x = Sims2UI.BarShift,
        y = Sims2UI.BarOffset,
    })
    if not window then
        Sims2UI.CloseBar()
        LogStatus("bar-failed")
        Sims2UI.Notify("Sims2UI: could not open the mod bar: " .. tostring(problem))
        return
    end
    Sims2UIBarWindow = window
    LogStatus("bar-opened")
end

function Sims2UI.CloseBar()
    if Sims2UIBarWindow then
        Sims2UI.ClosePanel(Sims2UIBarWindow)
        Sims2UIBarWindow = nil
    end
    if Sims2UIBarBackground then
        Sims2UI.ClosePanel(Sims2UIBarBackground)
        Sims2UIBarBackground = nil
    end
end

function Sims2UI.RebuildBar()
    if Sims2UIBarWindow then
        Sims2UI.CloseBar()
        Sims2UI.bar.pending = true
    end
end

function Sims2UI.ShowBar(visible)
    Sims2UIBarHidden = not visible
    if visible then
        Sims2UI.bar.pending = true
    else
        Sims2UI.CloseBar()
    end
end

function Sims2UI.BarTick()
    if Sims2UI.reloadPending then
        Sims2UI.reloadPending = false
        Sims2UI.ReloadLuaAndReport()
        return
    end
    Sims2UI.TakeBarQueue()
    if Sims2UIBarWindow and not Sims2UI.bar.pending then
        local frameWidth = Sims2UI.BarFrameWidth()
        local expanded = frameWidth ~= nil and Sims2UI.AttachLayout(Sims2UI.Attach.Wants) == "expanded"
        if frameWidth and (frameWidth ~= Sims2UI.bar.frameWidth or expanded ~= Sims2UI.bar.expanded) then
            Sims2UI.RebuildBar()
        end
    end
    if Sims2UI.bar.pending and Sims2UI.GetMode() then
        Sims2UI.bar.pending = false
        Sims2UI.OpenBar()
    end
end

if (Sims2UIBarWindow or Sims2UIBarBackground) and S2UI_Close then
    if Sims2UIBarWindow then
        S2UI_Close(Sims2UIBarWindow)
    end
    if Sims2UIBarBackground then
        S2UI_Close(Sims2UIBarBackground)
    end
    Sims2UIBarWindow = nil
    Sims2UIBarBackground = nil
    Sims2UI.bar.pending = true
end

if not Sims2UIBarRegistered and AddGameCallback and Delegates and Delegates.OnLotLoaded then
    Sims2UIBarRegistered = true
    AddGameCallback(Delegates.OnLotLoaded, function()
        Sims2UI.RebuildBar()
        Sims2UI.bar.pending = true
    end)
end

RegisterCheat("modbar", "modbar: Shows or hides the Sims2UI mod bar above the Wants panel.", function()
    local hide = not Sims2UI.BarHidden()
    Sims2UI.ShowBar(not hide)
    Sims2UI.Notify("Sims2UI: mod bar " .. (hide and "hidden" or "shown"))
end)
