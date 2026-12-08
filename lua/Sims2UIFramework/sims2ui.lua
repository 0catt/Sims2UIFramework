Sims2UI = Sims2UI or {}

Sims2UI.CloseButton = tonumber("22222222", 16)

Sims2UI.EventHandlers = {
    open = "OnOpen",
    click = "OnClick",
    check = "OnCheck",
    press = "OnPress",
    hover = "OnHover",
    release = "OnRelease",
    select = "OnSelect",
    change = "OnChange",
    notify = "OnNotify",
    close = "OnClose",
}

function Sims2UI.Available()
    return S2UI_Open ~= nil
end

function Sims2UI.Version()
    if not S2UI_Version then
        return nil
    end
    return S2UI_Version()
end

function Sims2UI.Hex(text)
    return tonumber(text, 16)
end

Sims2UI.FirstNamedId = tonumber("52A40000", 16)
Sims2UI.IdsByName = Sims2UI.IdsByName or { close = Sims2UI.CloseButton }
Sims2UI.NamesById = Sims2UI.NamesById or { [Sims2UI.CloseButton] = "close" }
Sims2UI.namedCount = Sims2UI.namedCount or 0

function Sims2UI.ControlId(control)
    if type(control) ~= "string" then
        return control
    end
    local id = Sims2UI.IdsByName[control]
    if not id then
        id = Sims2UI.FirstNamedId + Sims2UI.namedCount
        Sims2UI.namedCount = Sims2UI.namedCount + 1
        Sims2UI.IdsByName[control] = id
        Sims2UI.NamesById[id] = control
    end
    return id
end

Sims2UI.RadioGroups = Sims2UI.RadioGroups or {}
Sims2UI.RadioMembers = Sims2UI.RadioMembers or {}
Sims2UI.radioExpected = {}

function Sims2UI.AddRadio(name, group)
    if Sims2UI.RadioGroups[name] == group then
        return
    end
    Sims2UI.RadioGroups[name] = group
    local members = Sims2UI.RadioMembers[group]
    if not members then
        members = {}
        Sims2UI.RadioMembers[group] = members
    end
    table.insert(members, name)
end

function Sims2UI.SetRadioState(window, name, checked)
    if Sims2UI.GetChecked(window, name) == checked then
        return
    end
    Sims2UI.radioExpected[name] = checked and 1 or 0
    Sims2UI.SetChecked(window, name, checked)
end

function Sims2UI.SelectRadio(window, name)
    local members = Sims2UI.RadioMembers[Sims2UI.RadioGroups[name]] or {}
    for index = 1, table.getn(members) do
        Sims2UI.SetRadioState(window, members[index], members[index] == name)
    end
end

function Sims2UI.GetRadio(window, group)
    local members = Sims2UI.RadioMembers[group] or {}
    for index = 1, table.getn(members) do
        if Sims2UI.GetChecked(window, members[index]) then
            return members[index]
        end
    end
    return nil
end

function Sims2UI.HandleRadio(window, control, value)
    local name = Sims2UI.ControlName(control)
    if not Sims2UI.RadioGroups[name] then
        return false
    end
    local expected = Sims2UI.radioExpected[name]
    Sims2UI.radioExpected[name] = nil
    if expected == value then
        return true
    end
    if value == 0 then
        Sims2UI.SetRadioState(window, name, true)
        return true
    end
    Sims2UI.SelectRadio(window, name)
    return false
end

Sims2UI.Numbers = Sims2UI.Numbers or {}
Sims2UI.NumberArrows = Sims2UI.NumberArrows or {}

Sims2UI.layoutNumbers = {}
Sims2UI.layoutTabs = {}

function Sims2UI.AddNumber(name, minimum, maximum, step)
    table.insert(Sims2UI.layoutNumbers, name)
    Sims2UI.Numbers[name] = { min = minimum, max = maximum, step = step }
    Sims2UI.NumberArrows[name .. "Up"] = { name = name, step = step }
    Sims2UI.NumberArrows[name .. "Down"] = { name = name, step = -step }
end

