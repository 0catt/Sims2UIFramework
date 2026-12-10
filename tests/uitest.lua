Sims2UITest = Sims2UITest or {}

Sims2UITest.Seasons = { "Spring", "Summer", "Fall", "Winter" }

Sims2UITest.Picture = "Sims2UIFramework/uitest.png"
Sims2UITest.Frame = "Sims2UIFramework/uitest_background_preview.png"
Sims2UITest.ButtonImage = "Sims2UIFramework/uitest_button_preview.png"

Sims2UITest.ScrollItems = 20
Sims2UITest.ScrollShown = 6

function Sims2UITest.FillScroll(window, first)
    for row = 1, Sims2UITest.ScrollShown do
        Sims2UI.SetText(window, "scrollRow" .. row, "Row " .. (first + row))
    end
    Sims2UI.SetText(window, "scrollStatus", "Scroll value " .. first)
end

function Sims2UITest.OpenScroll()
    local L = Sims2UI.Layout
    local children = {
        L.Title({ x = 20, y = 16, width = 300, height = 34, text = "Scroll" }),
        L.Scroll({ id = "testScroll", x = 300, y = 60, height = Sims2UITest.ScrollShown * 28,
            area = { x = 20, y = 60, width = 280, height = Sims2UITest.ScrollShown * 28 } }),
        L.Text({ id = "scrollStatus", x = 20, y = 250, width = 380, height = 24, text = "" }),
    }
    for row = 1, Sims2UITest.ScrollShown do
        table.insert(children, L.Text({ id = "scrollRow" .. row, x = 30, y = 60 + (row - 1) * 28, width = 250, height = 26, text = "" }))
    end
    Sims2UI.Open(L.Window({ width = 420, height = 340, children = children }), {
        OnOpen = function(window)
            local ok, problem = Sims2UI.SetupScroll(window, "testScroll", Sims2UITest.ScrollItems, Sims2UITest.ScrollShown, 0)
            Sims2UITest.FillScroll(window, 0)
            if not ok then
                Sims2UI.SetText(window, "scrollStatus", "Setup: " .. tostring(problem))
            end
        end,
        OnChange = function(window, control, value)
            if control == "testScroll" then
                Sims2UITest.FillScroll(window, value)
            end
        end,
        OnScrollEnd = function(window, control, value)
            if control == "testScroll" then
                Sims2UI.SetText(window, "scrollStatus", "Stopped at " .. value)
            end
        end,
        OnNotify = function(window, control, value, code)
            Sims2UI.SetText(window, "scrollStatus", "Event " .. tostring(code) .. " value " .. tostring(value))
        end,
    })
end

function Sims2UITest.OpenTabs()
    local L = Sims2UI.Layout
    Sims2UI.Open(L.Window({
        width = 440,
        height = 350,
        children = {
            L.Title({ x = 20, y = 16, width = 380, height = 34, text = "Tabs" }),
            L.Text({ id = "tabStatus", x = 20, y = 280, width = 400, height = 24, text = "" }),
            L.Tabs({ id = "testTabs", x = 20, y = 56, width = 400, height = 220, tabs = {
                { id = "tabOne", text = "General", tip = "First tab", children = {
                    L.Text({ x = 12, y = 12, width = 340, height = 24, text = "This is the first tab." }),
                    L.Button({ id = "tabOneButton", x = 12, y = 48, width = 162, height = 28, text = "Button on tab 1" }),
                } },
                { id = "tabTwo", text = "Options", tip = "Second tab", children = {
                    L.Text({ x = 12, y = 12, width = 340, height = 24, text = "The second tab has a checkbox." }),
                    L.Checkbox({ id = "tabTwoCheck", x = 12, y = 52, width = 18, height = 18 }),
                } },
                { id = "tabThree", text = "About", tip = "Third tab", children = {
                    L.Text({ x = 12, y = 12, width = 340, height = 60, text = "Third tab, only text." }),
                } },
                { id = "tabFour", image = "{499db772,ac76e185}", width = 40, height = 36, tip = "Tab with an icon", children = {
                    L.Text({ x = 12, y = 12, width = 340, height = 60, text = "This tab uses a game image." }),
                } },
            } }),
        },
    }), {
        OnTab = function(window, group, tab)
            Sims2UI.SetText(window, "tabStatus", "Switched to " .. tab)
        end,
        OnClick = function(window, control)
            if control == "tabOneButton" then
                Sims2UI.SetText(window, "tabStatus", "Clicked the button on tab 1")
            end
        end,
        OnCheck = function(window, control, value)
            if control == "tabTwoCheck" then
                Sims2UI.SetText(window, "tabStatus", "Checkbox " .. (value == 1 and "on" or "off"))
            end
        end,
    })
