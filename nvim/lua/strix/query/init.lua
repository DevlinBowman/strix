-- Expose the Strix prompt as :sx in source and result buffers. The lowercase
-- alias expands only at the beginning of an Ex command.
local api = vim.api
local protocol = require("strix.protocol")
local session = require("strix.query.session")
local results = require("strix.query.results")
local M = {}

local function complete(path, cmdline, cursor)
    if not path then return {} end
    local line = cmdline:sub(1, cursor):match("^%s*Sx%s+(.*)$")
    if not line then return {} end

    -- Neovim's custom command completion must return its candidates synchronously.
    local words
    session.send(path, "complete", line, function(reply)
        words = vim.split(reply or "", "\n", { plain = true, trimempty = true })
    end)
    -- The first completion can also start a freshly built editor helper.
    vim.wait(1500, function() return words ~= nil end, 5)
    return words or {}
end

local function report(path, mode, input, title)
    local tab = api.nvim_get_current_tabpage()
    session.send(path, mode, input, function(reply, err, key)
        results.show(tab, path, key, title, reply or err, M.attach)
    end)
end

function M.describe(buf, first, last)
    local path = protocol.path(buf)
    if not path:match("%.strix$") then
        return vim.notify("Open a .strix source file to describe it.", vim.log.levels.WARN)
    end

    local range = first .. " " .. last .. "\n" .. path
    local title = vim.fs.basename(path)
    if first ~= 1 or last ~= api.nvim_buf_line_count(buf) then
        title = title .. ":" .. first .. "-" .. last
    end
    report(path, "describe", range, ":StrixDescribe " .. title)
end

local function submit(path, args)
    if not path then
        return vim.notify("Open a named Strix source or strix.project to inspect it.", vim.log.levels.WARN)
    end

    local line = vim.trim(args)
    if line == "quit" then
        local tab = api.nvim_get_current_tabpage()
        results.close(tab, path)
        session.send(path, "close", "", function(_, _, key)
            if key then results.close(tab, path, key) end
        end)
        return
    end

    if line == "" then line = "?" end
    report(path, "submit", line, ":sx " .. line)
end

function M.attach(buf, current, group)
    local source = current == nil
    current = current or function()
        local path = protocol.path(buf)
        if path == "" or vim.fs.basename(path) == "strix.workspace" then return end
        return path
    end

    api.nvim_buf_create_user_command(buf, "Sx", function(opts)
        if source and vim.trim(opts.args) == ":describe" then
            if opts.range == 0 then return M.describe(buf, 1, api.nvim_buf_line_count(buf)) end
            return M.describe(buf, opts.line1, opts.line2)
        end
        if opts.range > 0 then
            return vim.notify("Use :StrixDescribe to inspect selected lines.", vim.log.levels.WARN)
        end

        submit(current(), opts.args)
    end, {
        desc = "Inspect the current Strix project",
        nargs = "*",
        range = true,
        complete = function(_, cmdline, cursor)
            return complete(current(), cmdline, cursor)
        end,
    })

    -- Neovim requires uppercase user commands. Expand before Enter or Tab
    -- without mapping individual keys in searches and other command lines.
    api.nvim_create_autocmd("CmdlineChanged", {
        group = group,
        buffer = buf,
        callback = function(event)
            if event.match ~= ":" then return end

            local line = vim.fn.getcmdline()
            if line == "sx" or line == "'<,'>sx" then
                vim.fn.setcmdline(line:sub(1, -3) .. "Sx")
            end
        end,
    })
end

return M