function Sims2UI.ClampNumber(name, value)
    local range = Sims2UI.Numbers[name]
    if not range then
        return value
    end
    if not value then
        value = range.min
    end
    if value < range.min then
        value = range.min
    end
    if value > range.max then
        value = range.max
    end
    return value
end

function Sims2UI.GetNumber(window, control)
    return Sims2UI.ClampNumber(control, tonumber(Sims2UI.GetInput(window, control) or ""))
end

function Sims2UI.SetNumber(window, control, value)
    value = Sims2UI.ClampNumber(control, tonumber(value))
    Sims2UI.SetInput(window, control, tostring(value))
    return value
end

function Sims2UI.FixNumbers(window, names)
    for index = 1, table.getn(names) do
        local name = names[index]
        local text = Sims2UI.GetInput(window, name)
        if text then
            local value = Sims2UI.ClampNumber(name, tonumber(text))
            if tostring(value) ~= text then
                Sims2UI.SetInput(window, name, tostring(value))
            end
        end
    end
end

function Sims2UI.HandleNumberArrow(window, control)
    local arrow = Sims2UI.NumberArrows[Sims2UI.ControlName(control)]
    if not arrow then
        return nil
    end
    local before = Sims2UI.GetNumber(window, arrow.name)
    local after = Sims2UI.SetNumber(window, arrow.name, before + arrow.step)
    return arrow.name, after, after ~= before
end

Sims2UI.TabGroups = Sims2UI.TabGroups or {}
Sims2UI.TabOf = Sims2UI.TabOf or {}
Sims2UI.tabExpected = {}

function Sims2UI.AddTabs(group, pages, selected)
    table.insert(Sims2UI.layoutTabs, group)
    Sims2UI.TabGroups[group] = { pages = pages, selected = selected }
    for index = 1, table.getn(pages) do
        Sims2UI.TabOf[pages[index].name] = { group = group, index = index }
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
    local tabs = Sims2UI.TabGroups[group]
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
    local where = Sims2UI.TabOf[tab]
    if not where then
        return nil, "no tab " .. tostring(tab)
    end
    Sims2UI.TabGroups[where.group].selected = where.index
    Sims2UI.ShowTab(window, where.group)
    return true
end

function Sims2UI.GetTab(group)
    local tabs = Sims2UI.TabGroups[group]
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
    local where = Sims2UI.TabOf[name]
    if not where then
        return false
    end
    local expected = Sims2UI.tabExpected[name]
    Sims2UI.tabExpected[name] = nil
    if expected == value then
        return true
    end
    local tabs = Sims2UI.TabGroups[where.group]
    if tabs.selected == where.index then
        Sims2UI.SetTabChecked(window, name, true)
        return true
    end
    tabs.selected = where.index
    Sims2UI.ShowTab(window, where.group)
    return false, where.group, name
end

function Sims2UI.ControlName(id)
    return Sims2UI.NamesById[id] or id
end

function Sims2UI.IdText(control)
    return string.format("%.0f", Sims2UI.ControlId(control))
end

function Sims2UI.ToHex(number)
    local digits = "0123456789ABCDEF"
    local text = ""
    for _ = 1, 8 do
        local digit = math.mod(number, 16)
        text = string.sub(digits, digit + 1, digit + 1) .. text
        number = math.floor(number / 16)
    end
    return text
end

function Sims2UI.ImageFile(path)
    local full = string.gsub(tostring(path), "\\", "/")
    if string.find(full, "^%a:/") or string.find(full, "^/") then
        return full
    end
    return string.gsub(GetUserDirectory(), "\\", "/") .. "/Lua/" .. full
end

Sims2UI.imageKeys = {}

