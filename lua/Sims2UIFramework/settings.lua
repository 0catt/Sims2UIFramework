Sims2UI = Sims2UI or {}
Sims2UI.settingsPages = Sims2UI.settingsPages or {}
Sims2UISettingsQueue = Sims2UISettingsQueue or {}
Sims2UI.SettingsWidth = 800
Sims2UI.SettingsHeight = 580
Sims2UI.SettingsIcon = "Sims2UIFramework/assets/settings.png"
Sims2UI.FrameworkId = "sims2uiframework"
Sims2UI.modSettings = nil

function Sims2UI.ModSettingsFile()
    return GetUserDirectory() .. "/Lua/Sims2UIFramework/modsettings.ini"
end

function Sims2UI.SettingsSection(settings, name)
    name = string.lower(name)
    if not settings.sections[name] then
        settings.sections[name] = { keys = {}, values = {} }
        table.insert(settings.order, name)
    end
    return settings.sections[name]
end

function Sims2UI.ParseSettings(text)
    local settings = { order = {}, sections = {} }
    local section = nil
    for line in string.gfind(text, "([^\n]*)\n?") do
        line = Sims2UI.Trim(string.gsub(line, "\r", ""))
        local _, _, name = string.find(line, "^%[(.+)%]$")
        if name then
            section = Sims2UI.SettingsSection(settings, name)
        elseif line ~= "" and string.sub(line, 1, 1) ~= ";" then
            local _, _, key, value = string.find(line, "^([^=]+)=(.*)$")
            if key then
                section = section or Sims2UI.SettingsSection(settings, Sims2UI.FrameworkId)
                key = string.lower(Sims2UI.Trim(key))
                if not section.values[key] then
                    table.insert(section.keys, key)
                end
                section.values[key] = Sims2UI.Trim(value)
            end
        end
    end
    return settings
end

function Sims2UI.LoadModSettings()
    if Sims2UI.modSettings then
        return Sims2UI.modSettings
    end
    local text = Sims2UI.ReadTextFile(Sims2UI.ModSettingsFile())
    if text then
        Sims2UI.modSettings = Sims2UI.ParseSettings(text)
        return Sims2UI.modSettings
    end
    Sims2UI.modSettings = Sims2UI.ParseSettings("")
    return Sims2UI.modSettings
end

function Sims2UI.SaveModSettings()
    local settings = Sims2UI.LoadModSettings()
    local framework = Sims2UI.SettingsSection(settings, Sims2UI.FrameworkId)
    if not framework.values.debug then
        table.insert(framework.keys, "debug")
        framework.values.debug = "false"
    end
    if not framework.values.experimentalticker then
        table.insert(framework.keys, "experimentalticker")
        framework.values.experimentalticker = "true"
    end
    local lines = {}
    for index = 1, table.getn(settings.order) do
        local name = settings.order[index]
        local section = settings.sections[name]
        if index > 1 then
            table.insert(lines, "")
        end
        table.insert(lines, "[" .. name .. "]")
        for key = 1, table.getn(section.keys) do
            table.insert(lines, section.keys[key] .. " = " .. section.values[section.keys[key]])
        end
    end
    local file = Sims2UI.OpenFile(Sims2UI.ModSettingsFile(), "w")
    if not file then
        return false
    end
    file:write(table.concat(lines, "\n") .. "\n")
    file:close()
    return true
end

function Sims2UI.ReloadModSettings()
    Sims2UI.modSettings = nil
end

function Sims2UI.GetModSetting(mod, key, default)
    local section = Sims2UI.LoadModSettings().sections[string.lower(mod)]
    local text = section and section.values[string.lower(key)]
    if text == nil then
        return default
    end
    local kind = type(default)
    if kind == "number" then
        return tonumber(text) or default
    elseif kind == "boolean" then
        local lower = string.lower(text)
        if lower == "true" or lower == "on" or lower == "yes" or lower == "1" then
            return true
        elseif lower == "false" or lower == "off" or lower == "no" or lower == "0" then
            return false
        end
        return default
    end
    return text
end

function Sims2UI.SetModSetting(mod, key, value)
    local section = Sims2UI.SettingsSection(Sims2UI.LoadModSettings(), mod)
    key = string.lower(key)
    if not section.values[key] then
        table.insert(section.keys, key)
    end
    section.values[key] = tostring(value)
    return Sims2UI.SaveModSettings()
end

function Sims2UI.TickerEnabled()
    local framework = Sims2UI.SettingsSection(Sims2UI.LoadModSettings(), Sims2UI.FrameworkId)
    if not framework.values.experimentalticker then
        Sims2UI.SaveModSettings()
    end
    return Sims2UI.GetModSetting(Sims2UI.FrameworkId, "experimentalticker", true)
end

