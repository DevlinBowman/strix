-- Check the actual call spans in Neovim against Strix source, including
-- names that can be data in one scope and functions in another.
local api = vim.api
vim.g.strix_editor = arg[2]
vim.opt.runtimepath:prepend(arg[1] .. "/nvim")
vim.cmd("filetype plugin on")
vim.cmd("syntax enable")

local analysis = require("strix.analysis")
local namespace = api.nvim_get_namespaces()["strix.calls"]

local function check()
    local result
    analysis.check(api.nvim_get_current_buf(), function(snapshot)
        result = snapshot
    end)

    assert(vim.wait(3000, function() return result ~= nil end, 10), "analysis timed out")
    assert(vim.v.errmsg == "", vim.v.errmsg)
    assert(result.linked and #result.errors == 0, vim.inspect(result.errors))
end

local function calls()
    local lines = api.nvim_buf_get_lines(0, 0, -1, false)
    local marks = api.nvim_buf_get_extmarks(0, namespace, 0, -1, { details = true })
    local names = {}
    local lastRow, lastEnd

    for _, mark in ipairs(marks) do
        local row, col = mark[2], mark[3]
        local details = assert(mark[4], "missing highlight details")
        assert(details.hl_group == "strixFunction", vim.inspect(mark))
        assert(details.end_row == row and not details.invalid, vim.inspect(mark))
        assert(row ~= lastRow or col >= lastEnd, "overlapping calls on " .. lines[row + 1])
        lastRow, lastEnd = row, details.end_col

        local name = lines[row + 1]:sub(col + 1, details.end_col)
        table.insert(names, name)
    end
    return table.concat(names, " ")
end

local function foreground(group)
    local style = api.nvim_get_hl(0, { name = group, link = false })
    return assert(style.fg, "missing color for " .. group)
end

local function syntax(row, word, group)
    local line = api.nvim_buf_get_lines(0, row - 1, row, false)[1]
    local col = assert(line:find(word, 1, true))
    local actual = vim.fn.synIDattr(vim.fn.synID(row, col, 1), "name")
    assert(actual == group, word .. " has group " .. actual)
end

vim.cmd.edit(vim.fn.fnameescape(arg[1] .. "/tests/fixtures/functions/combat.strix"))
check()
assert(calls() == "Max Damage", calls())

vim.cmd.edit(vim.fn.fnameescape(vim.fn.tempname() .. ".strix"))
local lines = {
    ":: Arithmetic -> ^Integer",
    "    left : ^Integer",
    "    op : ^String",
    "    right : ^Integer",
    "    -> left + right",
    ":: Choose -> ^Integer",
    "    left : ^Integer",
    "    + words : ^String",
    "    right : ^Integer",
    "    ->",
    "        if : left == 0",
    "        then : right",
    "        else : Arithmetic left words.2 right",
    ":: Unit _",
    "    State : ^Atom",
    ":: Object ^Unit",
    "    State : Arithmetic",
    ":: Note -> ^Atom",
    "    -> Pending",
    ":: Shadow -> ^Integer",
    "    Arithmetic : ^Integer",
    "    -> Arithmetic",
    ":: zero -> ^Integer",
    "    -> 0",
    ":: twice -> ^Integer",
    "    n : ^Integer",
    "    -> n * 2",
    ":: Nested -> ^Integer",
    "    alias : @twice",
    "    -> twice (alias zero) + twice 2",
    ":: List -> + _",
    "    + values : twice 1 | twice 3",
    "    -> values",
    ":: Fields _",
    "    Fn : @twice",
    ":: Read -> ^Integer",
    "    -> @Fields.Fn 5",
    "# Arithmetic left words.2 right",
    "S.print @Object ?has Arithmetic",
    "+ captions : 'an Arithmetic example'",
    'S.print "Arithmetic left words.2 right"',
    'S.print Choose 1 +(" " | "+") 2',
}
api.nvim_buf_set_lines(0, 0, -1, false, lines)
check()
syntax(1, "Arithmetic", "strixFunction")
syntax(1, "Integer", "strixCategory")
syntax(13, "left", "strixField")
syntax(13, "words", "strixField")
syntax(13, "2", "strixNumber")
syntax(13, "right", "strixField")
syntax(16, "Object", "strixDefinition")
syntax(17, "Arithmetic", "strixField")

local functionColor = foreground("strixFunction")
for _, group in ipairs({ "strixCategory", "strixReference", "strixField", "strixDefinition" }) do
    assert(functionColor ~= foreground(group), "function color matches " .. group)
end

local remaining = "twice alias zero twice twice twice Fn Choose"
assert(calls() == "Arithmetic " .. remaining, calls())

api.nvim_buf_set_lines(0, 12, 13, false, { "        else : left" })
check()
assert(calls() == remaining, calls())

vim.bo.filetype = "text"
assert(calls() == "", "call highlights survived filetype change")