function Sims2UI.LoadImages(paths)
    if not S2UI_LoadImages then
        return nil, "this version of Sims2UIFramework cannot load image files"
    end
    local images = {}
    local failed = {}
    local missing = {}
    local files = {}
    for index = 1, table.getn(paths) do
        local key = Sims2UI.imageKeys[paths[index]]
        if key then
            images[paths[index]] = key
        else
            table.insert(missing, paths[index])
            table.insert(files, Sims2UI.ImageFile(paths[index]))
        end
    end
    if table.getn(missing) == 0 then
        return images, failed
    end
    local keys = S2UI_LoadImages(table.concat(files, "\n") .. "\n")
    local index = 0
    for key in string.gfind(keys or "", "([^\n]*)\n") do
        index = index + 1
        local path = missing[index]
        if path then
            if key ~= "" then
                images[path] = key
                Sims2UI.imageKeys[path] = key
            else
                table.insert(failed, path)
            end
        end
    end
    return images, failed
end

function Sims2UI.Image(path)
    local images = Sims2UI.LoadImages({ path })
    return images and images[path]
end

Sims2UI.NotificationSeconds = 30
if Sims2UI.GetModSetting then
    Sims2UI.NotificationSeconds = Sims2UI.GetModSetting(Sims2UI.FrameworkId, "notificationseconds", 30)
end

function Sims2UI.Notify(message, seconds)
    nUI.ShowTextNotification(1, tostring(message), 0, 0, seconds or Sims2UI.NotificationSeconds, 0)
end

function Sims2UI.Confirm(title, text)
    local L = Sims2UI.Layout
    local layout = L.Window({
        width = 420,
        height = 180,
        accept = "Sims2UI_ConfirmAccept",
        acceptTip = "Okay",
        closeTip = "Cancel",
        children = {
            L.Title({ x = 20, y = 16, width = 380, height = 34, text = title }),
            L.Text({ x = 24, y = 58, width = 372, height = 62, align = "center", text = text }),
        },
    })
    local confirmed = false
    Sims2UI.Open(layout, {
        OnClick = function(window, control)
            if control == "Sims2UI_ConfirmAccept" then
                confirmed = true
                Sims2UI.Close(window)
            end
        end,
    })
    return confirmed
end

function Sims2UI.MakeDispatch(handlers)
    handlers = handlers or {}
    local numbers = Sims2UI.layoutNumbers
    local tabGroups = Sims2UI.layoutTabs
    local stacks = Sims2UI.layoutStacks or {}
    Sims2UI.layoutNumbers = {}
    Sims2UI.layoutTabs = {}
    Sims2UI.layoutStacks = {}
    return function(window, event, control, value, code)
        if event == "open" and table.getn(stacks) > 0 then
            Sims2UI.WindowStacks[window] = Sims2UI.StackMemberMap(stacks)
        elseif event == "close" then
            Sims2UI.WindowStacks[window] = nil
            Sims2UI.StackStates[window] = nil
        end
        if event == "select" then
            value = value + 1
        end
        if event == "open" then
            Sims2UI.ShowAllTabs(window, tabGroups)
        elseif table.getn(numbers) > 0 then
            Sims2UI.FixNumbers(window, numbers)
        end
        if event == "click" then
            local number, value, changed = Sims2UI.HandleNumberArrow(window, control)
            if number then
                if changed and handlers.OnChange then
                    local ok, problem = pcall(handlers.OnChange, window, number, value)
                    if not ok then
                        Sims2UI.Notify("Sims2UI: " .. tostring(problem))
                    end
                end
                return
            end
        end
        if event == "check" and Sims2UI.HandleRadio(window, control, value) then
            return
        end
        if event == "check" then
            local handled, group, tab = Sims2UI.HandleTab(window, control, value)
            if handled then
                return
            end
            if group then
                if handlers.OnTab then
                    local ok, problem = pcall(handlers.OnTab, window, group, tab)
                    if not ok then
                        Sims2UI.Notify("Sims2UI: " .. tostring(problem))
                    end
                end
                return
            end
        end
        local name = Sims2UI.EventHandlers[event] or "OnNotify"
        local handler = handlers[name]
        if not handler then
            if event == "notify" or event == "hover" or event == "press" then
                return
            end
            handler = handlers.OnNotify
        end
        if not handler then
            return
        end
        local ok, problem = pcall(handler, window, Sims2UI.ControlName(control), value, code)
        if not ok then
            Sims2UI.Notify("Sims2UI: " .. tostring(problem))
        end
    end