function Sims2UI.AddSettings(page)
    if not page or not page.id or not page.title or not page.controls then
        return nil, "settings need an id, a title and a controls function"
    end
    for index = 1, table.getn(Sims2UI.settingsPages) do
        if Sims2UI.settingsPages[index].id == page.id then
            Sims2UI.settingsPages[index] = page
            return true
        end
    end
    table.insert(Sims2UI.settingsPages, page)
    return true
end

function Sims2UI.TakeSettingsQueue()
    if table.getn(Sims2UISettingsQueue) == 0 then
        return
    end
    local queue = Sims2UISettingsQueue
    Sims2UISettingsQueue = {}
    for index = 1, table.getn(queue) do
        local ran, ok, problem = pcall(Sims2UI.AddSettings, queue[index])
        if not ran then
            problem = ok
        end
        if not ran or not ok then
            Sims2UI.Notify("Sims2UI: could not add settings: " .. tostring(problem))
        end
    end
end

function Sims2UI.ReloadLuaAndReport()
    local loaded, failed = Sims2UI.ReloadLua()
    if table.getn(failed) == 0 then
        Sims2UI.Notify("Sims2UI: reloaded " .. loaded .. " Lua files.")
    else
        Sims2UI.Notify("Sims2UI: reloaded " .. loaded .. " Lua files, " .. table.getn(failed) .. " failed: " .. table.concat(failed, "; "))
    end
end

function Sims2UI.NotificationSeconds()
    return Sims2UI.GetModSetting(Sims2UI.FrameworkId, "notificationseconds", Sims2UI.DefaultNotificationSeconds or 30)
end

function Sims2UI.SaveNotificationSeconds(seconds)
    Sims2UI.SetModSetting(Sims2UI.FrameworkId, "notificationseconds", seconds)
end

function Sims2UI.DebugEnabled()
    return Sims2UI.GetModSetting(Sims2UI.FrameworkId, "debug", false)
end

Sims2UI.FrameworkSettings = {
    id = Sims2UI.FrameworkId,
    title = "Sims2UIFramework",
    icon = Sims2UI.SettingsIcon,
    iconWidth = 30,
    iconHeight = 30,
    controls = function(L, width)
        local controls = {
            L.Text({ x = 16, y = 6, width = 120, height = 20, font = "DefaultFont11", wrapped = false,
                text = "v" .. (Sims2UI.Version() or "unknown") }),
            L.Title({ x = 16, y = 10, width = width - 32, height = 30, text = "Notifications" }),
            L.Text({ x = 16, y = 48, width = 300, height = 24, text = "Notification Timeout, in seconds", font = "GenSubHeader" }),
            L.Text({ x = 16, y = 72, width = 300, height = 24, text = "In Seconds, Setting it to 0 means they never expire", font = "DefaultFont11" }),
            L.Number({ id = "s2uiNotificationSeconds", x = 330, y = 63, min = 0, max = 600,
                value = Sims2UI.NotificationSeconds() }),
            L.Separator({ x = 16, y = 100, width = width - 32 }),
            L.Title({ x = 16, y = 104, width = width - 32, height = 30, text = "Mod bar" }),
            L.Checkbox({ id = "s2uiShowBar", x = 16, y = 148, width = 20, height = 14 }),
            L.Text({ x = 42, y = 142, width = width - 58, height = 26, text = "Show the mod bar" }),
            L.Text({ x = 42, y = 166, width = width - 58, height = 20, font = "DefaultFont11",
                text = "When it's off, type modbar in the cheat console to show it again" }),
            L.Separator({ x = 16, y = 196, width = width - 32 }),
            L.Title({ x = 16, y = 200, width = width - 32, height = 30, text = "Experimental" }),
            L.Checkbox({ id = "s2uiTicker", x = 16, y = 244, width = 20, height = 14 }),
            L.Text({ x = 42, y = 238, width = width - 58, height = 26,
                text = "Use Experimental Ticker" }),
            L.Text({ x = 42, y = 262, width = width - 58, height = 20, font = "DefaultFont11",
                text = "Changing this requires a restart" }),
        }
        if Sims2UI.DebugEnabled() then
            table.insert(controls, L.Separator({ x = 16, y = 292, width = width - 32 }))
            table.insert(controls, L.Title({ x = 16, y = 296, width = width - 32, height = 30, text = "Debugging" }))
            table.insert(controls, L.Button({ id = "s2uiReloadLua", x = 16, y = 334, width = 162, height = 28,
                text = "Reload Lua", tip = "Reloads every Lua file in the Lua folder" }))
            if Sims2UITest and Sims2UITest.Open then
                table.insert(controls, L.Button({ id = "s2uiUiTests", x = 182, y = 334, width = 162, height = 28,
                    text = "UI Tests", tip = "Show UI Tests window" }))
            end
        end
        return controls
    end,
    save = function(window)
        local seconds = Sims2UI.GetNumber(window, "s2uiNotificationSeconds")
        if seconds and seconds ~= Sims2UI.NotificationSeconds() then
            Sims2UI.SaveNotificationSeconds(seconds)
        end
        local showBar = Sims2UI.GetChecked(window, "s2uiShowBar") and true or false
        if showBar ~= Sims2UI.BarEnabled() then
            Sims2UI.SetModSetting(Sims2UI.FrameworkId, "modbar", showBar and "on" or "off")
            Sims2UI.ShowBar(showBar)
        end
        local ticker = Sims2UI.GetChecked(window, "s2uiTicker") and true or false
        if ticker ~= Sims2UI.GetModSetting(Sims2UI.FrameworkId, "experimentalticker", true) then
            Sims2UI.SetModSetting(Sims2UI.FrameworkId, "experimentalticker", ticker and "true" or "false")
        end
    end,
    handlers = {
        OnOpen = function(window)
            Sims2UI.SetChecked(window, "s2uiShowBar", Sims2UI.BarEnabled())
            Sims2UI.SetChecked(window, "s2uiTicker", Sims2UI.GetModSetting(Sims2UI.FrameworkId, "experimentalticker", true))
        end,
        OnClick = function(window, control)
            if control == "s2uiReloadLua" then
                Sims2UI.reloadPending = true
                Sims2UI.Close(window)
            elseif control == "s2uiUiTests" then
                Sims2UITest.Open()
            end
        end,
    },
}

