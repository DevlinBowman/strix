-- Send the actual buffer path for every check. Only the helper decides which
-- other buffers share a scope, including when membership changes mid-edit.
local api = vim.api
local highlights = require("strix.highlights")
local protocol = require("strix.protocol")
local namespace = api.nvim_create_namespace("strix")
local helper = require("strix.helper")
local pending = {}
local indexes = {}
local serial = 0
local M = {}

local function publish(request, result, revision)
    local buffers = protocol.buffers()
    local index = { symbols = result.symbols, universe = result.universe, linked = result.linked }

    local diagnostics = {}
    for _, error in ipairs(result.errors) do
        local path = error.path
        diagnostics[path] = diagnostics[path] or {}
        table.insert(diagnostics[path], {
            lnum = error.row - 1,
            col = error.col,
            end_col = error.length > 0 and error.col + error.length or nil,
            severity = vim.diagnostic.severity.ERROR,
            source = "Strix",
            message = error.message,
        })
    end

    for path, buf in pairs(buffers) do
        local previous = indexes[buf]
        local member = result.files[path] and not result.universe[path] and vim.fs.basename(path) ~= "strix.workspace"
        if (path == request or member) and (not previous or previous.revision < revision) then
            -- Retain a linked scope during incomplete edits only within the same project.
            local scope = index
            if not result.linked and previous and previous.project == result.project then
                scope = previous.scope
            end
            indexes[buf] = { revision = revision, project = result.project, scope = scope }
            vim.diagnostic.set(namespace, buf, diagnostics[path] or {})
            if result.linked then highlights.apply(buf, result.calls[path]) end
        end
    end
end

local function run(path, callback)
    local binary = helper.binary()
    if not binary then return end

    serial = serial + 1
    local revision = serial
    local input = protocol.snapshot(protocol.buffers())
    local job
    job = vim.system({ binary, path }, { stdin = input }, vim.schedule_wrap(function(process)
        if pending[path] ~= job then return end
        pending[path] = nil

        if process.code ~= 0 then
            vim.notify("Strix analysis failed. " .. process.stderr, vim.log.levels.ERROR)
            return
        end

        local result = protocol.decode(process.stdout)
        publish(path, result, revision)
        if callback then callback(result) end
    end))
    pending[path] = job
end

function M.index(buf)
    local entry = indexes[buf == 0 and api.nvim_get_current_buf() or buf]
    return entry and entry.scope
end

function M.check(buf, callback)
    local path = protocol.path(buf)
    if path == "" then return end

    if callback then
        run(path, callback)
        return
    end

    local timer
    timer = vim.defer_fn(function()
        if pending[path] ~= timer then return end
        pending[path] = nil
        if api.nvim_buf_is_loaded(buf) and vim.b[buf].strix_attached and protocol.path(buf) == path then
            run(path)
        end
    end, 180)
    pending[path] = timer
end

function M.detach(buf)
    indexes[buf] = nil
    api.nvim_del_augroup_by_name("strix_" .. buf)
    api.nvim_buf_del_user_command(buf, "Sx")
    api.nvim_buf_del_user_command(buf, "StrixCheck")
    api.nvim_buf_del_user_command(buf, "StrixDescribe")
    vim.keymap.del({ "n", "x" }, "<leader>sd", { buffer = buf })
    api.nvim_buf_del_user_command(buf, "StrixFormat")
    vim.keymap.del({ "n", "x" }, "<leader>ff", { buffer = buf })
    vim.keymap.del("n", "K", { buffer = buf })
    vim.keymap.del("n", "gd", { buffer = buf })
    vim.keymap.del("n", "grr", { buffer = buf })
    vim.diagnostic.reset(namespace, buf)
    highlights.clear(buf)
    vim.bo[buf].omnifunc = vim.b[buf].strix_omnifunc
    vim.b[buf].strix_omnifunc = nil
    vim.b[buf].strix_attached = nil
end

return M