end

function Sims2UI.Open(layout, handlers)
    if not Sims2UI.Available() then
        return nil, "Sims2UIFramework.asi is not loaded"
    end
    Sims2UI.radioExpected = {}
    local Dispatch = Sims2UI.MakeDispatch(handlers)
    if type(layout) == "string" then
        return S2UI_OpenText(layout, Dispatch)
    end
    return S2UI_Open(Sims2UI.IdText(layout), Dispatch)
end

function Sims2UI.Close(window)
    return S2UI_Close(window)
end

function Sims2UI.ScreenSize()
    return S2UI_ScreenSize()
end

Sims2UI.Anchor = {
    TopLeft = "top-left",
    Top = "top",
    TopRight = "top-right",
    Left = "left",
    Center = "center",
    Right = "right",
    BottomLeft = "bottom-left",
    Bottom = "bottom",
    BottomRight = "bottom-right",
}

Sims2UI.AnchorSides = {
    ["top-left"] = { "left", "top" },
    ["top"] = { "center", "top" },
    ["top-right"] = { "right", "top" },
    ["left"] = { "left", "center" },
    ["center"] = { "center", "center" },
    ["right"] = { "right", "center" },
    ["bottom-left"] = { "left", "bottom" },
    ["bottom"] = { "center", "bottom" },
    ["bottom-right"] = { "right", "bottom" },
}

function Sims2UI.PlaceAlong(side, offset, size, screen)
    if side == "right" or side == "bottom" then
        return screen - size - offset
    end
    if side == "center" then
        return math.floor((screen - size) / 2) + offset
    end
    return offset
end

Sims2UI.Attach = {
    Wants = "wants",
    Needs = "needs",
    SimChooser = "sim-chooser",
}

Sims2UI.AttachTargets = {
    ["wants"] = { show = "0x49064900", frame = { "0xA94E97F6", "0xA94E97E5", "0xA94E97F1", "0x2E9CAC56" },
        layouts = { expanded = "0x2E9CAC56" } },
    ["needs"] = { show = "0x49064905", frame = { "0xA94E97F5", "0xA94E97EC" } },
    ["sim-chooser"] = { show = "0x4BDEFFAB", frame = { "0x4BDEFFAB" } },
}

Sims2UI.CacheLookups = true
Sims2UI.lookupCache = nil

function Sims2UI.GameWindowArea(id)
    local cache = Sims2UI.lookupCache
    if not cache then
        return S2UI_GameWindowArea(id)
    end
    local found = cache[id]
    if not found then
        local left, top, right, bottom, shown = S2UI_GameWindowArea(id)
        found = { left, top, right, bottom, shown }
        cache[id] = found
    end
    return found[1], found[2], found[3], found[4], found[5]
end

function Sims2UI.FrameworkTick()
    if Sims2UI.CacheLookups then
        Sims2UI.lookupCache = {}
    end
    local ok, problem = pcall(function()
        if Sims2UI.BarTick then
            Sims2UI.BarTick()
        end
        if Sims2UI.FollowPanels then
            Sims2UI.FollowPanels()
        end
    end)
    Sims2UI.lookupCache = nil
    if not ok then
        error(problem)
    end
end

function Sims2UI.AttachArea(attach)
    local target = Sims2UI.AttachTargets[attach] or { show = attach, frame = { attach } }
    local _, _, _, _, shown = Sims2UI.GameWindowArea(target.show)
    if not shown then
        return nil
    end
    local left, top, right, bottom
    for index = 1, table.getn(target.frame) do
        local l, t, r, b, pieceShown = Sims2UI.GameWindowArea(target.frame[index])
        if l and pieceShown then
            left = left and math.min(left, l) or l
            top = top and math.min(top, t) or t
            right = right and math.max(right, r) or r
            bottom = bottom and math.max(bottom, b) or b
        end
    end
    return left, top, right, bottom
end

