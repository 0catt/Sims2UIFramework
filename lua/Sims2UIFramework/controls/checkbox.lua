Sims2UI = Sims2UI or {}
Sims2UI.Layout = Sims2UI.Layout or {}

local Layout = Sims2UI.Layout

function Layout.Checkbox(options)
    return Layout.Button(Layout.Place(options, { id = options.id, text = "", tip = options.tip, style = "radiocheck",
        image = Layout.Images.Checkbox, showCaption = false }))
end