end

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
        width = 600,
        height = 660,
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
            L.Button({ id = "tabsTest", x = 30, y = 460, width = 162, height = 28, text = "Tabs test" }),
            L.Button({ id = "scrollTest", x = 200, y = 460, width = 100, height = 28, text = "Scroll test" }),
            L.Text({ x = 30, y = 500, width = 120, height = 24, text = "Number" }),
            L.Number({ id = "number", x = 30, y = 530, min = 1, max = 12, value = 3, tip = "Pick a number" }),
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
            L.Text({ x = 320, y = 452, width = 220, height = 22, text = "Settings icon states" }),
            L.Button({ id = "iconNormal", x = 320, y = 478, width = 30, height = 30, image = "Sims2UIFramework/assets/settings.png",
                tip = "Normal, hover for the highlight", showCaption = false }),
            L.Button({ id = "iconDisabled", x = 360, y = 478, width = 30, height = 30, image = "Sims2UIFramework/assets/settings.png",
                tip = "Disabled", showCaption = false, enabled = false }),
            L.Button({ id = "iconToggle", x = 400, y = 478, width = 30, height = 30, image = "Sims2UIFramework/assets/settings.png",
                tip = "Selected, click to switch", showCaption = false, style = "toggle" }),
            L.Text({ x = 440, y = 482, width = 110, height = 22, text = "Settings" }),
            L.Button({ id = "calendarNormal", x = 320, y = 514, width = 30, height = 30, image = "Sims2Calendar/assets/calendar.png",
                tip = "Normal, hover for the highlight", showCaption = false }),
            L.Button({ id = "calendarDisabled", x = 360, y = 514, width = 30, height = 30, image = "Sims2Calendar/assets/calendar.png",
                tip = "Disabled", showCaption = false, enabled = false }),
            L.Button({ id = "calendarToggle", x = 400, y = 514, width = 30, height = 30, image = "Sims2Calendar/assets/calendar.png",
                tip = "Selected, click to switch", showCaption = false, style = "toggle" }),
            L.Text({ x = 440, y = 518, width = 110, height = 22, text = "Calendar" }),
            L.Text({ x = 320, y = 548, width = 220, height = 22, text = "normal / disabled / selected" }),
            L.Button({ id = "barIcons", x = 320, y = 584, width = 162, height = 28, text = "Bar test icons" }),
        },
    })
end

Sims2UITest.BarIcons = {
    { "c11f5001", "45 degree view" }, { "feedda00", "Add a New Layer" }, { "feed9a70", "Adult" },
    { "e9271120", "Build Tools" }, { "abba0023", "Business Information" }, { "abba0028", "Cash Tracker" },
    { "ac76e020", "Close" }, { "a9600921", "Custom Content Browser" }, { "a9200435", "Hand Tool" },
    { "c9090575", "Help" }, { "a9200430", "Eyedropper Tool" }, { "ac76e150", "More" },
}