function Sims2UI.AttachLayout(attach)
    local target = Sims2UI.AttachTargets[attach]
    if not target or not target.layouts then
        return "normal"
    end
    for name, id in pairs(target.layouts) do
        local _, _, _, _, shown = Sims2UI.GameWindowArea(id)
        if shown then
            return name
        end
    end
    return "normal"
end

Sims2UI.Layer = {
    Over = "over",
    Under = "under",
}

function Sims2UI.PlaceUnder(window, options)
    if not S2UI_PlaceBelow or not S2UI_PlaceUnder then
        return nil, "Sims2UIFramework.asi does not support layers"
    end
    if not options or not options.attach then
        return nil, "a panel can only go under the game window it is attached to"
    end
    local target = Sims2UI.AttachTargets[options.attach] or { frame = { options.attach } }
    if options.layeredFor and S2UI_RaisePanel then
        S2UI_RaisePanel(window)
    end
    local placed = false
    for index = 1, table.getn(target.frame) do
        local _, _, _, _, shown = Sims2UI.GameWindowArea(target.frame[index])
        if shown and S2UI_PlaceBelow(window, target.frame[index]) then
            placed = true
        end
    end
    if not placed then
        return nil, "the game window " .. tostring(options.attach) .. " is not on screen"
    end
    if options.tuck and options.tuck > 0 then
        local left, top, right, bottom = S2UI_GetArea(window)
        if left then
            S2UI_PlaceUnder(window, left, bottom - options.tuck, right, bottom)
        end
    end
    return true
end

function Sims2UI.AttachTopArea(attach)
    local target = Sims2UI.AttachTargets[attach] or { show = attach, frame = { attach } }
    local _, _, _, _, shown = Sims2UI.GameWindowArea(target.show)
    if not shown then
        return nil
    end
    local pieces = {}
    local top
    for index = 1, table.getn(target.frame) do
        local l, t, r, b, pieceShown = Sims2UI.GameWindowArea(target.frame[index])
        if l and pieceShown then
            table.insert(pieces, { l, t, r, b })
            if not top or t < top then
                top = t
            end
        end
    end
    local left, right, bottom
    for index = 1, table.getn(pieces) do
        local piece = pieces[index]
        if piece[2] == top then
            left = left and math.min(left, piece[1]) or piece[1]
            right = right and math.max(right, piece[3]) or piece[3]
            bottom = bottom and math.max(bottom, piece[4]) or piece[4]
        end
    end
    return left, top, right, bottom
end

Sims2UI.Mode = {
    Live = "live",
    Buy = "buy",
    Build = "build",
    CreateASim = "create-a-sim",
    Neighborhood = "neighborhood",
}

Sims2UI.ModeWindows = {
    { mode = "create-a-sim", window = "0x6CB7EA1A" },
    { mode = "neighborhood", window = "0xC9615A3F" },
    { mode = "build", window = "0x17D986A3" },
    { mode = "buy", window = "0x37D986A2" },
    { mode = "live", window = "0x77D986A1" },
}

Sims2UI.ManagedPanels = {}

function Sims2UI.GetMode()
    for index = 1, table.getn(Sims2UI.ModeWindows) do
        local entry = Sims2UI.ModeWindows[index]
        local left, _, _, _, shown = Sims2UI.GameWindowArea(entry.window)
        if left and shown then
            return entry.mode
        end
    end
    return nil
end

function Sims2UI.PlaceBeside(side, offset, size, low, high, outside)
    if side == "center" then
        return math.floor((low + high - size) / 2) + offset
    end
    if outside then
        if side == "left" or side == "top" then
            return low - size - offset
        end
        return high + offset
    end
    if side == "left" or side == "top" then
        return low + offset
    end
    return high - size - offset
end

