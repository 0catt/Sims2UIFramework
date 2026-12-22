Sims2UI = Sims2UI or {}
Sims2UI.Layout = Sims2UI.Layout or {}

local Layout = Sims2UI.Layout

function Layout.StackItem(child)
    local item = { controls = {} }
    if type(child) == "table" and child.group then
        item.group = true
        item.id = child.id and Sims2UI.ControlId(child.id)
        item.visible = child.visible
        item.controls = Layout.ParseChildren(child.children)
    else
        Layout.ParseControls(child, item.controls)
        item.visible = false
        for index = 1, table.getn(item.controls) do
            if item.controls[index].visible then
                item.visible = true
            end
        end
    end
    local height = 0
    for index = 1, table.getn(item.controls) do
        height = math.max(height, item.controls[index].bottom)
    end
    item.height = type(child) == "table" and child.height or height
    return item
end

function Layout.Stack(options)
    local stack = { x = options.x or 0, y = options.y or 0, gap = options.gap or 0, items = {}, members = {} }
    Sims2UI.layoutStacks = Sims2UI.layoutStacks or {}
    table.insert(Sims2UI.layoutStacks, stack)
    local lines = {}
    local top = stack.y
    for index = 1, table.getn(options.children or {}) do
        local item = Layout.StackItem(options.children[index])
        table.insert(stack.items, item)
        item.top = top
        if item.group and item.id then
            stack.members[item.id] = { stack = stack, item = item }
        end
        for control = 1, table.getn(item.controls) do
            local entry = item.controls[control]
            stack.members[entry.id] = { stack = stack, item = item, control = entry }
            table.insert(lines, Layout.MoveControl(entry, stack.x, top, item.group and not item.visible))
        end
        if item.visible then
            top = top + item.height + stack.gap
        end
    end
    return table.concat(lines, "\r\n")
end

Sims2UI.windowStacks = Sims2UI.windowStacks or {}
Sims2UI.stackStates = Sims2UI.stackStates or {}

function Sims2UI.FirstStackMember(stack)
    for id, member in pairs(stack.members) do
        if member.control then
            return id
        end
    end
    return nil
end

function Sims2UI.StackMemberMap(stacks)
    local members = {}
    for index = 1, table.getn(stacks) do
        for id, member in pairs(stacks[index].members) do
            members[id] = member
        end
    end
    return members
end

function Sims2UI.StackState(window, stack)
    local states = Sims2UI.stackStates[window]
    if not states then
        states = {}
        Sims2UI.stackStates[window] = states
    end
    local state = states[stack]
    if not state then
        state = { controls = {}, groups = {}, tops = {}, areas = {}, heights = {} }
        for index = 1, table.getn(stack.items) do
            local item = stack.items[index]
            state.groups[item] = item.visible
            state.tops[item] = item.top
            for control = 1, table.getn(item.controls) do
                state.controls[item.controls[control].id] = item.controls[control].visible
            end
        end
        states[stack] = state
    end
    return state
end

function Sims2UI.StackItemVisible(state, item)
    if item.group then
        return state.groups[item]
    end
    for index = 1, table.getn(item.controls) do
        if state.controls[item.controls[index].id] then
            return true
        end
    end
    return false
end

function Sims2UI.StackItemHeight(state, item)
    return state.heights[item] or item.height
end

function Sims2UI.PlaceStackControl(window, stack, state, entry, top)
    local area = state.areas[entry.id] or { entry.left, entry.top, entry.right, entry.bottom }
    return S2UI_SetControlArea(window, Sims2UI.IdArgument(entry.id), stack.x + area[1], top + area[2],
        stack.x + area[3], top + area[4])
end

function Sims2UI.ReflowStack(window, stack, state)
    local top = stack.y
    for index = 1, table.getn(stack.items) do
        local item = stack.items[index]
        if Sims2UI.StackItemVisible(state, item) then
            if state.tops[item] ~= top then
                state.tops[item] = top
                for control = 1, table.getn(item.controls) do
                    Sims2UI.PlaceStackControl(window, stack, state, item.controls[control], top)
                end
            end
            top = top + Sims2UI.StackItemHeight(state, item) + stack.gap
        end
    end
end

function Sims2UI.SetStackVisible(window, member, visible)
    local state = Sims2UI.StackState(window, member.stack)
    local item = member.item
    local before = Sims2UI.StackItemVisible(state, item)
    local result = true
    if member.control then
        state.controls[member.control.id] = visible
        result = S2UI_SetVisible(window, Sims2UI.IdArgument(member.control.id), visible and (not item.group or state.groups[item]) and true or false)
    else
        state.groups[item] = visible
        for index = 1, table.getn(item.controls) do
            local entry = item.controls[index]
            S2UI_SetVisible(window, Sims2UI.IdArgument(entry.id), visible and state.controls[entry.id] and true or false)
        end
    end
    if Sims2UI.StackItemVisible(state, item) ~= before and S2UI_SetControlArea then
        Sims2UI.ReflowStack(window, member.stack, state)
    end
    return result
end

function Sims2UI.SetStackControlArea(window, member, left, top, right, bottom)
    local state = Sims2UI.StackState(window, member.stack)
    local entry = member.control
    local area = state.areas[entry.id] or { entry.left, entry.top, entry.right, entry.bottom }
    if area[1] == left and area[2] == top and area[3] == right and area[4] == bottom then
        return true
    end
    state.areas[entry.id] = { left, top, right, bottom }
    return Sims2UI.PlaceStackControl(window, member.stack, state, entry, state.tops[member.item])
end

function Sims2UI.SetStackItemHeight(window, member, height)
    local state = Sims2UI.StackState(window, member.stack)
    if Sims2UI.StackItemHeight(state, member.item) == height then
        return true
    end
    state.heights[member.item] = height
    if Sims2UI.StackItemVisible(state, member.item) then
        Sims2UI.ReflowStack(window, member.stack, state)
    end
    return true
end
