Sims2UI = Sims2UI or {}
Sims2UI.Layout = Sims2UI.Layout or {}

local Layout = Sims2UI.Layout

function Layout.Group(options)
    return { group = true, id = options.id, height = options.height, visible = options.visible ~= false,
        children = options.children or {} }
end
