-- Exchange source snapshots and zero-based byte ranges with strix-editor.
-- NUL separators preserve spaces, tabs, quotes and newlines in paths and text.
local api = vim.api
local M = {}

function M.path(buf)
    local path = api.nvim_buf_get_name(buf)
    return vim.fn.resolve(path)
end

function M.buffers()
    local buffers = {}
    for _, buf in ipairs(api.nvim_list_bufs()) do
        if api.nvim_buf_is_loaded(buf) and vim.bo[buf].filetype == "strix" then
            local path = M.path(buf)
            if path ~= "" then buffers[path] = buf end
        end
    end
    return buffers
end

function M.snapshot(buffers)
    local input = {}
    for path, buf in pairs(buffers) do
        if vim.bo[buf].modified or vim.fn.filereadable(path) == 0 then
            local lines = api.nvim_buf_get_lines(buf, 0, -1, false)
            table.insert(input, path)
            table.insert(input, table.concat(lines, "\n"))
        end
    end

    table.insert(input, "")
    return table.concat(input, "\0")
end

function M.decode(output)
    local result = { files = {}, universe = {}, symbols = {}, links = {}, calls = {}, errors = {} }
    local parts = vim.gsplit(output, "\0", { plain = true })

    local function position()
        local path = assert(parts(), "missing source path in Strix response")
        local row = tonumber(parts())
        local col = tonumber(parts())
        local length = tonumber(parts())
        return { path = path, row = row, col = col, length = length }
    end

    for kind in parts do
        if kind == "file" then
            result.files[parts()] = true
        elseif kind == "project" then
            result.project = parts()
        elseif kind == "linked" then
            result.linked = true
        elseif kind == "universe" then
            result.universe[parts()] = true
        elseif kind == "symbol" then
            local site = position()
            local category = parts()
            local name = parts()
            local owner = parts()
            local value = parts()
            table.insert(result.symbols, { site = site, kind = category, name = name, owner = owner, type = value })
        elseif kind == "link" then
            local site = position()
            table.insert(result.links, { site = site, target = position() })
        elseif kind == "call" then
            local site = position()
            local path = site.path
            result.calls[path] = result.calls[path] or {}
            table.insert(result.calls[path], site)
        elseif kind == "error" then
            local site = position()
            site.message = parts()
            table.insert(result.errors, site)
        end
    end
    return result
end

return M
