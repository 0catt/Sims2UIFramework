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
    scrollend = "OnScrollEnd",
    notify = "OnNotify",
    close = "OnClose",
}

function Sims2UI.Available()
    return S2UI_Open ~= nil
end

function Sims2UI.WarnNotLoaded()
    if Sims2UI.Available() or Sims2UIWarned then
        return
    end
    Sims2UIWarned = true
    Sims2UI.Notify("Sims2UIFramework did not load, so mods that use it won't work. " ..
        "Check Sims2UIFramework.log in the game's TSBin folder.")
end

function Sims2UI.Version()
    if not S2UI_Version then
        return nil
    end
    return S2UI_Version()
end

Sims2UI.FirstNamedId = tonumber("52A40000", 16)
Sims2UI.idsByName = Sims2UI.idsByName or { close = Sims2UI.CloseButton }
Sims2UI.namesById = Sims2UI.namesById or { [Sims2UI.CloseButton] = "close" }
Sims2UI.namedCount = Sims2UI.namedCount or 0

function Sims2UI.ControlId(control)
    if type(control) ~= "string" then
        return control
    end
    local id = Sims2UI.idsByName[control]
    if not id then
        id = Sims2UI.FirstNamedId + Sims2UI.namedCount
        Sims2UI.namedCount = Sims2UI.namedCount + 1
        Sims2UI.idsByName[control] = id
        Sims2UI.namesById[id] = control
    end
    return id
end

function Sims2UI.ControlName(id)
    return Sims2UI.namesById[id] or id
end

function Sims2UI.IdArgument(control)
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

Sims2UI.DefaultNotificationSeconds = 30

function Sims2UI.Notify(message, seconds)
    if not seconds and Sims2UI.NotificationSeconds then
        seconds = Sims2UI.NotificationSeconds()
    end
    nUI.ShowTextNotification(1, tostring(message), 0, 0, seconds or Sims2UI.DefaultNotificationSeconds, 0)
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

Sims2UI.PendingLimit = 64

function Sims2UI.InLayout(layout, control)
    local id = "id=0x" .. string.lower(Sims2UI.ToHex(Sims2UI.ControlId(control)))
    return string.find(layout, id .. " ", 1, true) ~= nil or string.find(layout, id .. ">", 1, true) ~= nil
end

function Sims2UI.TakePending(field, layout, controlOf)
    local pending = Sims2UI[field] or {}
    local taken = {}
    local kept = {}
    for index = 1, table.getn(pending) do
        local entry = pending[index]
        local control = controlOf(entry)
        if type(layout) == "string" and control ~= nil and Sims2UI.InLayout(layout, control) then
            table.insert(taken, entry)
        else
            table.insert(kept, entry)
        end
    end
    while table.getn(kept) > Sims2UI.PendingLimit do
        table.remove(kept, 1)
    end
    Sims2UI[field] = kept
    return taken
end

function Sims2UI.MakeDispatch(handlers, layout)
    handlers = handlers or {}
    local numbers = Sims2UI.TakePending("layoutNumbers", layout, function(name) return name end)
    local tabGroups = Sims2UI.TakePending("layoutTabs", layout, Sims2UI.FirstTabPage)
    local stacks = Sims2UI.TakePending("layoutStacks", layout, Sims2UI.FirstStackMember)
    return function(window, event, control, value, code)
        if event == "open" and table.getn(stacks) > 0 then
            Sims2UI.windowStacks[window] = Sims2UI.StackMemberMap(stacks)
        elseif event == "close" then
            Sims2UI.windowStacks[window] = nil
            Sims2UI.stackStates[window] = nil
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
        if (event == "change" or event == "scrollend") and Sims2UI.HandleTabScroll(window, control, value) then
            return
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
    local Dispatch = Sims2UI.MakeDispatch(handlers, layout)
    if type(layout) == "string" then
        return S2UI_OpenText(layout, Dispatch)
    end
    return S2UI_Open(Sims2UI.IdArgument(layout), Dispatch)
end

function Sims2UI.Close(window)
    return S2UI_Close(window)
end

Sims2UI.AddedFrameId = tonumber("52A1FFFF", 16)

function Sims2UI.AddControls(window, children)
    if not S2UI_AddControls then
        return nil, "this needs Sims2UIFramework 0.5.0 or newer"
    end
    local lines = Sims2UI.Layout.Frame({ id = Sims2UI.AddedFrameId, width = 1, height = 1, background = false,
        children = children }, true)
    table.insert(lines, "</CHILDREN>")
    local text = table.concat(lines, "\r\n") .. "\r\n"
    local stacks = Sims2UI.TakePending("layoutStacks", text, Sims2UI.FirstStackMember)
    local added, problem = S2UI_AddControls(window, text)
    if not added then
        return nil, problem
    end
    if table.getn(stacks) > 0 then
        local members = Sims2UI.windowStacks[window] or {}
        for id, member in pairs(Sims2UI.StackMemberMap(stacks)) do
            members[id] = member
        end
        Sims2UI.windowStacks[window] = members
    end
    return added
end

function Sims2UI.RemoveControl(window, control)
    if not S2UI_RemoveControl then
        return Sims2UI.SetVisible(window, control, false)
    end
    local id = Sims2UI.ControlId(control)
    local members = Sims2UI.windowStacks[window]
    local member = members and members[id]
    local removed = false
    if member and not member.control then
        Sims2UI.SetStackVisible(window, member, false)
        for index = 1, table.getn(member.item.controls) do
            local entry = member.item.controls[index]
            S2UI_RemoveControl(window, Sims2UI.IdArgument(entry.id))
            members[entry.id] = nil
        end
        removed = true
    else
        if member then
            Sims2UI.SetStackVisible(window, member, false)
        end
        removed = S2UI_RemoveControl(window, Sims2UI.IdArgument(id))
    end
    if members then
        members[id] = nil
    end
    if type(control) == "string" and Sims2UI.idsByName[control] == id then
        Sims2UI.idsByName[control] = nil
    end
    return removed
