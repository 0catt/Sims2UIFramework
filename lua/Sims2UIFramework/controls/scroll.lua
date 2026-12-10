Sims2UI = Sims2UI or {}
Sims2UI.Layout = Sims2UI.Layout or {}
Sims2UI.scrollAreas = Sims2UI.scrollAreas or {}

local Layout = Sims2UI.Layout

Layout.ScrollWidth = 12

Layout.ImageType = "856ddbac"

function Layout.TypedImage(image)
    return "{" .. Layout.ImageType .. "," .. string.sub(image, 2)
end

function Layout.Scroll(options)
    local width = options.width or Layout.ScrollWidth
    local area = options.area or { x = options.x, y = options.y, width = width, height = options.height }
    Sims2UI.scrollAreas[Sims2UI.ControlId(options.id)] = {
        left = math.min(area.x, options.x),
        top = math.min(area.y, options.y),
        right = math.max(area.x + area.width, options.x + width),
        bottom = math.max(area.y + area.height, options.y + options.height),
        step = options.step or 1,
    }
    local flags = Layout.Flags
    if options.visible == false then
        flags = string.gsub(flags, "winflag_visible=yes", "winflag_visible=no")
    end
    return "   <LEGACY clsid=GZWinScrollbar2 iid=IGZWinScrollbar2 id=" .. Layout.Id(options.id) ..
        " area=" .. Layout.Area({ x = options.x, y = options.y, width = width, height = options.height }) ..
        " fillcolor=(0,0,0) " .. flags ..
        " orientation=vertical minvalue=0 maxvalue=100 visiblerange=1 pageoverlap=1 increment=1 value=0" ..
        " containerimage=" .. Layout.TypedImage(Layout.Images.ScrollTrack) ..
        " thumbimage=" .. Layout.TypedImage(Layout.Images.ScrollThumb) .. " >"
end

function Sims2UI.SetupScroll(window, control, total, visible, value)
    if not S2UI_ScrollSetup then
        return false, "this version of Sims2UIFramework has no scroll bars"
    end
    local ok, problem = S2UI_ScrollSetup(window, Sims2UI.IdArgument(control), total, visible, value or 0)
    local wheel = Sims2UI.scrollAreas[Sims2UI.ControlId(control)]
    if ok and wheel and S2UI_ScrollArea then
        S2UI_ScrollArea(window, Sims2UI.IdArgument(control), wheel.left, wheel.top, wheel.right, wheel.bottom, wheel.step)
    end
    return ok, problem
end