function Sims2UI.PlacePanel(window, options)
    options = options or {}
    local sides = { "left", "top" }
    if options.anchor then
        sides = Sims2UI.AnchorSides[options.anchor]
        if not sides then
            return nil, "unknown anchor " .. tostring(options.anchor)
        end
    end
    local left, top, right, bottom = S2UI_GetArea(window)
    if not left then
        return nil, "no such panel"
    end
    local width = right - left
    local height = bottom - top
    local newLeft, newTop
    if options.attach then
        local targetLeft, targetTop, targetRight, targetBottom = Sims2UI.AttachArea(options.attach)
        if not targetLeft then
            return nil, "the game window " .. tostring(options.attach) .. " is not on screen"
        end
        local besideHorizontally = not options.inside and sides[2] == "center" and sides[1] ~= "center"
        local besideVertically = not options.inside and not besideHorizontally
        if besideVertically and sides[2] == "top" then
            local edgeLeft, _, edgeRight = Sims2UI.AttachTopArea(options.attach)
            if edgeLeft then
                targetLeft, targetRight = edgeLeft, edgeRight
            end
        end
        newLeft = Sims2UI.PlaceBeside(sides[1], options.x or 0, width, targetLeft, targetRight, besideHorizontally)
        newTop = Sims2UI.PlaceBeside(sides[2], options.y or 0, height, targetTop, targetBottom, besideVertically)
    else
        local screenWidth, screenHeight = S2UI_ScreenSize()
        if not screenWidth then
            return nil, "no screen size"
        end
        newLeft = Sims2UI.PlaceAlong(sides[1], options.x or 0, width, screenWidth)
        newTop = Sims2UI.PlaceAlong(sides[2], options.y or 0, height, screenHeight)
    end
    local screenWidth, screenHeight = S2UI_ScreenSize()
    if screenWidth then
        newLeft = math.max(0, math.min(newLeft, screenWidth - width))
        newTop = math.max(0, math.min(newTop, screenHeight - height))
    end
    if newLeft ~= left or newTop ~= top then
        return S2UI_SetArea(window, newLeft, newTop, newLeft + width, newTop + height)
    end
    return true
end

function Sims2UI.InModes(modes, mode)
    if not modes then
        return true
    end
    for index = 1, table.getn(modes) do
        if modes[index] == mode then
            return true
        end
    end
    return false
end

function Sims2UI.FollowPanels()
    if not next(Sims2UI.ManagedPanels) then
        return
    end
    local mode = Sims2UI.GetMode()
    for window, options in pairs(Sims2UI.ManagedPanels) do
        if mode and options.reattach then
            options.reattach = nil
            if S2UI_ReattachPanel then
                S2UI_ReattachPanel(window)
            end
            if options.layer ~= Sims2UI.Layer.Under and S2UI_RaisePanel then
                S2UI_RaisePanel(window)
            end
        end
        local visible = not options.hidden and Sims2UI.InModes(options.modes, mode)
        if visible and options.attach then
            visible = Sims2UI.PlacePanel(window, options) and true or false
        end
        if visible and options.layer == Sims2UI.Layer.Under then
            local layout = Sims2UI.AttachLayout(options.attach)
            if (layout ~= options.layeredFor or options.relayer) and Sims2UI.PlaceUnder(window, options) then
                options.layeredFor = layout
                options.relayer = nil
            end
        end
        if visible ~= options.shown then
            options.shown = visible
            S2UI_ShowPanel(window, visible)
        end
    end
end

function Sims2UI.ForgetGameWindows()
    if S2UI_ForgetGameWindows then
        S2UI_ForgetGameWindows()
    end
    for _, options in pairs(Sims2UI.ManagedPanels or {}) do
        options.reattach = true
        if options.layer == Sims2UI.Layer.Under then
            options.relayer = true
        end
    end
end

if not Sims2UIForgetRegistered and AddGameCallback and Delegates then
    Sims2UIForgetRegistered = true
    if Delegates.OnLotLoaded then
        AddGameCallback(Delegates.OnLotLoaded, function()
            Sims2UI.ForgetGameWindows()
        end, 0)
    end
    if Delegates.OnNeighborhoodLoaded then
        AddGameCallback(Delegates.OnNeighborhoodLoaded, function()
            Sims2UI.ForgetGameWindows()
        end, 0)
    end
end

