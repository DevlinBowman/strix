-- Show the authored declaration, its adjacent documentation and its origin
-- in Neovim's standard preview window. Read open buffers before disk.
local api = vim.api
local protocol = require("strix.protocol")
local M = {}

local function declaration(target, symbol)
    local buf = protocol.buffers()[target.path]
    local rows = buf and api.nvim_buf_get_lines(buf, 0, -1, false) or vim.fn.readfile(target.path)
    local first = target.row
    local last = first
    if not rows[first] then return {} end

    while rows[first - 1] and rows[first - 1]:match("^%s*[#/]") do
        first = first - 1
    end

    local header = rows[last]
    if header:match("^%s*::") or (header:match("^%s*;") and not header:find(":")) then
        for i = last + 1, #rows do
            local line = vim.trim(rows[i])
            if line:match("^::") or line:match("^[#/]") then break end
            if line:match("^;") and not line:find(":") then break end
            if line ~= "" then last = i end
        end
    end

    local result = vim.list_slice(rows, first, last)
    if symbol and (symbol.kind == "field" or symbol.kind == "local" or symbol.kind == "clause") then
        for i = first - 1, 1, -1 do
            if rows[i]:match("^%s*::") then
                table.insert(result, 1, rows[i])
                break
            end
        end
    end
    return result
end

function M.show(target, symbol)
    local lines
    if symbol and target.length == 0 then
        lines = vim.split(symbol.type, "\n", { plain = true })
        table.insert(lines, 1, "^" .. symbol.name)
    else
        lines = declaration(target, symbol)
    end

    local path = vim.fn.fnamemodify(target.path, ":~:.")
    table.insert(lines, "")
    table.insert(lines, "# " .. path .. ":" .. target.row)
    vim.lsp.util.open_floating_preview(lines, "strix", {
        focus_id = "strix.hover",
        max_width = math.max(30, math.floor(vim.o.columns * 0.75)),
        max_height = math.max(5, math.floor(vim.o.lines * 0.5)),
    })
end

return M
