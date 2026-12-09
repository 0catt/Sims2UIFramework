Sims2UI = Sims2UI or {}
Sims2UI.Layout = Sims2UI.Layout or {}

local Layout = Sims2UI.Layout

function Layout.Toggle(options)
    return Layout.Button(Layout.Place(options, { id = options.id, text = options.text, tip = options.tip,
        style = "toggle" }))
end
