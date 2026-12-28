-- Open independent Worlds in one directory before any background checks. The
-- installed helper must handle unsaved boundaries and keep prompt state private.
local api = vim.api
local dir = vim.fn.tempname() .. " Strix projects"
vim.fn.mkdir(dir .. "/bin", "p")
vim.fn.mkdir(dir .. "/nested", "p")
vim.opt.runtimepath:prepend(arg[1] .. "/nvim")
vim.cmd("filetype plugin on")

local binary = dir .. "/bin/" .. vim.fs.basename(arg[2])
assert(vim.uv.fs_copyfile(arg[2], binary))
local separator = vim.fn.has("win32") == 1 and ";" or ":"
vim.env.PATH = dir .. "/bin" .. separator .. vim.env.PATH

local helper = require("strix.helper")
assert(helper.binary() == binary, "did not find strix-editor on PATH")
vim.g.strix_editor = arg[2]
assert(helper.binary() == arg[2], "explicit helper override ignored")
vim.g.strix_editor = nil

local analysis = require("strix.analysis")
local session = require("strix.query.session")
local protocol = require("strix.protocol")
local function edit(name)
    vim.cmd.edit(vim.fn.fnameescape(dir .. "/" .. name))
    assert(vim.bo.filetype == "strix", name)
    return api.nvim_get_current_buf()
end

local function query(line, expected, mode)
    local text, failure, key
    session.send(protocol.path(0), mode or "submit", line, function(reply, err, project)
        text, failure, key = reply, err, project
    end)

    assert(vim.wait(3000, function() return text or failure end, 5), "missing reply to " .. line)
    assert(not failure, failure)
    assert(text:find(expected, 1, true), line .. " gave " .. text)
    return key
end

local function inspect()
    local result
    analysis.check(api.nvim_get_current_buf(), function(response)
        result = response
    end)

    assert(vim.wait(3000, function() return result ~= nil end, 5), "missing project analysis")
    assert(result.linked, vim.inspect(result.errors))
    return result
end

local model = {
    ":: Player _",
    "    Life : ^Integer",
    ":: Hit ^Action",
    "    target : ^Player",
    "    change : Life - 5",
}
local groups = {
    ":: First ^Project",
    '    Source : "model.strix"',
    '    Source : "first.strix"',
    ":: Second ^Project",
    '    Source : "second.strix"',
}
vim.fn.writefile(groups, dir .. "/strix.workspace")
vim.fn.writefile(model, dir .. "/model.strix")
vim.fn.writefile({ "; Ada ^Player", "    Life : 10" }, dir .. "/first.strix")
vim.fn.writefile(vim.list_extend(vim.deepcopy(model), { "; Ada ^Player", "    Life : 30" }), dir .. "/second.strix")

edit("first.strix")
local first = query("Hit Ada", "Life : 5")
edit("second.strix")
local second = query("@Ada.Life", "Life : 30")
assert(second ~= first and inspect().project == second)
query("Hit Ada", "Life : 25")
edit("model.strix")
assert(query("@Ada.Life", "Life : 5") == first)
assert(inspect().project == first)
query("", "", "close")
edit("first.strix")
query("@Ada.Life", "Life : 10")

-- Change workspace membership and introduce a project without writing either
-- manifest. Analysis and the running prompt must agree on the new sources.
edit("strix.workspace")
groups[3] = '    Source : "nested/new.strix"'
api.nvim_buf_set_lines(0, 0, -1, false, groups)
edit("second.strix")
query("@Ada.Life", "Life : 25")
edit("nested/new.strix")
api.nvim_buf_set_lines(0, 0, -1, false, { "; Ada ^Player", "    Life : 17" })
local selected = inspect()
assert(selected.files[vim.fn.resolve(dir .. "/model.strix")])
assert(query("@Ada.Life", "Life : 17") == selected.project)

edit("nested/strix.project")
api.nvim_buf_set_lines(0, 0, -1, false, { ":: Local ^Project" })
edit("nested/local.strix")
api.nvim_buf_set_lines(0, 0, -1, false, model)
local nested = inspect()
assert(nested.project ~= selected.project and not nested.files[vim.fn.resolve(dir .. "/model.strix")])
assert(query("Hit Ada", "Life : 12") == nested.project)
edit("nested/new.strix")
query("@Ada.Life", "Life : 12")

-- Simulate a rebuild at the same executable path without touching the real build.
local changed = os.time() + 10
assert(vim.uv.fs_utime(binary, changed, changed))
query("@Ada.Life", "Life : 17")
assert(vim.v.errmsg == "", vim.v.errmsg)
vim.fn.delete(dir, "rf")
