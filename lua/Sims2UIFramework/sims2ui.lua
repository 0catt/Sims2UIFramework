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

function Sims2UI.Hex(text)
    return tonumber(text, 16)
end

function Sims2UI.IdText(id)
    return string.format("%.0f", id)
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

function Sims2UI.Notify(message)
    nUI.ShowTextNotification(1, "Sims2UI: " .. tostring(message))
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
        local ok, problem = pcall(handler, window, control, value, code)
        if not ok then
            Sims2UI.Notify(problem)
        end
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

function Sims2UI.SetRange(window, control, minimum, maximum)
    return S2UI_SetRange(window, Sims2UI.IdText(control), minimum, maximum)
end

function Sims2UI.GetInput(window, control)
    return S2UI_GetInput(window, Sims2UI.IdText(control))
end

function Sims2UI.SetInput(window, control, text)
    return S2UI_SetInput(window, Sims2UI.IdText(control), tostring(text))
end
