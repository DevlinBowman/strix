-- Verify binding alignment and declaration spacing through the Strix mappings.
-- Protect comments, selections, undo history, cursor position and the global shortcut.
local api = vim.api
vim.g.mapleader = " "
vim.g.strix_editor = arg[2]
vim.opt.runtimepath:prepend(arg[1] .. "/nvim")
vim.cmd("filetype plugin on")

vim.keymap.set("n", "<leader>ff", "<Nop>")
vim.cmd.enew()
vim.bo.filetype = "strix"

local original = {
    ":: LowStock ^Filter",
    "    is : ^Stocked",
    "    where : Count < 2",
    "",
    ":: Order ^Restock",
    "    In : @Store",
    "    # comment : untouched",
    "    Destination : @Warehouse",
    '    Label : "A : B -> C"',
    "; {X:A}{Y} ^Cell",
    "    X:1",
    "    Y : 2",
    "; Ada ^Player",
    "    Owner -> @Ada",
    "    X : 3",
    ":: Test -> ^Integer",
    "    ; player : ^Player",
    "    cost : ^Integer",
    "    ->",
    "        if : cost > 2",
    "        then : 1",
    "        else :",
    "            value : cost + 2",
    "            x : value * 2",
    "            -> x",
    ":: Deck _",
    "    List :",
    "        @A : 1",
    "        @Card.B : 2",
    "    // preserve : ^Comment",
    "    Size : 3",
}

local expected = vim.deepcopy(original)
expected[2] = "    is    : ^Stocked"
expected[3] = "    where :  Count < 2"
expected[6] = "    In          : @Store"
expected[9] = '    Label       :  "A : B -> C"'
expected[11] = "    X : 1"
expected[15] = "    X     :   3"
expected[18] = "    cost     : ^Integer"
expected[20] = "        if   : cost > 2"
expected[24] = "            x     : value * 2"
expected[28] = "        @A      : 1"

for _, row in ipairs({ 26, 16, 13, 10 }) do
    table.insert(expected, row, "")
end

local function check(wanted)
    local actual = api.nvim_buf_get_lines(0, 0, -1, false)
    assert(#actual == #wanted)
    for i, line in ipairs(wanted) do
        assert(actual[i] == line, ("Line %d expected %q, got %q"):format(i, line, actual[i]))
    end
    assert(vim.v.errmsg == "", vim.v.errmsg)
end

api.nvim_buf_set_lines(0, 0, -1, false, original)
vim.cmd("let &l:undolevels = &l:undolevels")
api.nvim_win_set_cursor(0, { 2, 10 })
api.nvim_feedkeys(" ff", "mx", false)
check(expected)
assert(vim.fn.expand("<cword>") == "Stocked")

local tick = api.nvim_buf_get_changedtick(0)
vim.cmd.StrixFormat()
assert(api.nvim_buf_get_changedtick(0) == tick)

vim.cmd("silent undo")
check(original)
vim.cmd("normal! gg")
api.nvim_feedkeys("Vjj ff", "mx", false)
local selected = vim.deepcopy(original)
selected[2] = expected[2]
selected[3] = expected[3]
check(selected)

local spacing = {
    ":: A _",
    ":: B _",
    "    ; owner : ^Player",
    "    # Keep this attached",
    ":: C _",
    "// First comment",
    "// Second comment",
    "; one ^C",
    "",
    "",
    "; two ^C",
    "    X : 1",
    "; {X:A}{Y} ^Cell",
    "    X : 1 .. 5",
    "    Y : 1 .. 6",
    ":: Last _",
}
api.nvim_buf_set_lines(0, 0, -1, false, spacing)
vim.cmd("let &l:undolevels = &l:undolevels")
api.nvim_win_set_cursor(0, { 13, 2 })
api.nvim_feedkeys(" ff", "mx", false)

local spaced = vim.deepcopy(spacing)
table.insert(spaced, 16, "")
table.insert(spaced, 13, "")
table.insert(spaced, 2, "")
check(spaced)
assert(api.nvim_get_current_line() == spacing[13])

vim.cmd("silent undo")
check(spacing)
vim.cmd("12,14StrixFormat")
table.insert(spacing, 13, "")
check(spacing)

vim.bo.filetype = "text"
assert(vim.fn.exists(":StrixFormat") == 0)
assert(vim.fn.maparg(" ff", "n", false, true).buffer == 0)
assert(vim.fn.maparg(" ff", "x") == "")
