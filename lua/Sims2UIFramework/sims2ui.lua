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

Sims2UI.NotificationSeconds = 30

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
            L.Title({ area = { 20, 16, 400, 50 }, text = title }),
            L.Text({ area = { 24, 58, 396, 120 }, align = "center", text = text }),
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

function Sims2UI.Open(layout, handlers)
    if not Sims2UI.Available() then
        return nil, "Sims2UIFramework.asi is not loaded"
    end
    handlers = handlers or {}
    local function Dispatch(window, event, control, value, code)
        if event == "select" then
            value = value + 1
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
    if type(layout) == "string" then
        return S2UI_OpenText(layout, Dispatch)
    end
    return S2UI_Open(Sims2UI.IdText(layout), Dispatch)
end

function Sims2UI.Close(window)
    return S2UI_Close(window)
end

function Sims2UI.SetText(window, control, text)
    return S2UI_SetText(window, Sims2UI.IdText(control), tostring(text))
end

function Sims2UI.SetVisible(window, control, visible)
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
    local loaded, failed = Sims2UI.ReloadLua()
    if table.getn(failed) == 0 then
        Sims2UI.Notify("Sims2UI: reloaded " .. loaded .. " Lua files.")
    else
        Sims2UI.Notify("Sims2UI: reloaded " .. loaded .. " Lua files, " .. table.getn(failed) .. " failed: " .. table.concat(failed, "; "))
    end
end)
