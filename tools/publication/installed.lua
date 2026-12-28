-- Verify that the standalone plugin and installed helper can run and navigate
-- an external project without a neighboring source checkout or build.
local api = vim.api
local packages, installed, project = arg[1], arg[2], arg[3]

vim.opt.packpath:prepend(packages)
vim.cmd("packloadall")
vim.cmd("filetype plugin on")
assert(require("strix.helper").binary() == installed .. "/bin/strix-editor")

local function waitFor(test, why)
    assert(vim.wait(4000, test, 10), why .. " " .. api.nvim_buf_get_name(0) .. " " .. vim.v.errmsg)
end

local function open(path)
    vim.cmd.edit(vim.fn.fnameescape(project .. "/" .. path))
    assert(vim.bo.filetype == "strix")
    assert(vim.b.strix_attached)
end

local function jump(word, expected)
    local row = vim.fn.search("\\V" .. word, "cw")
    assert(row > 0, word)

    vim.cmd("normal gd")
    waitFor(function() return api.nvim_buf_get_name(0) == expected end, word .. " expected " .. expected)
end

open("actors/players.strix")
vim.cmd("Sx Hit Ada")
waitFor(function()
    for _, buf in ipairs(api.nvim_list_bufs()) do
        if api.nvim_buf_get_name(buf):match("^strix://inspection/") then
            local out = table.concat(api.nvim_buf_get_lines(buf, 0, -1, false), "\n")
            return out:find("Life : 5", 1, true) ~= nil
        end
    end
    return false
end, "live session")
vim.cmd("Sx quit")

jump("^Integer", installed .. "/share/strix/src/language/values.cpp")
open("duel.strix")
jump("^Player", project .. "/actors/players.strix")
open("duel.strix")
jump("^Filter", installed .. "/share/strix/src/language/native.strix")
jump("^Predicate", installed .. "/share/strix/src/language/universe/universe.cpp")

assert(vim.v.errmsg == "", vim.v.errmsg)
print("Installed navigation and live session passed")
