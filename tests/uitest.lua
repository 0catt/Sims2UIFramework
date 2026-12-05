Sims2UITest = Sims2UITest or {}

Sims2UITest.Layout = tonumber("52A10001", 16)
Sims2UITest.ExtraLayout = tonumber("52A10002", 16)

Sims2UITest.Ids = {
    status = tonumber("52A11002", 16),
    button = tonumber("52A11010", 16),
    checkbox = tonumber("52A11011", 16),
    toggle = tonumber("52A11013", 16),
    list = tonumber("52A11020", 16),
    slider = tonumber("52A11030", 16),
    edit = tonumber("52A11040", 16),
    extra = tonumber("52A11050", 16),
}

Sims2UITest.Seasons = { "Spring", "Summer", "Fall", "Winter" }

function Sims2UITest.Show(window, text)
    Sims2UI.SetText(window, Sims2UITest.Ids.status, text)
end

function Sims2UITest.Describe(control)
    for name, id in pairs(Sims2UITest.Ids) do
        if id == control then
            return name
        end
    end
    return Sims2UI.ToHex(control)
end

function Sims2UITest.OpenExtra()
    Sims2UI.Open(Sims2UITest.ExtraLayout, {
        OnClick = function(window, control)
            Sims2UITest.Show(window, "Clicked " .. Sims2UI.ToHex(control))
        end,
        OnSelect = function(window, control, value, code)
            Sims2UITest.Show(window, "Selected " .. value .. " in " .. Sims2UI.ToHex(control) .. " (code " .. Sims2UI.ToHex(code) .. ")")
        end,
        OnNotify = function(window, control, value, code)
            Sims2UITest.Show(window, "Code " .. Sims2UI.ToHex(code) .. " from " .. Sims2UI.ToHex(control) .. ", value " .. value)
        end,
    })
end

function Sims2UITest.Open()
    local ids = Sims2UITest.Ids
    return Sims2UI.Open(Sims2UITest.Layout, {
        OnOpen = function(window)
            for index = 1, table.getn(Sims2UITest.Seasons) do
                Sims2UI.ListAdd(window, ids.list, Sims2UITest.Seasons[index])
            end
            Sims2UI.ListSetSelected(window, ids.list, 2)
            Sims2UI.SetValue(window, ids.slider, 25)
            Sims2UI.SetInput(window, ids.edit, "Hello from Lua")
            Sims2UITest.Show(window, "Opened. The list has " .. tostring(Sims2UI.ListCount(window, ids.list)) ..
                " items, item " .. tostring(Sims2UI.ListGetSelected(window, ids.list)) .. " is selected.")
        end,
        OnClick = function(window, control)
            if control == ids.button then
                local checked = Sims2UI.GetChecked(window, ids.checkbox)
                Sims2UITest.quietCheck = ids.checkbox
                Sims2UI.SetChecked(window, ids.checkbox, not checked)
                Sims2UITest.Show(window, "Checkbox flipped. Input: \"" .. tostring(Sims2UI.GetInput(window, ids.edit)) ..
                    "\", slider: " .. tostring(Sims2UI.GetValue(window, ids.slider)))
            elseif control == ids.extra then
                Sims2UITest.OpenExtra()
                Sims2UITest.Show(window, "Back from the second window.")
            else
                Sims2UITest.Show(window, "Clicked " .. Sims2UITest.Describe(control) .. ", checked is " ..
                    tostring(Sims2UI.GetChecked(window, control)))
            end
        end,
        OnCheck = function(window, control, value)
            if control == ids.button then
                return
            end
            if control == Sims2UITest.quietCheck then
                Sims2UITest.quietCheck = nil
                return
            end
            Sims2UITest.Show(window, Sims2UITest.Describe(control) .. " is now " .. (value == 1 and "checked" or "unchecked"))
        end,
        OnRelease = function(window, control, value)
            Sims2UITest.Show(window, Sims2UITest.Describe(control) .. " released at " .. value)
        end,
        OnSelect = function(window, control, value)
            Sims2UITest.Show(window, "Selected item " .. value .. " (" .. tostring(Sims2UITest.Seasons[value]) ..
                ") in " .. Sims2UITest.Describe(control))
        end,
        OnChange = function(window, control, value)
            Sims2UITest.Show(window, Sims2UITest.Describe(control) .. " changed to " .. value)
        end,
        OnNotify = function(window, control, value, code)
            Sims2UITest.Show(window, "Code " .. Sims2UI.ToHex(code) .. " from " .. Sims2UITest.Describe(control) ..
                ", value " .. value)
        end,
    })
end

RegisterCheat("uitest", "uitest: Opens the Sims2UI test window.", function()
    if not Sims2UI or not Sims2UI.Available() then
        nUI.ShowTextNotification(1, "Sims2UI test: the framework is not loaded (Sims2UIFramework.asi or sims2ui.lua missing).")
        return
    end
    local ok, problem = Sims2UITest.Open()
    if not ok then
        Sims2UI.Notify("test window failed: " .. tostring(problem))
    end
end)
