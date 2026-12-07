Sims2UITest = Sims2UITest or {}

Sims2UITest.Seasons = { "Spring", "Summer", "Fall", "Winter" }

Sims2UITest.Picture = "Sims2UIFramework/uitest.png"
Sims2UITest.Frame = "Sims2UIFramework/uitest_background_preview.png"
Sims2UITest.ButtonImage = "Sims2UIFramework/uitest_button_preview.png"

function Sims2UITest.BuildBackgroundLayout()
    local L = Sims2UI.Layout
    return L.Window({
        width = 480,
        height = 690,
        background = Sims2UITest.Frame,
        children = {
            L.Title({ x = 24, y = 16, width = 432, height = 34, text = "Background from a file" }),
            L.Image({ id = "picture", x = 24, y = 56, width = 432, height = 577, image = Sims2UITest.Picture, edge = false }),
        },
    })
end

function Sims2UITest.BuildLayout()
    local L = Sims2UI.Layout
    return L.Window({
        width = 560,
        height = 580,
        children = {
            L.Title({ x = 24, y = 16, width = 512, height = 34, text = "Sims2UI test" }),
            L.Text({ id = "status", x = 24, y = 52, width = 512, height = 44, text = "Type something, then press Read input." }),
            L.Button({ id = "read", x = 30, y = 110, width = 162, height = 28, text = "Read input" }),
            L.Toggle({ id = "toggle", x = 30, y = 150, width = 162, height = 28, text = "Toggle" }),
            L.Checkbox({ id = "check", x = 30, y = 194, width = 20, height = 14 }),
            L.Text({ x = 56, y = 188, width = 164, height = 26, text = "Checkbox" }),
            L.Text({ x = 30, y = 230, width = 250, height = 24, text = "Slider" }),
            L.Slider({ id = "slider", x = 30, y = 260, width = 250, height = 12 }),
            L.List({ id = "list", x = 320, y = 110, width = 210, height = 120 }),
            L.Input({ id = "input", x = 320, y = 250, width = 210, height = 24, text = "Type here" }),
            L.Button({ id = "background", x = 30, y = 300, width = 162, height = 28, text = "Background test" }),
            L.Text({ x = 30, y = 340, width = 250, height = 24, text = "Radio buttons" }),
            L.Radio({ id = "small", group = "size", x = 30, y = 372, width = 20, height = 15 }),
            L.Text({ x = 56, y = 367, width = 120, height = 26, text = "Small" }),
            L.Radio({ id = "medium", group = "size", x = 30, y = 398, width = 20, height = 15 }),
            L.Text({ x = 56, y = 393, width = 120, height = 26, text = "Medium" }),
            L.Radio({ id = "large", group = "size", x = 30, y = 424, width = 20, height = 15 }),
            L.Text({ x = 56, y = 419, width = 120, height = 26, text = "Large" }),
            L.Button({ id = "imageButton", x = 320, y = 300, width = 162, height = 28, text = "Image button",
                image = Sims2UITest.ButtonImage }),
            L.Button({ id = "imageButtonBig", x = 320, y = 340, width = 210, height = 60, text = "Big image button",
                image = Sims2UITest.ButtonImage }),
            L.Button({ id = "imageButtonDisabled", x = 320, y = 410, width = 162, height = 28, text = "Disabled button",
                image = Sims2UITest.ButtonImage, enabled = false }),
            L.Text({ x = 320, y = 460, width = 110, height = 26, text = "Memory icon" }),
            L.Image({ x = 440, y = 452, width = 40, height = 44, image = "{7f1211b7,00000001}", edge = false }),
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
            Sims2UI.SelectRadio(window, "medium")
        end,
        OnClick = function(window, control)
            if control == "toggle" then
                Sims2UI.SetChecked(window, "check", Sims2UI.GetChecked(window, "toggle"))
            elseif control == "imageButton" or control == "imageButtonBig" then
                Show(window, "Image button clicked")
            elseif control == "background" then
                Sims2UI.Open(Sims2UITest.BuildBackgroundLayout(), {})
            elseif control == "read" then
                Show(window, "Input: \"" .. tostring(Sims2UI.GetInput(window, "input")) .. "\", slider: " ..
                    tostring(Sims2UI.GetValue(window, "slider")) .. ", checkbox: " ..
                    tostring(Sims2UI.GetChecked(window, "check")))
            end
        end,
        OnCheck = function(window, control, value)
            if control == "check" or control == "toggle" then
                Show(window, control .. " is now " .. (value == 1 and "on" or "off"))
            elseif Sims2UI.RadioGroups[control] == "size" then
                Show(window, "Size: " .. control)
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
