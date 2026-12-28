-- Align bindings within each Strix body and separate adjacent declarations.
-- Preserve existing blank lines and the spacing on both sides of comments.
local api = vim.api
local M = {}

local function binding(text)
    local key, op, value = text:match("^([;*+%%%-]?%s*[@%^]?[%a_][%w_.]*)%s*(:)%s*(.*)$")
    if not key then
        key, op, value = text:match("^([@%^]?[%a_][%w_.]*)%s+([<>%-]+)%s+(.+)$")
        if op ~= "->" and op ~= "<-" and op ~= "<->" then return end
    end

    return {
        key = key,
        operator = op,
        value = value,
        marker = value:match("^[@%^]") and 1 or 0,
    }
end

local function include(body, entry, row, indent)
    entry.row = row
    entry.start = #indent + #entry.key
    entry.width = vim.fn.strdisplaywidth(indent .. entry.key)

    body.key = math.max(body.key, entry.width)
    body.operator = math.max(body.operator, #entry.operator)
    body.marker = math.max(body.marker, entry.marker)
    table.insert(body.entries, entry)
end

local function groups(lines)
    local bodies, stack, gaps = {}, {}, {}
    local previousCode

    local function collect(row, line)
        local indent, text = line:match("^(%s*)(.*)$")
        if text == "" or text:match("^#") or text:match("^//") then return end

        local entry = binding(text)
        local adjacent = previousCode == row - 1
        previousCode = row

        if text:match("^::") or (text:match("^;") and not entry) then
            if adjacent then table.insert(gaps, row) end
            stack = {}
            return
        end

        local depth = vim.fn.strdisplaywidth(indent)
        while #stack > 0 and stack[#stack].depth > depth do
            table.remove(stack)
        end
        if not entry then return end

        local body = stack[#stack]
        if not body or body.depth < depth then
            body = { depth = depth, key = 0, operator = 0, marker = 0, entries = {} }
            table.insert(stack, body)
            table.insert(bodies, body)
        end

        include(body, entry, row, indent)
    end

    for row, line in ipairs(lines) do
        collect(row, line)
    end
    return bodies, gaps
end

local function separator(body, entry)
    local before = string.rep(" ", body.key - entry.width + 1)
    local result = before .. entry.operator
    if entry.value == "" then return result end

    local padding = body.operator - #entry.operator + body.marker - entry.marker
    return result .. string.rep(" ", padding + 1)
end

function M.apply(buf, first, last)
    local lines = api.nvim_buf_get_lines(buf, first - 1, last, false)
    local bodies, gaps = groups(lines)
    local changed = false

    local function beginEdit()
        if changed then vim.cmd.undojoin() end
        changed = true
    end

    for _, body in ipairs(bodies) do
        for _, entry in ipairs(body.entries) do
            local line = lines[entry.row]
            local stop = #line - #entry.value
            local replacement = separator(body, entry)
            if line:sub(entry.start + 1, stop) ~= replacement then
                local row = first + entry.row - 2
                beginEdit()
                api.nvim_buf_set_text(buf, row, entry.start, row, stop, { replacement })
            end
        end
    end

    -- Insert from the bottom so every edit uses the original line numbers.
    for i = #gaps, 1, -1 do
        local row = first + gaps[i] - 2
        beginEdit()
        api.nvim_buf_set_lines(buf, row, row, false, { "" })
    end
end

return M
