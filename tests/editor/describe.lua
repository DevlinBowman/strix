-- Verify whole-file and visual readings against the project compiler and
-- confirm that source inspection leaves the buffer and prompt state intact.
local api = vim.api
local root = arg[1]
vim.g.mapleader = " "
vim.g.strix_editor = arg[2]
vim.opt.runtimepath:prepend(root .. "/nvim")
vim.cmd("filetype plugin on")

local function edit(path)
    vim.cmd.edit(vim.fn.fnameescape(root .. "/" .. path))
    assert(vim.bo.filetype == "strix")
end

local panel
local function read(keys, expected)
    local focus = api.nvim_get_current_win()
    local tick = panel and api.nvim_buf_get_changedtick(panel)
    api.nvim_feedkeys(keys, "mtx", false)

    local done = vim.wait(3000, function()
        for _, win in ipairs(api.nvim_list_wins()) do
            local buf = api.nvim_win_get_buf(win)
            if api.nvim_buf_get_name(buf):match("^strix://inspection/") then
                assert(not panel or panel == buf)
                panel = buf
                return api.nvim_buf_get_changedtick(buf) ~= tick
            end
        end
        return false
    end, 10)
    assert(done, "Missing report for " .. keys .. " " .. vim.v.errmsg)
    assert(api.nvim_get_current_win() == focus and not vim.bo[panel].modifiable)
    assert(vim.v.errmsg == "", vim.v.errmsg)

    local report = table.concat(api.nvim_buf_get_lines(panel, 1, -1, false), "\n")
    assert(report:find(expected, 1, true), report)
    return report
end

edit("tests/fixtures/duel/duel.strix")
local original = api.nvim_buf_get_changedtick(0)
local file = read(" sd", "Define Hit as an Action")
assert(file:find("Define Wounded") < file:find("Define Hit"))
assert(file:find("Define a function named RemainingLife"))
assert(not file:find("Define Player"))
assert(read(":sx :describe\r", "Define Hit") == file)

local hit = read(":sx :describe @Hit\r", "decreasing Life by 5")
assert(read("12GV2j sd", "Define Hit") == hit)
assert(read(":StrixDescribe\r", "Define Wounded") == file)
assert(read(":14StrixDescribe\r", "Define Hit") == hit)
local pair = read("8GV6j:sx :describe\r", "Define Wounded")
assert(pair:find("Define Hit") and not pair:find("Define Heal"))
read(":1StrixDescribe\r", "No Strix declarations")
assert(api.nvim_buf_get_changedtick(0) == original)

read(":sx Hit Ada\r", "Life : 5")
edit("tests/fixtures/duel/players.strix")
local players = read(" sd", "Create an instance named Ada")
assert(players:find("Life initially set to 10"))
assert(players:find("Create an instance named Bea"))
local log = read(":sx :log\r", "2  Hit Ada")
assert(not log:find("3  "))
read(":sx @Ada.Life\r", "@Ada.Life : 5")
read(":sx :describe before : @Ada.Life\r", "Bind before to the current value of Ada.Life")

edit("tests/fixtures/pulse.strix")
read(":27StrixDescribe\r", "Define a function named Unblocked")
read(":31,34StrixDescribe\r", "Deal")
edit("tests/fixtures/annotations/positions.strix")
local positions = read(" sd", "Define a function named Total")
assert(positions:find("hits") and positions:find("arrival"))
assert(positions:find("S.print", 1, true))

edit("tests/fixtures/duel/duel.strix")
api.nvim_buf_set_lines(0, 13, 14, false, { "    change : Life - 7" })
read("12GV2j sd", "decreasing Life by 7")
assert(vim.bo.modified and vim.fn.readfile(api.nvim_buf_get_name(0))[14]:find("5"))

vim.bo.filetype = "text"
assert(vim.fn.exists(":StrixDescribe") == 0)
assert(vim.fn.maparg(" sd", "n") == "")
assert(vim.fn.maparg(" sd", "x") == "")
