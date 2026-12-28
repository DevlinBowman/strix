-- Exercise typed :sx commands, project snapshots and private prompt state
-- through the same filetype hooks used in an interactive Neovim.
local api = vim.api
local root = arg[1]
vim.g.strix_editor = arg[2]
vim.opt.runtimepath:prepend(root .. "/nvim")
vim.cmd("filetype plugin on")

local function results()
    for _, win in ipairs(api.nvim_tabpage_list_wins(0)) do
        local buf = api.nvim_win_get_buf(win)
        if api.nvim_buf_get_name(buf):match("^strix://inspection/") then
            assert(not vim.bo[buf].modifiable)
            return win, api.nvim_buf_get_lines(buf, 0, -1, false)
        end
    end
end

local function query(input, expected)
    local focus = api.nvim_get_current_win()
    local command = input == "" and ":sx" or ":sx " .. input
    api.nvim_feedkeys(command .. "\r", "mtx", false)

    local header = "# :sx " .. (input == "" and "?" or input)
    local report
    local done = vim.wait(3000, function()
        local _, lines = results()
        if not lines or lines[1] ~= header then return false end

        report = table.concat(lines, "\n", 2)
        return report:find(expected, 1, true) ~= nil
    end, 10)
    assert(done, command .. " expected " .. expected .. ", received " .. tostring(report))
    assert(api.nvim_get_current_win() == focus)
    assert(vim.v.errmsg == "", vim.v.errmsg)
    return report
end

local function quit()
    api.nvim_feedkeys(":sx quit\r", "mtx", false)
    assert(not results())
end

local duel = root .. "/tests/fixtures/duel/"
vim.cmd.edit(vim.fn.fnameescape(duel .. "duel.strix"))
local source = api.nvim_get_current_win()
assert(vim.tbl_contains(vim.fn.getcompletion("Sx ? W", "cmdline"), "Wounded"))
query("", "[2] Ada Bea")
local panel = results()
local wounded = query("? Wounded", "; Bea ^Player")
assert(not wounded:find("; Ada", 1, true))
query("? ^Alive and _.Life < _.FullLife", "[1] Bea")
query(":preview Hit Ada", "Life : 10 -> 5")
query("@Ada.Life", "@Ada.Life : 10")
query("Hit Ada", "Life : 5")
query(":log", "6  Hit Ada")
assert(results() == panel and #api.nvim_list_wins() == 2)

-- Closing the report leaves the project running, even across project switches.
api.nvim_set_current_win(panel)
query("@Ada.Life", "@Ada.Life : 5")
api.nvim_feedkeys("q", "mtx", false)
assert(not results() and api.nvim_get_current_win() == source)

vim.cmd.edit(vim.fn.fnameescape(root .. "/tests/fixtures/inventory/strix.project"))
query("@pen.Count", "@pen.Count")
quit()

vim.cmd.edit(vim.fn.fnameescape(duel .. "players.strix"))
query("@Ada.Life", "@Ada.Life : 5")
query(":reset", "Reopened")
query("@Ada.Life", "@Ada.Life : 10")

-- Changing an unsaved sibling reopens the world and clears the old history.
local players = api.nvim_get_current_buf()
local row = assert(vim.fn.search("^    Life : 10$", "nw"))
api.nvim_buf_set_lines(players, row - 1, row, false, { "    Life : 42" })
vim.cmd.edit(vim.fn.fnameescape(duel .. "duel.strix"))
query(":log", "(none)")
query("@Ada.Life", "@Ada.Life : 42")
assert(vim.fn.readfile(duel .. "players.strix")[row] == "    Life : 10")

api.nvim_buf_set_lines(players, row - 1, row, false, { "    oops" })
query("@Ada", "players.strix")
api.nvim_buf_set_lines(players, row - 1, row, false, { "    Life : 9" })
query("@Ada.Life", "@Ada.Life : 9")
quit()

vim.cmd.edit(vim.fn.fnameescape(root .. "/tests/fixtures/pulse.strix"))
query("@Deal", ":: Deal ^Adjustment")
quit()

vim.bo.filetype = "text"
assert(vim.fn.exists(":Sx") == 0)
assert(#api.nvim_get_autocmds({ buffer = 0, event = "CmdlineChanged" }) == 0)
