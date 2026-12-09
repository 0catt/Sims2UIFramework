Sims2UI = Sims2UI or {}
Sims2UI.Layout = Sims2UI.Layout or {}

local Layout = Sims2UI.Layout

function Layout.Radio(options)
    Sims2UI.AddRadio(options.id, options.group)
    return Layout.Button(Layout.Place(options, { id = options.id, text = "", tip = options.tip, style = "radiocheck",
        image = Layout.Images.Radio, showCaption = false }))
end

Sims2UI.radioGroups = Sims2UI.radioGroups or {}
Sims2UI.radioMembers = Sims2UI.radioMembers or {}
Sims2UI.radioExpected = {}

function Sims2UI.AddRadio(name, group)
    if Sims2UI.radioGroups[name] == group then
        return
    end
    Sims2UI.radioGroups[name] = group
    local members = Sims2UI.radioMembers[group]
    if not members then
        members = {}
        Sims2UI.radioMembers[group] = members
    end
    table.insert(members, name)
end

function Sims2UI.SetRadioState(window, name, checked)
    if Sims2UI.GetChecked(window, name) == checked then
        return
    end
    Sims2UI.radioExpected[name] = checked and 1 or 0
    Sims2UI.SetChecked(window, name, checked)
end

function Sims2UI.SelectRadio(window, name)
    local members = Sims2UI.radioMembers[Sims2UI.radioGroups[name]] or {}
    for index = 1, table.getn(members) do
        Sims2UI.SetRadioState(window, members[index], members[index] == name)
    end
end

function Sims2UI.GetRadio(window, group)
    local members = Sims2UI.radioMembers[group] or {}
    for index = 1, table.getn(members) do
        if Sims2UI.GetChecked(window, members[index]) then
            return members[index]
        end
    end
    return nil
end

function Sims2UI.HandleRadio(window, control, value)
    local name = Sims2UI.ControlName(control)
    if not Sims2UI.radioGroups[name] then
        return false
    end
    local expected = Sims2UI.radioExpected[name]
    Sims2UI.radioExpected[name] = nil
    if expected == value then
        return true
    end
    if value == 0 then
        Sims2UI.SetRadioState(window, name, true)
        return true
    end
    Sims2UI.SelectRadio(window, name)
    return false
end