if not Sims2UIFollowRegistered and AddGameCallback and Delegates and Delegates.OnFrameUpdate then
    Sims2UIFollowRegistered = true
    local frames = 0
    AddGameCallback(Delegates.OnFrameUpdate, function()
        frames = frames + 1
        if frames >= 10 then
            frames = 0
            if Sims2UI and Sims2UI.FrameworkTick then
                Sims2UI.FrameworkTick()
            end
        end
    end)
end

function Sims2UI.OpenPanel(layout, handlers, options)
    if not S2UI_OpenPanel then
        return nil, "Sims2UIFramework.asi does not support panels"
    end
    options = options or {}
    if options.anchor and not Sims2UI.AnchorSides[options.anchor] then
        return nil, "unknown anchor " .. tostring(options.anchor)
    end
    if options.layer and options.layer ~= Sims2UI.Layer.Over and options.layer ~= Sims2UI.Layer.Under then
        return nil, "unknown layer " .. tostring(options.layer)
    end
    if options.layer == Sims2UI.Layer.Under and not options.attach then
        return nil, "a panel can only go under the game window it is attached to"
    end
    local window, problem = S2UI_OpenPanel(layout, Sims2UI.MakeDispatch(handlers))
    if not window then
        return nil, problem
    end
    if not options.attach and not options.modes then
        Sims2UI.PlacePanel(window, options)
        return window
    end
    if not options.attach then
        Sims2UI.PlacePanel(window, options)
    end
    local managed = {}
    for key, value in pairs(options) do
        managed[key] = value
    end
    managed.shown = true
    Sims2UI.ManagedPanels[window] = managed
    Sims2UI.FollowPanels()
    return window
end

function Sims2UI.ShowPanel(window, visible)
    local managed = Sims2UI.ManagedPanels[window]
    if managed then
        managed.hidden = not visible
        Sims2UI.FollowPanels()
        return true
    end
    return S2UI_ShowPanel(window, visible and true or false)
end

function Sims2UI.ClosePanel(window)
    Sims2UI.ManagedPanels[window] = nil
    return S2UI_Close(window)
end

function Sims2UI.SetText(window, control, text)
    return S2UI_SetText(window, Sims2UI.IdText(control), tostring(text))
end

Sims2UI.WindowStacks = Sims2UI.WindowStacks or {}
Sims2UI.StackStates = Sims2UI.StackStates or {}

function Sims2UI.StackMemberMap(stacks)
    local members = {}
    for index = 1, table.getn(stacks) do
        for id, member in pairs(stacks[index].members) do
            members[id] = member
        end
    end
    return members
end

function Sims2UI.StackState(window, stack)
    local states = Sims2UI.StackStates[window]
    if not states then
        states = {}
        Sims2UI.StackStates[window] = states
    end
    local state = states[stack]
    if not state then
        state = { controls = {}, groups = {}, tops = {} }
        for index = 1, table.getn(stack.items) do
            local item = stack.items[index]
            state.groups[item] = item.visible
            state.tops[item] = item.top
            for control = 1, table.getn(item.controls) do
                state.controls[item.controls[control].id] = item.controls[control].visible
            end
        end
        states[stack] = state
    end
    return state
end

function Sims2UI.StackItemVisible(state, item)
    if item.group then
        return state.groups[item]
    end
    for index = 1, table.getn(item.controls) do
        if state.controls[item.controls[index].id] then
            return true
        end
    end
    return false
end

function Sims2UI.ReflowStack(window, stack, state)
    local top = stack.y
    for index = 1, table.getn(stack.items) do
        local item = stack.items[index]
        if Sims2UI.StackItemVisible(state, item) then
            if state.tops[item] ~= top then
                state.tops[item] = top
                for control = 1, table.getn(item.controls) do
                    local entry = item.controls[control]
                    S2UI_SetControlArea(window, Sims2UI.IdText(entry.id), stack.x + entry.left, top + entry.top,
                        stack.x + entry.right, top + entry.bottom)
                end
            end
            top = top + item.height + stack.gap
        end
    end
end

