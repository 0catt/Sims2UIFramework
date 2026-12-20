Sims2UI = Sims2UI or {}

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

Sims2UI.Layer = {
    Over = "over",
    Under = "under",
}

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

Sims2UI.managedPanels = {}
Sims2UI.lookupCache = nil

function Sims2UI.GameWindowArea(id)
    if not S2UI_GameWindowArea then
        return nil
    end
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

function Sims2UI.LayerUnder(window, options)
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

function Sims2UI.FollowPanels()
    if not next(Sims2UI.managedPanels) then
        return
    end
    local mode = Sims2UI.GetMode()
    for window, options in pairs(Sims2UI.managedPanels) do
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
            if (layout ~= options.layeredFor or options.relayer) and Sims2UI.LayerUnder(window, options) then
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

local function LogStatus(name)
    if S2UI_LogStatus then
        S2UI_LogStatus(name)
    end
end

function Sims2UI.FrameworkTick()
    if not Sims2UI.Available() then
        return
    end
    Sims2UI.lookupCache = {}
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
        if Sims2UI.tickProblem ~= tostring(problem) then
            Sims2UI.tickProblem = tostring(problem)
            LogStatus("tick-failed")
        end
        error(problem)
    end
end

function Sims2UI.ForgetGameWindows()
    if S2UI_ForgetGameWindows then
        S2UI_ForgetGameWindows()
    end
    for _, options in pairs(Sims2UI.managedPanels or {}) do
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
            Sims2UILotLoaded = true
            if Sims2UIFramesRunning then
                LogStatus("lot-frames")
            else
                LogStatus("lot-no-frames")
            end
            Sims2UI.WarnNotLoaded()
            Sims2UI.ForgetGameWindows()
        end, 0)
    end
    if Delegates.OnNeighborhoodLoaded then
        AddGameCallback(Delegates.OnNeighborhoodLoaded, function()
            Sims2UI.ForgetGameWindows()
        end, 0)
    end
end

Sims2UITickQueue = Sims2UITickQueue or {}
Sims2UI.tickCallbacks = Sims2UI.tickCallbacks or {}
Sims2UI.tickOrder = Sims2UI.tickOrder or {}

function Sims2UI.OnTick(id, callback)
    if type(id) ~= "string" or type(callback) ~= "function" then
        return nil, "OnTick needs an id and a function"
    end
    if not Sims2UI.tickCallbacks[id] then
        table.insert(Sims2UI.tickOrder, id)
    end
    Sims2UI.tickCallbacks[id] = callback
    return true
end

function Sims2UI.RunTicks()
    if table.getn(Sims2UITickQueue) > 0 then
        local queue = Sims2UITickQueue
        Sims2UITickQueue = {}
        for index = 1, table.getn(queue) do
            Sims2UI.OnTick(queue[index].id, queue[index].callback)
        end
    end
    for index = 1, table.getn(Sims2UI.tickOrder) do
        local callback = Sims2UI.tickCallbacks[Sims2UI.tickOrder[index]]
        if callback then
            pcall(callback)
        end
    end
end

if not Sims2UIFollowRegistered and AddGameCallback and Delegates and Delegates.OnFrameUpdate then
    Sims2UIFollowRegistered = true
    local frames = 0
    AddGameCallback(Delegates.OnFrameUpdate, function()
        if not Sims2UIFramesRunning then
            Sims2UIFramesRunning = true
            LogStatus("frames-running")
        end
        Sims2UI.RunTicks()
        frames = frames + 1
        if frames >= 10 then
            frames = 0
            if Sims2UI and Sims2UI.FrameworkTick then
                pcall(Sims2UI.FrameworkTick)
            end
        end
    end)
end

if not Sims2UITickerStarted and S2UI_StartTicker then
    local waited = 0
    local enabled = nil
    Sims2UITickerStarted = S2UI_StartTicker(function()
        if enabled == nil and Sims2UI.TickerEnabled then
            local ok, value = pcall(Sims2UI.TickerEnabled)
            enabled = not ok or value
        end
        if Sims2UIFramesRunning or not Sims2UILotLoaded then
            return
        end
        if waited < 20 then
            waited = waited + 1
            return
        end
        if not Sims2UITickerRunning then
            Sims2UITickerRunning = true
            LogStatus(enabled and "ticker-running" or "ticker-off")
        end
        if not enabled then
            return
        end
        if Sims2UI.FrameworkTick then
            pcall(Sims2UI.FrameworkTick)
        end
        Sims2UI.RunTicks()
    end, 150)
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
    local window, problem = S2UI_OpenPanel(layout, Sims2UI.MakeDispatch(handlers, layout))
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
    Sims2UI.managedPanels[window] = managed
    Sims2UI.FollowPanels()
    return window
end

function Sims2UI.ShowPanel(window, visible)
    local managed = Sims2UI.managedPanels[window]
    if managed then
        managed.hidden = not visible
        Sims2UI.FollowPanels()
        return true
    end
    return S2UI_ShowPanel(window, visible and true or false)
end

function Sims2UI.ClosePanel(window)
    Sims2UI.managedPanels[window] = nil
    return S2UI_Close(window)
end