function Sims2UITest.ToggleBarIcons()
    Sims2UITest.barIconsOn = not Sims2UITest.barIconsOn
    for index = 1, table.getn(Sims2UITest.BarIcons) do
        local icon = Sims2UITest.BarIcons[index]
        local id = "uitest" .. index
        if Sims2UITest.barIconsOn then
            Sims2UI.AddBarButton({
                id = id,
                image = "{499db772," .. icon[1] .. "}",
                tip = icon[2],
                onClick = function()
                    Sims2UI.Notify("Sims2UI test: clicked " .. icon[2])
                end,
            })
        else
            Sims2UI.RemoveBarButton(id)
        end
    end
    Sims2UI.Notify("Sims2UI test: bar test icons " .. (Sims2UITest.barIconsOn and "added" or "removed"))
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
            Sims2UI.SetChecked(window, "iconToggle", true)
            Sims2UI.SetChecked(window, "calendarToggle", true)
        end,
        OnClick = function(window, control)
            if control == "toggle" then
                Sims2UI.SetChecked(window, "check", Sims2UI.GetChecked(window, "toggle"))
            elseif control == "barIcons" then
                Sims2UITest.ToggleBarIcons()
            elseif control == "imageButton" or control == "imageButtonBig" then
                Show(window, "Image button clicked")
            elseif control == "background" then
                Sims2UI.Open(Sims2UITest.BuildBackgroundLayout(), {})
            elseif control == "tabsTest" then
                Sims2UITest.OpenTabs()
            elseif control == "scrollTest" then
                Sims2UITest.OpenScroll()
            elseif control == "read" then
                Show(window, "Input: \"" .. tostring(Sims2UI.GetInput(window, "input")) .. "\", slider: " ..
                    tostring(Sims2UI.GetValue(window, "slider")) .. ", checkbox: " ..
                    tostring(Sims2UI.GetChecked(window, "check")))
            end
        end,
        OnCheck = function(window, control, value)
            if control == "check" or control == "toggle" then
                Show(window, control .. " is now " .. (value == 1 and "on" or "off"))
            elseif Sims2UI.radioGroups[control] == "size" then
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

Sims2UITest.PanelTargets = { "wants", "needs", "sim-chooser", "screen" }
Sims2UITest.PanelAnchors = { "top-left", "top", "top-right", "left", "center", "right", "bottom-left", "bottom", "bottom-right" }
Sims2UITest.panelTarget = 1
Sims2UITest.panelAnchor = 1

function Sims2UITest.BuildPanelLayout(label)
    local L = Sims2UI.Layout
    return L.Panel({
        width = 160,
        height = 104,
        children = {
            L.Text({ id = "panelText", x = 10, y = 6, width = 140, height = 26, text = label }),
            L.Button({ id = "panelTarget", x = 10, y = 36, width = 68, height = 28, text = "Target" }),
            L.Button({ id = "panelAnchor", x = 82, y = 36, width = 68, height = 28, text = "Anchor" }),
            L.Button({ id = "panelInside", x = 10, y = 68, width = 68, height = 28, text = "Inside" }),
            L.Button({ id = "panelClose", x = 82, y = 68, width = 68, height = 28, text = "Close" }),
        },
    })
end

function Sims2UITest.OpenTestPanel()
    local target = Sims2UITest.PanelTargets[Sims2UITest.panelTarget]
    local anchor = Sims2UITest.PanelAnchors[Sims2UITest.panelAnchor]
    local options = { modes = { Sims2UI.Mode.Live }, anchor = anchor, x = 4, y = 4, inside = Sims2UITest.panelInside }
    if target ~= "screen" then
        options.attach = target
    end
    local window, problem = Sims2UI.OpenPanel(Sims2UITest.BuildPanelLayout(target .. " / " .. anchor .. (Sims2UITest.panelInside and " / inside" or "")), {
        OnClick = function(window, control)
            if control == "panelClose" then
                Sims2UI.ClosePanel(window)
                Sims2UITest.panel = nil
                return
            end
            if control == "panelTarget" then
                Sims2UITest.panelTarget = math.mod(Sims2UITest.panelTarget, table.getn(Sims2UITest.PanelTargets)) + 1
            elseif control == "panelInside" then
                Sims2UITest.panelInside = not Sims2UITest.panelInside
            elseif control == "panelAnchor" then
                Sims2UITest.panelAnchor = math.mod(Sims2UITest.panelAnchor, table.getn(Sims2UITest.PanelAnchors)) + 1
            else
                return
            end
            Sims2UI.ClosePanel(window)
            Sims2UITest.OpenTestPanel()
        end,
    }, options)
    if not window then
        Sims2UI.Notify("Sims2UI test: panel failed: " .. tostring(problem))
        Sims2UITest.panel = nil
        return
    end
    Sims2UITest.panel = window
    if options.attach then
        local entry = Sims2UI.AttachTargets[options.attach]
        local l, t, r, b, shown = S2UI_GameWindowArea(entry.show)
        local fl, ft, fr, fb = Sims2UI.AttachArea(options.attach)
        Sims2UI.Notify("Sims2UI test: " .. target .. " window " .. tostring(l) .. "," .. tostring(t) .. "," .. tostring(r) .. "," ..
            tostring(b) .. " shown " .. tostring(shown) .. ", frame " .. tostring(fl) .. "," .. tostring(ft) .. "," .. tostring(fr) .. "," ..
            tostring(fb) .. ", mode " .. tostring(Sims2UI.GetMode()))
    end
