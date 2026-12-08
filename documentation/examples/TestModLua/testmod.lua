TestMod = TestMod or {}

function TestMod.Greeting()
    local count = Sims2UI.GetModSetting("testmod", "hicount", 1)
    return string.rep("Hi ", count)
end

function TestMod.Open()
    local L = Sims2UI.Layout
    Sims2UI.Open(L.Window({
        width = 320,
        height = 230,
        children = {
            L.Title({ x = 20, y = 16, width = 280, height = 34, text = "Test Mod" }),
            L.Tabs({ id = "testModTabs", x = 20, y = 56, width = 280, height = 120, tabs = {
                { id = "testModHello", text = "Hello", children = {
                    L.Text({ x = 12, y = 12, width = 240, height = 24, text = TestMod.Greeting() }),
                } },
            } }),
        },
    }), {})
end

Sims2UIBarQueue = Sims2UIBarQueue or {}
table.insert(Sims2UIBarQueue, {
    id = "testmod",
    image = "{499db772,c9090575}",
    tip = "Test Mod",
    onClick = function()
        TestMod.Open()
    end,
})

Sims2UISettingsQueue = Sims2UISettingsQueue or {}
table.insert(Sims2UISettingsQueue, {
    id = "testmod",
    title = "Test Mod",
    icon = "{499db772,c9090575}",
    controls = function(L, width)
        return {
            L.Title({ x = 16, y = 10, width = width - 32, height = 30, text = "Test Mod" }),
            L.Text({ x = 16, y = 52, width = 300, height = 24, text = "How many times to say Hi" }),
            L.Number({ id = "testModHiCount", x = 330, y = 52, min = 1, max = 5,
                value = Sims2UI.GetModSetting("testmod", "hicount", 1) }),
        }
    end,
    save = function(window)
        local count = Sims2UI.GetNumber(window, "testModHiCount")
        if count then
            Sims2UI.SetModSetting("testmod", "hicount", count)
        end
    end,
})
