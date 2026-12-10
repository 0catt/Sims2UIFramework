Sims2UI = Sims2UI or {}
Sims2UI.Layout = Sims2UI.Layout or {}
local Layout = Sims2UI.Layout
Layout.Ink = "(5,6,113)"
Layout.DisabledInk = "(84,85,105)"

Layout.Images = {
    Dialog = "{499db772,a9500615}",
    WideButton = "{499db772,a9500630}",
    Checkbox = "{499db772,ac76e160}",
    Radio = "{499db772,ac76e165}",
    Close = "{499db772,ac76e205}",
    Accept = "{499db772,ac76e180}",
    Slider = "{499db772,ca200785}",
    TabFrame = "{499db772,feedfc51}",
    NumberFrame = "{499db772,e9f50595}",
    NumberUp = "{499db772,e9f50605}",
    NumberDown = "{499db772,e9f50600}",
    ScrollTrack = "{499db772,e9f50525}",
    ScrollThumb = "{499db772,e9f50520}",
}

Layout.Flags = "winflag_visible=yes winflag_enabled=yes winflag_moveable=yes winflag_sortable=no winflag_pbuff=no " ..
    "winflag_pbufftrans=yes winflag_pbufferase=yes winflag_alphablend=yes winflag_acceptfocus=yes " ..
    "winflag_mousetrans=no winflag_ignoremouse=no"

Layout.FontColors = "colorfontnormal=" .. Layout.Ink .. " colorfontdisabled=" .. Layout.DisabledInk ..
    " colorfonthilited=(255,255,255) colorfontnormalbkg=(0,0,0) colorfontdisabledbkg=(0,0,0) colorfonthilitedbkg=(0,0,0)"

Layout.nextId = Layout.nextId or 0

function Layout.AutoId()
    Layout.nextId = math.mod(Layout.nextId + 1, 65536)
    return tonumber("52A30000", 16) + Layout.nextId
end

function Layout.Id(id)
    if id == nil then
        id = Layout.AutoId()
    end
    return "0x" .. string.lower(Sims2UI.ToHex(Sims2UI.ControlId(id)))
end

function Layout.Area(options)
    local area = options.area
    if not area then
        area = { options.x, options.y, options.x + options.width, options.y + options.height }
    end
    return "(" .. area[1] .. "," .. area[2] .. "," .. area[3] .. "," .. area[4] .. ")"
end

function Layout.Place(options, target)
    target.area = options.area
    target.x = options.x
    target.y = options.y
    target.width = options.width
    target.height = options.height
    return target
end

function Layout.Quote(text)
    local clean = string.gsub(tostring(text or ""), "\"", "'")
    clean = string.gsub(clean, "[\r\n]", " ")
    return clean
end

function Layout.YesNo(value)
    if value then
        return "yes"
    end
    return "no"
end

function Layout.ReadControl(line)
    local _, _, left, top, right, bottom = string.find(line, "area=%((%-?%d+),(%-?%d+),(%-?%d+),(%-?%d+)%)")
    if not left then
        return nil
    end
    local _, _, hex = string.find(line, "id=0x(%x+)")
    if not hex then
        local id = Layout.Id()
        line = string.gsub(line, "area=", "id=" .. id .. " area=", 1)
        hex = string.sub(id, 3)
    end
    return { id = tonumber(hex, 16), left = tonumber(left), top = tonumber(top), right = tonumber(right),
        bottom = tonumber(bottom), visible = string.find(line, "winflag_visible=no") == nil, line = line }
end

function Layout.ParseControls(text, controls)
    local skipped = {}
    for line in string.gfind(text, "([^\r\n]+)") do
        local control = Layout.ReadControl(line)
        if control then
            table.insert(controls, control)
        else
            table.insert(skipped, line)
        end
    end
    if table.getn(skipped) > 0 then
        Sims2UI.Notify("Sims2UI: skipped " .. table.getn(skipped) .. " layout line(s) without a position: " ..
            string.sub(skipped[1], 1, 60))
    end
end

function Layout.ParseChildren(children)
    local controls = {}
    for index = 1, table.getn(children or {}) do
        Layout.ParseControls(children[index], controls)
    end
    return controls
end

function Layout.MoveControl(control, dx, dy, hidden)
    local line = string.gsub(control.line, "area=%(%-?%d+,%-?%d+,%-?%d+,%-?%d+%)", "area=(" ..
        (control.left + dx) .. "," .. (control.top + dy) .. "," .. (control.right + dx) .. "," ..
        (control.bottom + dy) .. ")")
    if hidden then
        line = string.gsub(line, "winflag_visible=yes", "winflag_visible=no")
    end
    return line
end