end

function Sims2UITest.TogglePanel()
    if Sims2UITest.panel then
        Sims2UI.ClosePanel(Sims2UITest.panel)
        Sims2UITest.panel = nil
        return
    end
    Sims2UITest.OpenTestPanel()
end

RegisterCheat("uipanel", "uipanel: Opens or closes the Sims2UI test panel.", function()
    if not Sims2UI or not Sims2UI.Available() or not Sims2UI.Layout then
        nUI.ShowTextNotification(1, "Sims2UI test: the framework is not loaded (asi, sims2ui.lua or layout.lua missing).", 0, 0, 30, 0)
        return
    end
    Sims2UITest.TogglePanel()
end)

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

RegisterCheat("uiwindows", "uiwindows: Writes the game windows on screen to the framework log.", function()
    local read, mode = pcall(GetSimulatorGlobal, SimulatorGlobal.Mode)
    local count = S2UI_DumpWindows("manual, mode global " .. tostring(mode))
    Sims2UI.Notify("Sims2UI test: wrote " .. tostring(count) .. " windows to Sims2UIFramework.log")
end)

Sims2UITest.watchFrames = 0
Sims2UITest.lastMode = nil

if not Sims2UITestModeWatch and AddGameCallback and Delegates and Delegates.OnFrameUpdate then
    Sims2UITestModeWatch = true
    AddGameCallback(Delegates.OnFrameUpdate, function()
        if not Sims2UITest.watching then
            return
        end
        Sims2UITest.watchFrames = Sims2UITest.watchFrames + 1
        if Sims2UITest.watchFrames < 30 then
            return
        end
        Sims2UITest.watchFrames = 0
        local read, mode = pcall(GetSimulatorGlobal, SimulatorGlobal.Mode)
        if mode ~= Sims2UITest.lastMode then
            Sims2UITest.lastMode = mode
            S2UI_DumpWindows("mode global changed to " .. tostring(mode))
            Sims2UI.Notify("Sims2UI test: mode global is now " .. tostring(mode))
        end
    end)
end

RegisterCheat("uimodes", "uimodes: Logs the game windows each time the mode changes. Type it again to stop.", function()
    Sims2UITest.watching = not Sims2UITest.watching
    Sims2UITest.lastMode = nil
    Sims2UI.Notify("Sims2UI test: mode watch " .. (Sims2UITest.watching and "on" or "off"))
end)

function Sims2UITest.OpenScaleTest()
    local L = Sims2UI.Layout
    local icon = "{7f647bad,00000001}"
    Sims2UI.Open(L.Window({ width = 420, height = 200, children = {
        L.Title({ x = 20, y = 16, width = 380, height = 30, text = "Image size test" }),
        L.Image({ x = 20, y = 70, width = 36, height = 36, image = icon, edge = false }),
        L.Text({ x = 20, y = 112, width = 80, height = 20, text = "36 (own)" }),
        L.Image({ x = 110, y = 70, width = 18, height = 18, image = icon, edge = false }),
        L.Text({ x = 110, y = 112, width = 80, height = 20, text = "18 edge off" }),
        L.Image({ x = 200, y = 70, width = 18, height = 18, image = icon, edge = true }),
        L.Text({ x = 200, y = 112, width = 80, height = 20, text = "18 edge on" }),
        L.Image({ x = 290, y = 70, width = 72, height = 72, image = icon, edge = false }),
        L.Text({ x = 290, y = 146, width = 100, height = 20, text = "72 edge off" }),
    } }), {})
end

RegisterCheat("uiscaletest", "uiscaletest: Shows a game icon drawn at different sizes.", function()
    Sims2UITest.OpenScaleTest()
end)