function Sims2UI.SetStackVisible(window, member, visible)
    local state = Sims2UI.StackState(window, member.stack)
    local item = member.item
    local before = Sims2UI.StackItemVisible(state, item)
    local result = true
    if member.control then
        state.controls[member.control.id] = visible
        result = S2UI_SetVisible(window, Sims2UI.IdText(member.control.id), visible and (not item.group or state.groups[item]) and true or false)
    else
        state.groups[item] = visible
        for index = 1, table.getn(item.controls) do
            local entry = item.controls[index]
            S2UI_SetVisible(window, Sims2UI.IdText(entry.id), visible and state.controls[entry.id] and true or false)
        end
    end
    if Sims2UI.StackItemVisible(state, item) ~= before and S2UI_SetControlArea then
        Sims2UI.ReflowStack(window, member.stack, state)
    end
    return result
end

function Sims2UI.SetVisible(window, control, visible)
    local members = Sims2UI.WindowStacks[window]
    local member = members and members[Sims2UI.ControlId(control)]
    if member then
        return Sims2UI.SetStackVisible(window, member, visible and true or false)
    end
    return S2UI_SetVisible(window, Sims2UI.IdText(control), visible and true or false)
end

function Sims2UI.GetChecked(window, control)
    return S2UI_GetChecked(window, Sims2UI.IdText(control))
end

function Sims2UI.SetChecked(window, control, checked)
    return S2UI_SetChecked(window, Sims2UI.IdText(control), checked and true or false)
end

function Sims2UI.ListClear(window, control)
    return S2UI_ListClear(window, Sims2UI.IdText(control))
end

function Sims2UI.ListAdd(window, control, text)
    return S2UI_ListAdd(window, Sims2UI.IdText(control), tostring(text))
end

function Sims2UI.ListCount(window, control)
    return S2UI_ListCount(window, Sims2UI.IdText(control))
end

function Sims2UI.ListGetSelected(window, control)
    local index = S2UI_ListGetSelected(window, Sims2UI.IdText(control))
    if not index then
        return nil
    end
    return index + 1
end

function Sims2UI.ListSetSelected(window, control, index)
    return S2UI_ListSetSelected(window, Sims2UI.IdText(control), index - 1)
end

function Sims2UI.GetValue(window, control)
    return S2UI_GetValue(window, Sims2UI.IdText(control))
end

function Sims2UI.SetValue(window, control, value)
    return S2UI_SetValue(window, Sims2UI.IdText(control), value)
end

function Sims2UI.SetSimThumbnail(window, control, sim)
    if not S2UI_SetSimThumbnail then
        return false, "this version of Sims2UIFramework cannot show Sim thumbnails"
    end
    return S2UI_SetSimThumbnail(window, Sims2UI.IdText(control), sim)
end

function Sims2UI.SetRange(window, control, minimum, maximum)
    return S2UI_SetRange(window, Sims2UI.IdText(control), minimum, maximum)
end

function Sims2UI.GetInput(window, control)
    return S2UI_GetInput(window, Sims2UI.IdText(control))
end

function Sims2UI.SetInput(window, control, text)
    return S2UI_SetInput(window, Sims2UI.IdText(control), tostring(text))
end

function Sims2UI.ReloadLua()
    if not S2UI_ListLuaFiles then
        return 0, { "this version of Sims2UIFramework cannot list Lua files" }
    end
    local root = string.gsub(GetUserDirectory() .. "/Lua", "\\", "/")
    local list = S2UI_ListLuaFiles(root) or ""
    local registerCheat = RegisterCheat
    RegisterCheat = function() end
    local loaded = 0
    local failed = {}
    for path in string.gfind(list, "([^\n]+)") do
        local normalized = string.gsub(path, "\\", "/")
        local relative = string.sub(normalized, string.len(root) + 2)
        if string.find(relative, "/", 1, true) then
            local ok, problem = pcall(dofile, path)
            if ok then
                loaded = loaded + 1
            else
                failed[table.getn(failed) + 1] = tostring(problem)
            end
        end
    end
    RegisterCheat = registerCheat
    return loaded, failed
end

RegisterCheat("reloadlua", "reloadlua: Reloads every Lua file in the Lua folder.", function()
    Sims2UI.ReloadLuaAndReport()
end)
