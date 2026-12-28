-- Let the helper route each request to its project's live World. Match replies
-- to requests in order even when the OS splits a report across several reads.
local helper = require("strix.helper")
local protocol = require("strix.protocol")
local worker
local M = {}

local function start(binary, version)
    local session = { pending = {}, version = version }
    local tail = ""
    local key
    local function receive(_, data)
        if not data or worker ~= session then return end

        local parts = vim.split(tail .. data, "\0", { plain = true })
        tail = table.remove(parts)
        for _, field in ipairs(parts) do
            if key then
                local callback = table.remove(session.pending, 1)
                local resolved = key
                key = nil
                if callback then callback(field, nil, resolved) end
            else
                key = field
            end
        end
    end

    local function exited(result)
        if worker ~= session then return end
        worker = nil

        local reason = vim.trim(result.stderr or "")
        if reason == "" then reason = "Strix session exited. Check your strix-editor installation." end
        for _, callback in ipairs(session.pending) do
            callback(nil, reason)
        end
    end

    session.job = vim.system({ binary, "--session" }, {
        stdin = true,
        stdout = vim.schedule_wrap(receive),
    }, vim.schedule_wrap(exited))
    return session
end

function M.send(path, mode, line, callback)
    if mode == "close" and not worker then return end

    local binary = helper.binary()
    if not binary then return callback(nil, "Install strix-editor to inspect this project.") end

    local version = helper.version(binary)
    if worker and #worker.pending == 0 and not vim.deep_equal(version, worker.version) then
        worker.job:write(nil)
        worker = nil
        vim.notify("Strix editor helper changed. Reopening prompt sessions from source.")
    end
    worker = worker or start(binary, version)

    local input = protocol.snapshot(protocol.buffers())
    table.insert(worker.pending, callback)
    worker.job:write(mode .. "\0" .. path .. "\0" .. line .. "\0" .. input .. "\0")
end

vim.api.nvim_create_autocmd("VimLeavePre", {
    callback = function()
        if worker then worker.job:write(nil) end
    end,
})

return M
