Sims2UITest = Sims2UITest or {}

Sims2UITest.Seasons = { "Spring", "Summer", "Fall", "Winter" }

function Sims2UITest.BuildLayout()
    local L = Sims2UI.Layout
    return L.Window({
        width = 560,
        height = 380,
        children = {
            L.Title({ area = { 24, 16, 536, 50 }, text = "Sims2UI test" }),
            L.Text({ id = "status", area = { 24, 52, 536, 96 }, text = "Type something, then press Read input." }),
            L.Button({ id = "read", area = { 30, 110, 192, 138 }, text = "Read input" }),
            L.Toggle({ id = "toggle", area = { 30, 150, 192, 178 }, text = "Toggle" }),
            L.Checkbox({ id = "check", area = { 30, 194, 50, 208 } }),
            L.Text({ area = { 56, 188, 220, 214 }, text = "Checkbox" }),
            L.Text({ area = { 30, 230, 280, 254 }, text = "Slider" }),
            L.Slider({ id = "slider", area = { 30, 260, 280, 272 } }),
            L.List({ id = "list", area = { 320, 110, 530, 230 } }),
            L.Input({ id = "input", area = { 320, 250, 530, 274 }, text = "Type here" }),
        },
    })
end

function Sims2UITest.Open()
    local function Show(window, text)
        Sims2UI.SetText(window, "status", text)
    end
    return Sims2UI.Open(Sims2UITest.BuildLayout(), {
        OnOpen = function(window)
            for index = 1, table.getn(Sims2UITest.Seasons) do
                Sims2UI.ListAdd(window, "list", Sims2UITest.Seasons[index])
            end
            Sims2UI.ListSetSelected(window, "list", 2)
            Sims2UI.SetValue(window, "slider", 25)
        end,
        OnClick = function(window, control)
            if control == "toggle" then
                Sims2UI.SetChecked(window, "check", Sims2UI.GetChecked(window, "toggle"))
            elseif control == "read" then
                Show(window, "Input: \"" .. tostring(Sims2UI.GetInput(window, "input")) .. "\", slider: " ..
                    tostring(Sims2UI.GetValue(window, "slider")) .. ", checkbox: " ..
                    tostring(Sims2UI.GetChecked(window, "check")))
            end
        end,
        OnCheck = function(window, control, value)
            if control == "check" or control == "toggle" then
                Show(window, control .. " is now " .. (value == 1 and "on" or "off"))
            end
        end,
        OnSelect = function(window, control, value)
            Show(window, "Picked " .. tostring(Sims2UITest.Seasons[value]) .. " in the " .. control)
        end,
        OnChange = function(window, control, value)
            Show(window, control .. " at " .. value)
        end,
        OnRelease = function(window, control, value)
            Show(window, control .. " released at " .. value)
        end,
    })
end

RegisterCheat("uitest", "uitest: Opens the Sims2UI test window.", function()
    if not Sims2UI or not Sims2UI.Available() or not Sims2UI.Layout then
        nUI.ShowTextNotification(1, "Sims2UI test: the framework is not loaded (asi, sims2ui.lua or layout.lua missing).", 0, 0, 30, 0)
        return
    end
    local ok, problem = Sims2UITest.Open()
    if not ok then
        Sims2UI.Notify("Sims2UI test: window failed: " .. tostring(problem))
    end
end)
