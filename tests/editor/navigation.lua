-- Exercise the installed filetype hooks, real compiler and jump stack without a UI.
local api = vim.api
local root = arg[1]
vim.g.strix_editor = arg[2]
vim.opt.runtimepath:prepend(root .. "/nvim")
vim.cmd("filetype plugin on")

local function wait(predicate, message)
    assert(vim.wait(3000, predicate, 10), message)
    assert(vim.v.errmsg == "", vim.v.errmsg)
end

local function edit(path)
    vim.cmd.edit(vim.fn.fnameescape(path))
    assert(vim.bo.filetype == "strix")
    assert(vim.fn.maparg("gd", "n", false, true).buffer == 1)
end

local function locate(text, word)
    for row, line in ipairs(api.nvim_buf_get_lines(0, 0, -1, false)) do
        if line:find(text, 1, true) then
            local start = assert(line:find(word, 1, true))
            api.nvim_win_set_cursor(0, { row, start - 1 })
            return
        end
    end
    error("Missing " .. text)
end

local function jump(text, word, file, target, name)
    locate(text, word)
    vim.cmd("normal gd")
    wait(function()
        local path = api.nvim_buf_get_name(0)
        if vim.fs.basename(path) ~= file then return false end

        local line = api.nvim_get_current_line()
        local col = api.nvim_win_get_cursor(0)[2]
        return vim.trim(line) == target and line:sub(col + 1, col + #name) == name
    end, "gd from " .. text .. " on " .. word .. " to " .. target)
end

local function changed(row, line)
    api.nvim_buf_set_lines(0, row - 1, row, false, { line })
    api.nvim_exec_autocmds("TextChanged", { buffer = 0 })
end

local function check(row, pattern)
    wait(function()
        for _, diagnostic in ipairs(vim.diagnostic.get(0)) do
            if diagnostic.lnum == row - 1 and diagnostic.message:find(pattern, 1, true) then return true end
        end
    end, "Expected " .. pattern .. " on line " .. row)
end

edit(root .. "/tests/fixtures/duel/duel.strix")
jump("target : ^Wounded", "^", "duel.strix", ":: Wounded ^Filter", "Wounded")
vim.cmd([[execute "normal! \<C-o>"]])
assert(vim.trim(api.nvim_get_current_line()) == "target : ^Wounded")
jump("target : ^Alive |", "Critical", "duel.strix", "Critical : Life == 0", "Critical")
jump("subject.Life", "subject", "duel.strix", "; subject : ^Alive", "subject")
jump("subject.Life", "Life", "players.strix", "Life : ^Integer", "Life")
vim.cmd([[execute "normal! \<C-o>"]])
jump("subject.Vitality", "Vitality", "duel.strix", ":: Vitality ^Filter", "Vitality")

locate(":: Wounded", "Wounded")
vim.cmd("normal grr")
wait(function() return vim.bo.buftype == "quickfix" end, "references")
local items = vim.fn.getloclist(0)
assert(#items == 2 and items[1].bufnr ~= items[2].bufnr)
for _, item in ipairs(items) do
    assert(item.text == "target : ^Wounded")
end
vim.cmd.lclose()

edit(root .. "/tests/fixtures/actions/rotation.strix")
jump(":: CanTurn ?", "^Piece", "rotation.strix", ":: Piece _", "Piece")
jump(":: CanTurn ?", "_", "rotation.strix", ":: Piece _", "Piece")
jump(":: CanTurn ?", "Turns", "rotation.strix", "Turns : ^Integer", "Turns")

edit(root .. "/tests/fixtures/decks/match.strix")
jump("DeckList : @Harbor", "@", "catalog.strix", ":: Harbor ^DeckList", "Harbor")
jump("@Card.Stone_Guard", "Stone", "catalog.strix", ":: Card.Stone_Guard ^Creature", "Card.")
jump("Points : 4", "Points", "types.strix", "Points : ^Integer", "Points")
edit(root .. "/tests/fixtures/inventory/receive.strix")
jump("amount : Count", "Accepted", "receive.strix", ":: Accepted -> ^Integer", "Accepted")
jump("amount : Count", "Count", "receive.strix", "Count : ^Integer", "Count")
jump("units <= bin.Capacity", "Capacity", "receive.strix", "Capacity : ^Integer", "Capacity")
jump(":: Receive", "Adjustment", "universe.strix", ":: Adjustment _", "Adjustment")
jump("next : @Nonnegative", "Nonnegative", "universe.strix", ":: Nonnegative -> ^Integer", "Nonnegative")

local dir = vim.fn.tempname() .. " strix test"
vim.fn.mkdir(dir, "p")
local function write(name, lines)
    vim.fn.writefile(lines, dir .. "/" .. name)
end

write("strix.project", { ":: Sample ^Project" })
write("types.strix", { ":: Model _", "    Points : ^Integer" })
write("use.strix", { "; test ^Model", "    Points : 5", ":: Score -> ^Integer", "    -> @test.Points" })
vim.fn.mkdir(dir .. "/nested")
edit(dir .. "/nested/new.strix")
changed(1, ":: NewModel ^Model")
jump("^Model", "^Model", "types.strix", ":: Model _", "Model")
vim.cmd("bwipeout! " .. vim.fn.bufnr(dir .. "/nested/new.strix"))

edit(dir .. "/use.strix")
jump("@test.Points", "test", "use.strix", "; test ^Model", "test")
jump("@test.Points", "Points", "types.strix", "Points : ^Integer", "Points")
changed(1, ":: Changed _")
edit(dir .. "/use.strix")
check(1, "Undefined Model")
changed(1, "; test ^Changed")
jump("^Changed", "Changed", "types.strix", ":: Changed _", "Changed")
edit(dir .. "/use.strix")
changed(2, "    Points : true")
check(2, "integer")
changed(2, "    Points : 4")
changed(4, "    -> @test.Missing")
check(4, "missing")
changed(4, "    -> @test.Points")
wait(function() return #vim.diagnostic.get(0) == 0 end, "stale diagnostics")
changed(2, "    broken")
check(2, "expected key")
vim.cmd.StrixCheck()
wait(function() return vim.bo.buftype == "quickfix" end, "project diagnostics")
assert(vim.fn.getloclist(0)[1].lnum == 2)
vim.cmd.lclose()

edit(dir .. "/strix.project")
changed(1, ":: Sample ^Invalid")
check(1, "expected :: Name ^Project")
vim.bo.filetype = "text"
assert(vim.fn.maparg("gd", "n") == "")
assert(vim.fn.exists(":StrixCheck") == 0)
assert(#vim.diagnostic.get(0) == 0)
vim.fn.delete(dir, "rf")
