Sims2UI = Sims2UI or {}
Sims2UI.Layout = Sims2UI.Layout or {}

local Layout = Sims2UI.Layout

Layout.NumberWidth = 44
Layout.NumberHeight = 21

function Layout.Number(options)
    local x = options.x
    local y = options.y
    local width = options.width or Layout.NumberWidth
    local height = Layout.NumberHeight
    local minimum = options.min or 0
    local maximum = options.max or 100
    local value = options.value or minimum
    local digits = string.len(tostring(maximum))
    if string.len(tostring(minimum)) > digits then
        digits = string.len(tostring(minimum))
    end
    Sims2UI.AddNumber(options.id, minimum, maximum, options.step or 1, options.snap, options.pad)
    local text = Sims2UI.NumberText(options.id, value)
    local lines = {
        Layout.Image({ id = options.id .. "Frame", x = x, y = y, width = width, height = height,
            image = Layout.Images.NumberFrame }),
        "   <LEGACY clsid=GZWinTextEdit iid=IGZWinTextEdit id=" .. Layout.Id(options.id) ..
            " area=(" .. (x + 4) .. "," .. (y + 4) .. "," .. (x + width) .. "," .. (y + height - 4) ..
            ") fillcolor=(255,255,255) caption=\"" .. text .. "\" " .. Layout.Flags ..
            " editable=yes wrapped=no hscrollbar=no vscrollbar=no outline=no opaque=no caretvisible=yes " ..
            "allowinsert=yes allowundo=yes singleline=yes notifyonreturn=yes notifyonchange=yes font=OptionsText " ..
            "initvalue=\"" .. text .. "\" " .. Layout.FontColors .. " caretcolor=" .. Layout.Ink ..
            " highlightcolor=(0,0,255) maxtext=" .. digits .. " maxglyphs=" .. digits ..
            " gutters=(3,1) overwrite=no insertindex=0 insertpos=(0,0) caretperiod=1000 maxundo=16384 >",
        Layout.Button({ id = options.id .. "Up", x = x + width + 4, y = y - 2, width = 20, height = 14,
            image = Layout.Images.NumberUp, showCaption = false, tip = options.tip }),
        Layout.Button({ id = options.id .. "Down", x = x + width + 4, y = y + 10, width = 20, height = 14,
            image = Layout.Images.NumberDown, showCaption = false, tip = options.tip }),
    }
    return table.concat(lines, "\r\n")
end

Sims2UI.numberBoxes = Sims2UI.numberBoxes or {}
Sims2UI.numberArrows = Sims2UI.numberArrows or {}
Sims2UI.layoutNumbers = {}

function Sims2UI.AddNumber(name, minimum, maximum, step, snap, pad)
    table.insert(Sims2UI.layoutNumbers, name)
    Sims2UI.numberBoxes[name] = { min = minimum, max = maximum, step = step, snap = snap, pad = pad }
    Sims2UI.numberArrows[name .. "Up"] = { name = name, step = step }
    Sims2UI.numberArrows[name .. "Down"] = { name = name, step = -step }
end

function Sims2UI.NumberText(name, value)
    local range = Sims2UI.numberBoxes[name]
    if range and range.pad then
        return string.format("%0" .. range.pad .. "d", value)
    end
    return tostring(value)
end

function Sims2UI.SetNumberRange(name, minimum, maximum)
    local range = Sims2UI.numberBoxes[name]
    if range then
        range.min = minimum
        range.max = maximum
    end
end

function Sims2UI.ClampNumber(name, value)
    local range = Sims2UI.numberBoxes[name]
    if not range then
        return value
    end
    if not value then
        value = range.min
    end
    if value < range.min then
        value = range.min
    end
    if value > range.max then
        value = range.max
    end
    return value
end

function Sims2UI.GetNumber(window, control)
    return Sims2UI.ClampNumber(control, tonumber(Sims2UI.GetInput(window, control) or ""))
end

function Sims2UI.SetNumber(window, control, value)
    value = Sims2UI.ClampNumber(control, tonumber(value))
    Sims2UI.SetInput(window, control, Sims2UI.NumberText(control, value))
    return value
end

function Sims2UI.FixNumbers(window, names)
    for index = 1, table.getn(names) do
        local name = names[index]
        local text = Sims2UI.GetInput(window, name)
        if text then
            local value = Sims2UI.ClampNumber(name, tonumber(text))
            if Sims2UI.NumberText(name, value) ~= text then
                Sims2UI.SetInput(window, name, Sims2UI.NumberText(name, value))
            end
        end
    end
end

function Sims2UI.HandleNumberArrow(window, control)
    local arrow = Sims2UI.numberArrows[Sims2UI.ControlName(control)]
    if not arrow then
        return nil
    end
    local before = Sims2UI.GetNumber(window, arrow.name)
    local range = Sims2UI.numberBoxes[arrow.name]
    local wanted = before + arrow.step
    if range and range.snap then
        local size = math.abs(arrow.step)
        if arrow.step > 0 then
            wanted = (math.floor(before / size) + 1) * size
            if wanted > range.max then
                wanted = before
            end
        else
            wanted = (math.ceil(before / size) - 1) * size
        end
    end
    local after = Sims2UI.SetNumber(window, arrow.name, wanted)
    return arrow.name, after, after ~= before
end
