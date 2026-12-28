-- Verify external scopes, native definitions, hover and contextual completion
-- using the same headless Neovim runtime as the filetype plugin.
local api = vim.api
local root = arg[1]
vim.g.strix_editor = arg[2]
vim.opt.runtimepath:prepend(root .. "/nvim")
vim.cmd("filetype plugin on")
local analysis = require("strix.analysis")
local scope = require("strix.completion.scope")

local function wait(predicate, message)
    assert(vim.wait(3000, predicate, 10), message)
    assert(vim.v.errmsg == "", vim.v.errmsg)
end

local function edit(file)
    vim.cmd.edit(vim.fn.fnameescape(root .. "/" .. file))
    wait(function()
        local index = analysis.index(0)
        return index and index.linked
    end, file)
    assert(#vim.diagnostic.get(0) == 0, vim.inspect(vim.diagnostic.get(0)))
end

local function locate(text)
    for row, line in ipairs(api.nvim_buf_get_lines(0, 0, -1, false)) do
        local start = line:find(text, 1, true)
        if start then
            api.nvim_win_set_cursor(0, { row, start - 1 })
            return row
        end
    end
    error(text)
end

local function hover(text, expected)
    locate(text)
    vim.cmd("normal K")
    local found
    wait(function()
        for _, win in ipairs(api.nvim_list_wins()) do
            if api.nvim_win_get_config(win).relative ~= "" then
                found = win
                return true
            end
        end
    end, "hover on " .. text)

    local lines = api.nvim_buf_get_lines(api.nvim_win_get_buf(found), 0, -1, false)
    local content = table.concat(lines, "\n")
    for _, part in ipairs(expected) do
        assert(content:find(part, 1, true), content)
    end
    api.nvim_win_close(found, true)
end

local function jump(word, file, line)
    locate(word)
    vim.cmd("normal gd")
    wait(function()
        return vim.fs.basename(api.nvim_buf_get_name(0)) == file and api.nvim_get_current_line():find(line, 1, true)
    end, "gd on " .. word)
end

local function candidates(text, before)
    local row = locate(text)
    local list = scope.candidates(analysis.index(0), 0, api.nvim_buf_get_name(0), row, before)
    local names = {}
    for _, item in ipairs(list) do
        names[item.word] = true
    end
    return names
end

edit("tests/fixtures/pulse.strix")
hover("^Adjustment", { ":: Adjustment _", "amount : ^Mutation", "universe.strix" })
hover("^Integer", { "Signed 32-bit", "values.cpp" })
hover("Unit _", { "Life : ^Integer", "Ward : ^Integer" })
hover("damage : ", { "Deal", "damage : ^Integer" })

assert(candidates(":: Deal", ":: Deal ^Adj").Adjustment)
assert(candidates("damage :", " damage : ^Int").Integer)
assert(candidates("Life - Unblocked", " amount : Li").Life)
assert(candidates("Life - Unblocked", " amount : Un").Unblocked)
assert(candidates("Life - Unblocked", " amount : Unblocked subject da").damage)
assert(candidates("unit.Ward", " if : unit.W").Ward)
assert(candidates("Life - Unblocked", " am").amount)
assert(not candidates("Life - Unblocked", " amount : Non").Nonnegative)
assert(not candidates(":: Deal", ":: Deal ^").Item)

jump("^Integer", "values.cpp", '"Integer"')
vim.cmd([[execute "normal! \<C-o>"]])
jump("^Adjustment", "universe.strix", ":: Adjustment _")
jump("@Nonnegative", "universe.strix", ":: Nonnegative ->")

edit("tests/fixtures/functions/combat.strix")
jump("Max remaining", "numbers.strix", ":: Max ->")
edit("tests/fixtures/duel/duel-effects.strix")
jump("^Wounded", "duel.strix", ":: Wounded ^Filter")
edit("tests/fixtures/decks/catalog.strix")
assert(candidates("@Card.Stone", "    @Card.St").Stone_Guard)

edit("tests/fixtures/depots.strix")
hover("^Filter", { "is : ^Selector", "where : ^Predicate", "native.strix" })
jump("^Filter", "native.strix", ":: Filter _")
jump("^Predicate", "universe.cpp", '"Predicate"')
edit("universes/strata.strix")
hover("^Mutation", { "integer field", "universe.cpp" })
assert(candidates("change : ^Mutation", " change : ^Mu").Mutation)
jump("^Selector", "universe.cpp", '"Selector"')
edit("universes/strata.strix")
jump("^CollectionPolicy", "native.strix", ":: CollectionPolicy _")

edit("tests/fixtures/annotations/library.strix")
hover("S.string.split", { "S.string.split", "+ ^String", "library.cpp" })
hover("^Strix.print", { "S.print <value>", "library.cpp" })
assert(candidates("phrases :", "phrases : ^Str").Strix)
assert(candidates("phrases :", "phrases : S.str").string)
assert(candidates("phrases :", "phrases : ^Strix.string.sp").split)
assert(candidates("phrases :", "phrases : S.string.sp").split)
jump("S.string.split", "library.cpp", '"S.string.split"')

edit("tests/fixtures/annotations/standard.strix")
hover("S.math.sum", { "+ ^Integer", "library.cpp" })
hover("S.write", { "S.write <value>" })
assert(candidates("damage :", "damage : S.math.av").average)
assert(candidates("distinct :", "distinct : ^Strix.collection.so").sort)
assert(candidates("words :", "words : S.pattern.ma").matches)
assert(candidates("S.print S.convert", "S.print S.convert.in").integer)
jump("S.collection.unique", "library.cpp", '"S.collection.unique"')