function Sims2UI.AllSettingsPages()
    Sims2UI.TakeSettingsQueue()
    local pages = { Sims2UI.FrameworkSettings }
    for index = 1, table.getn(Sims2UI.settingsPages) do
        table.insert(pages, Sims2UI.settingsPages[index])
    end
    return pages
end

Sims2UI.SettingsSave = "s2uiSettingsSave"

function Sims2UI.SaveSettingsPages(window, pages)
    for index = 1, table.getn(pages) do
        local save = pages[index].save
        if save then
            local ok, problem = pcall(save, window)
            if not ok then
                Sims2UI.Notify("Sims2UI: the " .. pages[index].title .. " settings could not be saved: " .. tostring(problem))
            end
        end
    end
end

function Sims2UI.OpenSettings()
    local L = Sims2UI.Layout
    local pages = Sims2UI.AllSettingsPages()
    Sims2UI.ReloadModSettings()
    local width = Sims2UI.GetModSetting(Sims2UI.FrameworkId, "settingswidth", Sims2UI.SettingsWidth)
    local height = Sims2UI.GetModSetting(Sims2UI.FrameworkId, "settingsheight", Sims2UI.SettingsHeight)
    local pageWidth = width - 40
    local tabs = {}
    for index = 1, table.getn(pages) do
        local page = pages[index]
        local ok, children = pcall(page.controls, L, pageWidth)
        if not ok then
            children = { L.Text({ x = 16, y = 16, width = pageWidth - 32, height = 60,
                text = "These settings could not be built: " .. tostring(children) }) }
        end
        table.insert(tabs, {
            id = "s2uiSettings_" .. page.id,
            image = page.icon,
            text = page.title,
            width = page.icon and (page.iconWidth or 30) or nil,
            height = page.icon and (page.iconHeight or 30) or nil,
            tip = page.title,
            children = children,
        })
    end
    local handlers = {}
    for _, name in pairs(Sims2UI.EventHandlers) do
        local event = name
        handlers[event] = function(window, a, b, c)
            for index = 1, table.getn(pages) do
                local handler = pages[index].handlers and pages[index].handlers[event]
                if handler then
                    local ok, problem = pcall(handler, window, a, b, c)
                    if not ok then
                        Sims2UI.Notify("Sims2UI: the " .. pages[index].title .. " settings failed: " .. tostring(problem))
                    end
                end
            end
        end
    end
    local onClick = handlers.OnClick
    handlers.OnClick = function(window, control, b, c)
        if control ~= Sims2UI.SettingsSave then
            onClick(window, control, b, c)
            return
        end
        Sims2UI.SaveSettingsPages(window, pages)
        Sims2UI.Close(window)
    end
    Sims2UI.Open(L.Window({
        width = width,
        height = height,
        accept = Sims2UI.SettingsSave,
        acceptTip = "Save",
        closeTip = "Cancel",
        children = {
            L.Title({ x = 20, y = 16, width = width - 40, height = 34, text = "Mod settings" }),
            L.Tabs({ id = "s2uiSettingsTabs", gap = 12, x = 20, y = 56, width = pageWidth, height = height - 110, tabs = tabs,
                scroll = true }),
        },
    }), handlers)
end