end

function Sims2UI.ScreenSize()
    if not S2UI_ScreenSize then
        return nil, nil
    end
    return S2UI_ScreenSize()
end

function Sims2UI.SetPaused(paused)
    if not S2UI_SetPaused then
        return false
    end
    return S2UI_SetPaused(paused and true or false)
end

function Sims2UI.SimulatorReady()
    if not S2UI_SimulatorReady then
        return true
    end
    return S2UI_SimulatorReady()
end

function Sims2UI.SetText(window, control, text)
    return S2UI_SetText(window, Sims2UI.IdArgument(control), tostring(text))
end

function Sims2UI.SetTip(window, control, text)
    if not S2UI_SetTip then
        return false
    end
    return S2UI_SetTip(window, Sims2UI.IdArgument(control), tostring(text or ""))
end

function Sims2UI.SetArea(window, control, left, top, width, height)
    if not S2UI_SetControlArea then
        return false
    end
    local member = Sims2UI.StackMember(window, control)
    if member and member.control then
        return Sims2UI.SetStackControlArea(window, member, left, top, left + width, top + height)
    end
    return S2UI_SetControlArea(window, Sims2UI.IdArgument(control), left, top, left + width, top + height)
end

function Sims2UI.StackMember(window, control)
    local members = Sims2UI.windowStacks[window]
    return members and members[Sims2UI.ControlId(control)]
end

function Sims2UI.SetStackHeight(window, control, height)
    local member = Sims2UI.StackMember(window, control)
    if not member or not S2UI_SetControlArea then
        return false
    end
    return Sims2UI.SetStackItemHeight(window, member, height)
end

function Sims2UI.SetVisible(window, control, visible)
    local members = Sims2UI.windowStacks[window]
    local member = members and members[Sims2UI.ControlId(control)]
    if member then
        return Sims2UI.SetStackVisible(window, member, visible and true or false)
    end
    return S2UI_SetVisible(window, Sims2UI.IdArgument(control), visible and true or false)
end

function Sims2UI.GetChecked(window, control)
    return S2UI_GetChecked(window, Sims2UI.IdArgument(control))
end

function Sims2UI.SetChecked(window, control, checked)
    return S2UI_SetChecked(window, Sims2UI.IdArgument(control), checked and true or false)
end

function Sims2UI.ListClear(window, control)
    return S2UI_ListClear(window, Sims2UI.IdArgument(control))
end

function Sims2UI.ListAdd(window, control, text)
    return S2UI_ListAdd(window, Sims2UI.IdArgument(control), tostring(text))
end

function Sims2UI.ListCount(window, control)
    return S2UI_ListCount(window, Sims2UI.IdArgument(control))
end

function Sims2UI.ListGetSelected(window, control)
    local index = S2UI_ListGetSelected(window, Sims2UI.IdArgument(control))
    if not index then
        return nil
    end
    return index + 1
end

function Sims2UI.ListSetSelected(window, control, index)
    return S2UI_ListSetSelected(window, Sims2UI.IdArgument(control), index - 1)
end

function Sims2UI.GetValue(window, control)
    return S2UI_GetValue(window, Sims2UI.IdArgument(control))
end

function Sims2UI.SetValue(window, control, value)
    return S2UI_SetValue(window, Sims2UI.IdArgument(control), value)
end

function Sims2UI.SetSimThumbnail(window, control, sim)
    if not S2UI_SetSimThumbnail then
        return false, "this version of Sims2UIFramework cannot show Sim thumbnails"
    end
    return S2UI_SetSimThumbnail(window, Sims2UI.IdArgument(control), sim)
end

function Sims2UI.SetRange(window, control, minimum, maximum)
    return S2UI_SetRange(window, Sims2UI.IdArgument(control), minimum, maximum)
end

function Sims2UI.GetInput(window, control)
    return S2UI_GetInput(window, Sims2UI.IdArgument(control))
end

function Sims2UI.SetInput(window, control, text)
    return S2UI_SetInput(window, Sims2UI.IdArgument(control), tostring(text))
end

function Sims2UI.Trim(text)
    local _, _, trimmed = string.find(text, "^%s*(.-)%s*$")
    return trimmed or ""
end

function Sims2UI.FilePath(path)
    if S2UI_FilePath then
        return S2UI_FilePath(path) or path
    end
    return path
end

function Sims2UI.OpenFile(path, mode)
    return io.open(Sims2UI.FilePath(path), mode) or io.open(path, mode)
end

local function GameText(value)
    if type(value) == "string" and value ~= "" then
        return value
    end
    return nil
end

function Sims2UI.GetString(group, list, line)
    local ok, value = pcall(GetString, list, line + 1, group)
    return ok and GameText(value) or nil
end

function Sims2UI.GetObjectString(guid, list, line)
    if not pcall(GetCatalogName, guid) then
        return nil
    end
    local ok, value = pcall(GetStringBySelector, list, line + 1, guid)
    return ok and GameText(value) or nil
end

function Sims2UI.ReadTextFile(path)
    local file = Sims2UI.OpenFile(path, "r")
    if not file then
        return nil
    end
    local text = file:read("*a") or ""
    file:close()
    return text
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
            local ok, problem = pcall(dofile, Sims2UI.FilePath(path))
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
