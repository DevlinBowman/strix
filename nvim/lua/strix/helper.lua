-- Locate the installed Strix helper. A source checkout also supports its local
-- development build so the plugin can be tested before installation.
local plugin = vim.fs.dirname(debug.getinfo(1, "S").source:sub(2))
local checkout = vim.fs.normalize(plugin .. "/../../..")
local M = {}

function M.binary()
    local configured = vim.g.strix_editor
    if configured then
        local path = vim.fn.exepath(configured)
        if path ~= "" then return path end

        vim.notify_once("Cannot run vim.g.strix_editor at " .. configured, vim.log.levels.WARN)
        return
    end

    local installed = vim.fn.exepath("strix-editor")
    if installed ~= "" then return installed end

    local local_build = checkout .. "/build/strix-editor"
    if vim.fn.filereadable(checkout .. "/tools/editor/CMakeLists.txt") == 1
        and vim.fn.executable(local_build) == 1 then
        return local_build
    end

    vim.notify_once("Install strix-editor on PATH or set vim.g.strix_editor.", vim.log.levels.WARN)
end

function M.version(binary)
    local info = vim.uv.fs_stat(binary)
    if not info then return end

    return { path = binary, inode = info.ino, modified = info.mtime, size = info.size }
end

return M
