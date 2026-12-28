-- Follow compiler links through Neovim's jump stack and location lists.
-- Resolve references by declaration position, including fields and scoped locals.
local api = vim.api
local analysis = require("strix.analysis")
local protocol = require("strix.protocol")
local M = {}

local function contains(site, path, cursor)
    return site.path == path and site.row == cursor[1]
        and site.col <= cursor[2] and cursor[2] < site.col + site.length
end

local function resolve(result, path, cursor)
    local links = result.links
    for _, link in ipairs(links) do
        if contains(link.site, path, cursor) then return link.target end
    end
    for _, link in ipairs(links) do
        if contains(link.target, path, cursor) then return link.target end
    end
    for _, symbol in ipairs(result.symbols) do
        if contains(symbol.site, path, cursor) then return symbol.site end
    end
end

local function list(title, sites)
    local items = {}
    local lines = {}
    local buffers = protocol.buffers()
    for _, site in ipairs(sites) do
        local path = site.path
        if not site.message and not lines[path] then
            local buf = buffers[path]
            lines[path] = buf and api.nvim_buf_get_lines(buf, 0, -1, false) or vim.fn.readfile(path)
        end

        table.insert(items, {
            filename = path,
            lnum = site.row,
            col = site.col + 1,
            text = site.message or vim.trim(lines[path][site.row]),
        })
    end

    vim.fn.setloclist(0, {}, " ", { title = title, items = items })
    if #items > 0 then
        vim.cmd.lopen()
    else
        vim.notify(title .. " — no results")
    end
end

local function references(links, target)
    local sites = {}
    for _, link in ipairs(links) do
        if vim.deep_equal(link.target, target) then table.insert(sites, link.site) end
    end

    table.sort(sites, function(a, b)
        if a.path ~= b.path then return a.path < b.path end
        if a.row ~= b.row then return a.row < b.row end
        return a.col < b.col
    end)
    list("Strix references", sites)
end

local function jump(target, symbol)
    local start = { line = target.row - 1, character = target.col }
    if symbol and target.length == 0 then
        if vim.fn.filereadable(target.path) == 0 then
            return vim.notify("Strix source unavailable at " .. target.path)
        end

        local line = vim.fn.readfile(target.path, "", target.row)[target.row] or ""
        start.character = (line:find(symbol.name, 1, true) or 1) - 1
    end
    vim.lsp.util.show_document({
        uri = vim.uri_from_fname(target.path),
        range = { start = start, ["end"] = start },
    }, "utf-8")
end

function M.request(action)
    local buf = api.nvim_get_current_buf()
    local win = api.nvim_get_current_win()
    local cursor = api.nvim_win_get_cursor(win)
    local path = protocol.path(buf)

    analysis.check(buf, function(result)
        if win ~= api.nvim_get_current_win() or buf ~= api.nvim_get_current_buf() then return end
        if action == "check" then return list("Strix diagnostics", result.errors) end
        if not vim.deep_equal(cursor, api.nvim_win_get_cursor(win)) then return end

        local target = resolve(result, path, cursor)
        if not target then return vim.notify("No Strix definition here") end
        if action == "references" then return references(result.links, target) end

        local symbol
        for _, entry in ipairs(result.symbols) do
            if vim.deep_equal(entry.site, target) then
                symbol = entry
                break
            end
        end

        if action == "hover" then
            require("strix.hover").show(target, symbol)
        else
            jump(target, symbol)
        end
    end)
end

return M
