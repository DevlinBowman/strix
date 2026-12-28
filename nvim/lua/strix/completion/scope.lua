-- Select candidates from one linked scope. A supplied role is public, while
-- its helper functions belong only to the universe that declared them.
local api = vim.api
local M = {}

local function enclosing(buf, row)
    local rows = api.nvim_buf_get_lines(buf, 0, row, false)
    for i = #rows, 1, -1 do
        local line = vim.trim(rows[i])
        if line:match("^::") or (line:match("^;") and not line:find(":")) then
            return line:match("^[;:]+%s*([%w_.]+)"), line:match("%^([%w_.]+)")
        end
    end
end

local function visible(index, path, item)
    if item.kind == "library" then return true end
    if item.kind == "contract" then return index.universe[path] end
    if item.kind == "primitive" or item.kind == "role" or item.kind == "clause" then return true end
    return index.universe[item.site.path] == index.universe[path]
end

local function model(symbols, owner, name)
    for _, item in ipairs(symbols) do
        if item.name == name and item.kind == "local" and item.owner == owner then return item.type end
    end

    for _, item in ipairs(symbols) do
        if item.name == name then
            if item.kind == "definition" then return name end
            if item.kind == "instance" or item.kind == "rule" then return item.type end
        end
    end
end

local function memberType(symbols, owner, address)
    local base = model(symbols, owner, address)
    if base then return base end

    local root, field = address:match("^(.*)%.([%w_]+)$")
    if not root then return end

    base = memberType(symbols, owner, root)
    for _, item in ipairs(symbols) do
        if item.kind == "field" and item.owner == base and item.name == field then return item.type end
    end
end

local function accepts(item, marker, owner, parent, base, binding)
    local kind = item.kind

    if marker == "^" then
        return kind == "primitive" or kind == "contract" or kind == "role" or kind == "definition"
            or kind == "rule" or kind == "state" or kind == "function"
    end
    if marker == "@" then
        return kind == "definition" or kind == "instance" or kind == "rule"
            or kind == "function" or kind == "state"
    end
    if binding then
        return (kind == "field" or kind == "clause") and item.owner == parent
    end
    if kind == "local" then return owner == item.owner end
    if kind == "field" then return item.owner == base end
    return kind == "function"
end

function M.candidates(index, buf, path, row, before)
    if before:match("^%s*#") or before:match("^%s*//") then return {} end
    local _, quotes = before:gsub('\\"', ""):gsub('"', "")
    if quotes % 2 == 1 then return {} end

    local symbols = {}
    for _, item in ipairs(index.symbols) do
        if visible(index, path, item) then table.insert(symbols, item) end
    end

    local owner, parent = enclosing(buf, row)
    local marker, word = before:match("([@%^]?)([%w_.]*)$")
    local address, prefix = word:match("^(.*)%.([%w_]*)$")
    local base = model(symbols, owner, owner)
    if address then base = memberType(symbols, owner, address) end

    local binding = before:match("^%s*[%w_]*$")
    local qualification = address and address .. "." or ""
    local fragment = (prefix or word):lower()
    local results, seen = {}, {}

    local function add(item, name)
        if seen[name] or not vim.startswith(name:lower(), fragment) then return end

        local detail = item.kind
        if item.type ~= "" and item.site.length > 0 then detail = detail .. " ^" .. item.type end

        seen[name] = true
        table.insert(results, { word = name, menu = detail, kind = item.kind })
    end

    for _, item in ipairs(symbols) do
        if item.kind == "library" then
            local name = marker == "^" and item.name or item.name:gsub("^Strix", "S")
            if marker ~= "@" and vim.startswith(name, qualification) then
                local member = name:sub(#qualification + 1)
                if not member:find(".", 1, true) then add(item, member) end
            end
        elseif address and marker ~= "^" and item.kind == "field" and item.owner == base then
            add(item, item.name)
        elseif vim.startswith(item.name, qualification) and accepts(item, marker, owner, parent, base, binding) then
            add(item, item.name:sub(#qualification + 1))
        end
    end
    return results
end

return M
